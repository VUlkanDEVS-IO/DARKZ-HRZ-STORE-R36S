#include "darkz/app.hpp"
#include "darkz/rom_paths.hpp"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <iomanip>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace fs=std::filesystem;
namespace darkz {
namespace {
const SDL_Color BG{16,17,15,255},PANEL{25,26,23,255},PANEL2{31,32,28,255},LINE{59,61,53,255},WHITE{238,234,224,255},MUTED{158,157,146,255},ACCENT{220,75,54,255};
const SDL_Color LOGIN_BG{8,11,16,255},LOGIN_PANEL{16,23,34,255},LOGIN_PANEL2{21,30,43,255},LOGIN_WHITE{244,247,251,255},LOGIN_MUTED{155,169,184,255},LOGIN_GREEN{168,237,88,255},LOGIN_RED{241,102,102,255};
std::string envv(const char* k,const std::string& d={}){const char* p=std::getenv(k);return p&&*p?p:d;}
std::string lower(std::string s){for(char& c:s)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return s;}
std::string safeRomFilename(const std::string& value){return rompaths::safeFilename(value);}

std::string xmlEscape(const std::string& value){
 std::string out;for(char c:value){switch(c){case '&':out+="&amp;";break;case '<':out+="&lt;";break;case '>':out+="&gt;";break;case '"':out+="&quot;";break;case '\'':out+="&apos;";break;default:out+=c;}}return out;
}
}
bool App::loadJsonFile(const std::string& path,json::Value& out){std::ifstream f(path);if(!f)return false;std::stringstream ss;ss<<f.rdbuf();try{out=json::parse(ss.str());return true;}catch(...){return false;}}
bool App::initialize(){
 SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"1");SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
 const Uint32 sdlFlags=SDL_INIT_VIDEO|SDL_INIT_TIMER|SDL_INIT_EVENTS|SDL_INIT_GAMECONTROLLER|SDL_INIT_JOYSTICK;
 std::string requested=envv("SDL_VIDEODRIVER","kmsdrm");bool initialized=false;std::vector<std::string> drivers{requested};
 if(requested!="fbcon")drivers.push_back("fbcon");drivers.push_back("");
 for(const auto& driver:drivers){
  if(driver.empty())SDL_setenv("SDL_VIDEODRIVER","",1);else SDL_setenv("SDL_VIDEODRIVER",driver.c_str(),1);
  if(SDL_Init(sdlFlags)==0){initialized=true;break;}SDL_Quit();
 }
 if(!initialized)return false;
 if((IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG)&(IMG_INIT_PNG|IMG_INIT_JPG))!=(IMG_INIT_PNG|IMG_INIT_JPG)){SDL_Quit();return false;}
 if(TTF_Init()!=0){IMG_Quit();SDL_Quit();return false;}
 Uint32 flags=SDL_WINDOW_SHOWN;if(envv("DARKZ_FULLSCREEN","1")=="1")flags|=SDL_WINDOW_FULLSCREEN_DESKTOP;
 window_=SDL_CreateWindow("DARKZ HRZ STORE",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,640,480,flags);if(!window_){TTF_Quit();IMG_Quit();SDL_Quit();return false;}
 renderer_=SDL_CreateRenderer(window_,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);if(!renderer_)renderer_=SDL_CreateRenderer(window_,-1,SDL_RENDERER_SOFTWARE);if(!renderer_){SDL_DestroyWindow(window_);window_=nullptr;TTF_Quit();IMG_Quit();SDL_Quit();return false;}
 SDL_RenderSetLogicalSize(renderer_,640,480);SDL_SetRenderDrawBlendMode(renderer_,SDL_BLENDMODE_BLEND);SDL_ShowCursor(SDL_DISABLE);input_.initialize();
 font_=TTF_OpenFont("assets/fonts/manrope-400.ttf",12);small_=TTF_OpenFont("assets/fonts/manrope-800.ttf",11);big_=TTF_OpenFont("assets/fonts/barlow-condensed-900.ttf",25);
 if(!font_)font_=TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",12);if(!small_)small_=font_;if(!big_)big_=font_;
 appDir_=fs::current_path().string();configDir_=envv("HOME","/home/ark")+"/.config/darkz-hrz-store-cpp";fs::create_directories(configDir_);
 buildNav();loadCatalogues();loadLocal();loadSession();loadJsonFile("ui/manifest.json",manifest_);
 if(!token_.empty()){auto r=api_.get("/api/auth/me",token_);if(r.ok()){profile_=r.data["user"];displayName_=profile_["display_name"].asString(profile_["username"].asString());page_=Page::Home;offline_=false;}else{token_.clear();saveSession();page_=Page::Login;loginMessage_="Sessão expirada. Entre novamente.";}}
 else page_=Page::Login;
 refreshPage();return true;
}
void App::buildNav(){nav_={Page::Home,Page::Ports,Page::Roms,Page::Streaming,Page::Store,Page::Search,Page::Library,Page::Downloads,Page::Chat,Page::Friends,Page::Achievements,Page::Account,Page::Settings,Page::About,Page::Device,Page::Network,Page::Guide};}
void App::loadCatalogues(){
 json::Value root;if(loadJsonFile("data/store.json",root))for(const auto& v:root.items())store_.push_back({v["id"].asString(),v["title"].asString(),v["category"].asString(),v["description"].asString(),v["status"].asString(),v["image"].asString(),v["download_url"].asString(),{},0});
 root={};if(loadJsonFile("data/ports.json",root))for(const auto& v:root.items())ports_.push_back({v["id"].asString(),v["title"].asString(),v["category"].asString(),v["description"].asString(),v["status"].asString(),v["image"].asString(),v["download_url"].asString(),{},0});
}
void App::loadLocal(){json::Value v;if(loadJsonFile(configDir_+"/state.json",v)){for(const auto& x:v["favorites"].items())favorites_.push_back(x.asString());for(const auto& x:v["library"].items())library_.push_back(x.asString());for(const auto& x:v["downloads"].items())downloads_.push_back(x.asString());}}
void App::saveLocal(){std::ofstream f(configDir_+"/state.json");if(!f)return;auto arr=[](const std::vector<std::string>& v){std::string s="[";for(std::size_t i=0;i<v.size();++i){if(i)s+=",";s+=json::quote(v[i]);}return s+"]";};f<<"{\"favorites\":"<<arr(favorites_)<<",\"library\":"<<arr(library_)<<",\"downloads\":"<<arr(downloads_)<<"}\n";}
void App::loadSession(){json::Value v;if(loadJsonFile(configDir_+"/session.json",v))token_=v["token"].asString();}
void App::saveSession(){std::ofstream f(configDir_+"/session.json");if(f){f<<"{\"token\":"<<json::quote(token_)<<"}\n";f.close();chmod((configDir_+"/session.json").c_str(),0600);}}
void App::setPage(Page p){page_=p;modal_=false;selected_=(p==Page::Home||p==Page::Roms||p==Page::Ports||p==Page::Streaming)?-1:0;scroll_=0;backgroundScroll_=0;keyboard_.close();refreshPage();if(page_==Page::Roms||page_==Page::Ports)keepCapturedVisible();}
void App::refreshProfile(){
 if(token_.empty())return;
 auto r=api_.get("/api/profile",token_);
 if(r.ok())profile_=r.data["user"];
 else if(r.status==401){token_.clear();saveSession();offline_=true;status_="Sessão expirada; entre novamente para sincronizar.";}
}
void App::saveAccount(){
 if(token_.empty()){accountMessage_="Entre no DARK LOGIN para sincronizar sua conta.";return;}
 std::string body="{\"display_name\":"+json::quote(displayNameEdit_)+",\"bio\":"+json::quote(bioEdit_)+",\"profile_note\":"+json::quote(profileNoteEdit_)+",\"preferred_language\":"+json::quote(accountLanguage_)+"}";
 auto r=api_.postRaw("/api/profile/update",body,token_);
 if(r.ok()){profile_=r.data["user"];displayName_=profile_["display_name"].asString(profile_["username"].asString());accountMessage_="Perfil sincronizado com DARK LOGIN.";}
 else accountMessage_=r.data["error"].asString(r.error.empty()?"Não foi possível salvar.":r.error);
}
void App::logout(){
 if(!token_.empty())api_.postRaw("/api/auth/logout","{}",token_);
 token_.clear();profile_={};saveSession();password_.clear();displayName_.clear();offline_=false;loginMessage_="Sessão encerrada.";setPage(Page::Login);
}
void App::refreshFriends(){
 friends_.clear();incoming_.clear();outgoing_.clear();if(token_.empty())return;
 auto r=api_.get("/api/friends",token_);if(!r.ok()){status_="Amigos: "+r.data["error"].asString(r.error);return;}
 for(const auto& x:r.data["friends"].items())friends_.push_back(x["username"].asString());
 for(const auto& x:r.data["incoming_requests"].items())incoming_.push_back(x["username"].asString());
 for(const auto& x:r.data["outgoing_requests"].items())outgoing_.push_back(x["username"].asString());
}
void App::refreshGroups(){
 groupIds_.clear();groupNames_.clear();if(token_.empty())return;
 auto r=api_.get("/api/groups",token_);if(!r.ok()){status_="Grupos: "+r.data["error"].asString(r.error);return;}
 for(const auto& g:r.data["groups"].items()){groupIds_.push_back(static_cast<int>(g["id"].asNumber()));groupNames_.push_back(g["name"].asString());}
}
void App::refreshGroupMembers(){
 groupMemberNames_.clear();if(token_.empty()||selectedGroupId_<=0)return;
 auto r=api_.get("/api/groups/"+std::to_string(selectedGroupId_)+"/members",token_);
 if(!r.ok()){status_="Membros: "+r.data["error"].asString(r.error);return;}
 for(const auto& m:r.data["members"].items())groupMemberNames_.push_back(m["username"].asString()+"  /  "+m["member_role"].asString("member"));
}
void App::declineOrCancelFriend(){
 const std::size_t incomingCount=incoming_.size(),friendCount=friends_.size(),outgoingCount=outgoing_.size();
 std::string username,route,body;
 if(selected_<static_cast<int>(incomingCount)){
  username=incoming_[static_cast<std::size_t>(selected_)];route="/api/friends/respond";
  body="{\"username\":"+json::quote(username)+",\"action\":\"decline\"}";
 }else if(selected_>=static_cast<int>(incomingCount+friendCount)&&selected_<static_cast<int>(incomingCount+friendCount+outgoingCount)){
  username=outgoing_[static_cast<std::size_t>(selected_)-incomingCount-friendCount];route="/api/friends/cancel";
  body="{\"username\":"+json::quote(username)+"}";
 }else{status_="Selecione um pedido recebido ou enviado.";return;}
 auto r=api_.postRaw(route,body,token_);status_=r.ok()?"Solicitação atualizada.":r.data["error"].asString("Não foi possível atualizar o pedido.");refreshFriends();
}
void App::blockSelectedFriend(){
 if(token_.empty()||selectedFriend_.empty()){status_="Nenhum amigo selecionado.";return;}
 auto r=api_.postRaw("/api/users/block","{\"username\":"+json::quote(selectedFriend_)+"}",token_);
 if(r.ok()){status_="Usuário bloqueado; chat e amizade desativados.";selectedFriend_.clear();messages_.clear();messageIds_.clear();messageSenders_.clear();refreshFriends();setPage(Page::Friends);}
 else status_=r.data["error"].asString("Não foi possível bloquear este usuário.");
}
void App::reportLastMessage(){
 if(token_.empty()||selectedGroupId_>0){status_="Denúncia de mensagem está disponível no chat privado nesta versão.";return;}
 const std::string me=lower(profile_["username"].asString(user_));
 for(std::size_t i=messageIds_.size();i>0;--i){
  const std::size_t index=i-1;
  if(index<messageSenders_.size()&&lower(messageSenders_[index])!=me&&messageIds_[index]>0){
   std::string body="{\"message_id\":"+std::to_string(messageIds_[index])+",\"reason\":\"other\"}";
   auto r=api_.postRaw("/api/chat/report",body,token_);
   status_=r.ok()?"Mensagem enviada para análise da moderação.":r.data["error"].asString("Não foi possível denunciar a mensagem.");return;
  }
 }
 status_="Não há mensagem recebida para denunciar.";
}
void App::leaveSelectedGroup(){
 if(token_.empty()||selectedGroupId_<=0)return;
 auto r=api_.postRaw("/api/groups/"+std::to_string(selectedGroupId_)+"/leave","{}",token_);
 if(r.ok()){status_="Você saiu do grupo.";selectedGroupId_=-1;selectedFriend_.clear();messages_.clear();messageIds_.clear();messageSenders_.clear();groupMemberNames_.clear();showGroupMembers_=false;refreshGroups();}
 else status_=r.data["error"].asString("Não foi possível sair do grupo.");
}
void App::removeSelectedFriend(){
 std::string username=socialTarget_;
 if(username.empty()){
  const int index=selected_-static_cast<int>(incoming_.size());
  if(index<0||index>=static_cast<int>(friends_.size())){status_="Selecione um amigo aceito.";return;}
  username=friends_[static_cast<std::size_t>(index)];
 }
 auto r=api_.postRaw("/api/friends/remove","{\"username\":"+json::quote(username)+"}",token_);
 if(r.ok()){status_="Amizade removida.";selectedFriend_.clear();messages_.clear();messageIds_.clear();messageSenders_.clear();refreshFriends();}
 else status_=r.data["error"].asString("Não foi possível remover este amigo.");
}
void App::queueSocialConfirmation(const std::string& action,const std::string& target){
 socialAction_=action;socialTarget_=target;selected_=0;modalKind_=ModalKind::SocialConfirm;modal_=true;
}
void App::confirmSocialAction(){
 const std::string action=socialAction_,target=socialTarget_;modal_=false;selected_=0;
 if(action=="block"){selectedFriend_=target;blockSelectedFriend();}
 else if(action=="remove_friend"){socialTarget_=target;removeSelectedFriend();}
 else if(action=="leave_group")leaveSelectedGroup();
 socialAction_.clear();socialTarget_.clear();
}
void App::refreshChat(){
 messages_.clear();messageIds_.clear();messageSenders_.clear();nextChatPoll_=SDL_GetTicks()+5000U;if(token_.empty())return;
 if(selectedGroupId_>0){
  auto r=api_.get("/api/groups/"+std::to_string(selectedGroupId_)+"/messages?after=0",token_);
  if(!r.ok()){status_="Grupo: "+r.data["error"].asString(r.error);return;}
  for(const auto& m:r.data["messages"].items()){messageIds_.push_back(static_cast<int>(m["id"].asNumber()));messageSenders_.push_back(m["sender"].asString());messages_.push_back(m["sender"].asString()+": "+m["body"].asString());}return;
 }
 if(selectedFriend_.empty())return;
 auto r=api_.get("/api/chat/messages?with="+selectedFriend_+"&after=0",token_);
 if(!r.ok()){status_="Chat: "+r.data["error"].asString(r.error);return;}
 for(const auto& m:r.data["messages"].items()){messageIds_.push_back(static_cast<int>(m["id"].asNumber()));messageSenders_.push_back(m["sender"].asString());messages_.push_back(m["sender"].asString()+": "+m["body"].asString());}
}
void App::refreshPage(){
 if(page_==Page::Roms||page_==Page::Search){
  roms_.clear();auto r=api_.get("/api/roms/catalog");
  if(r.ok()){
   for(const auto& source:r.data["sources"].items())for(const auto& f:source["files"].items()){
    Item item;item.id=f["id"].asString();item.title=f["title"].asString(f["name"].asString());item.category=source["label"].asString();
    item.fileName=f["name"].asString();item.status=item.fileName;item.description=f["format"].asString()+" · "+std::to_string(static_cast<unsigned long long>(f["size"].asNumber()))+" bytes";
    item.downloadUrl=f["download_url"].asString();item.system=f["system"].asString(source["system"].asString());item.size=static_cast<std::uint64_t>(f["size"].asNumber());
    item.sha1=f["sha1"].asString();item.md5=f["md5"].asString();item.format=f["format"].asString();roms_.push_back(std::move(item));
   }
   std::stable_sort(roms_.begin(),roms_.end(),[](const Item& a,const Item& b){return lower(a.title)<lower(b.title);});
   if(roms_.size()>5000)roms_.resize(5000);
  }else status_="Catálogo ROM indisponível: "+r.data["error"].asString(r.error);
 }
 if(page_==Page::Friends||page_==Page::Chat)refreshFriends();
 if(page_==Page::Chat){refreshGroups();refreshChat();}
 if(page_==Page::Achievements||page_==Page::Account)refreshProfile();
 if(page_==Page::Account){displayNameEdit_=profile_["display_name"].asString();bioEdit_=profile_["bio"].asString();profileNoteEdit_=profile_["profile_note"].asString();accountLanguage_=profile_["preferred_language"].asString("pt-BR");accountMessage_.clear();}
 if(page_==Page::Device){
  deviceInfo_.clear();deviceInfo_.push_back(std::string("ROM PATH: ")+(fs::exists("/roms")?"/roms detectado":"/roms não encontrado"));
  deviceInfo_.push_back("VIDEO: "+std::string(SDL_GetCurrentVideoDriver()?SDL_GetCurrentVideoDriver():"não inicializado"));deviceInfo_.push_back("APP: "+appDir_);deviceInfo_.push_back("ARQUITETURA: consulte uname -m no R36S.");
 }
 if(page_==Page::Network)runNetwork("status");
}
std::string App::pageTitle(Page p)const{switch(p){case Page::Home:return "INÍCIO";case Page::Ports:return "PORTS HRZ";case Page::Roms:return "ROMS";case Page::Streaming:return "STREAMING";case Page::Store:return "LOJA";case Page::Search:return "BUSCAR";case Page::Library:return "MEUS JOGOS";case Page::Downloads:return "DOWNLOADS";case Page::Chat:return "CHAT";case Page::Friends:return "AMIGOS";case Page::Achievements:return "CONQUISTAS";case Page::Account:return "MINHA CONTA";case Page::Settings:return "CONFIGURAÇÕES";case Page::About:return "SOBRE";case Page::Device:return "CARTÃO R36S";case Page::Network:return "REDE / USB WI-FI";case Page::Guide:return "ASSISTENTE";default:return "DARK LOGIN";}}
std::string App::pageHint(Page p)const{switch(p){case Page::Network:return "Y STATUS  X SCAN  /  CONFIRMAR CAMPOS E CONECTAR";case Page::Guide:return "GUIA DE PREPARAÇÃO · POWERSHELL + ARKOS";case Page::Friends:return "Y ADICIONAR  X ENVIAR/ACEITAR  A ABRIR CHAT";case Page::Account:return "Y EDITAR  A SALVAR  X ALTERAR IDIOMA";case Page::Chat:return "Y ESCREVER  X ENVIAR  L1/R1 TROCAR AMIGO";case Page::Roms:return "A ABRIR ITEM E ESCOLHER BAIXAR ROM";default:return "D-PAD NAVEGAR  A CONFIRMAR  B VOLTAR  L1/R1 PÁGINAS";}}
std::vector<Item> App::pageItems()const{
 if(page_==Page::Home)return {};
 if(page_==Page::Store)return store_;
 if(page_==Page::Ports)return ports_;
 if(page_==Page::Roms){
  std::vector<Item> ordered;std::vector<std::string> used;
  const auto& hotspots=manifest_["pages"]["roms"]["hotspots"].items();
  for(const auto& hotspot:hotspots){
   const std::string title=lower(hotspot["title"].asString());
   const std::string meta=hotspot["meta"].asString();
   std::istringstream in(meta);std::string system;in>>system;system=lower(system);
   auto it=std::find_if(roms_.begin(),roms_.end(),[&](const Item& item){
    const std::string itemSystem=lower(item.system);
    const std::string itemTitle=lower(item.title.empty()?fs::path(item.fileName).stem().string():item.title);
    return itemSystem==system&&itemTitle==title&&std::find(used.begin(),used.end(),item.id)==used.end();
   });
   if(it!=roms_.end()){ordered.push_back(*it);used.push_back(it->id);}
   else{Item missing;missing.id="__missing__:"+title;missing.title=hotspot["title"].asString();missing.category=system=="gba"?"Game Boy Advance":"PlayStation";missing.system=system=="gba"?"GBA":system=="ps1"?"PS1":system;missing.status="NOT AVAILABLE IN LIVE CATALOG";missing.description="Este cartão existe no layout capturado, mas o arquivo não está publicado no catálogo atual.";ordered.push_back(std::move(missing));}
  }
  for(const auto& item:roms_)if(std::find(used.begin(),used.end(),item.id)==used.end())ordered.push_back(item);
  return ordered;
 }
 if(page_==Page::Search){
  std::vector<Item> v;for(const auto& i:store_)if(search_.empty()||lower(i.title+" "+i.category).find(lower(search_))!=std::string::npos)v.push_back(i);
  for(const auto& i:roms_)if(!search_.empty()&&lower(i.title+" "+i.fileName).find(lower(search_))!=std::string::npos)v.push_back(i);
  for(const auto& i:ports_)if(!search_.empty()&&lower(i.title+" "+i.category).find(lower(search_))!=std::string::npos)v.push_back(i);
  return v;
 }
 if(page_==Page::Library){std::vector<Item> v;for(const auto& i:store_)if(std::find(library_.begin(),library_.end(),i.id)!=library_.end())v.push_back(i);for(const auto& i:roms_)if(std::find(downloads_.begin(),downloads_.end(),i.id)!=downloads_.end())v.push_back(i);return v;}
 if(page_==Page::Downloads){std::vector<Item> v;for(const auto& i:roms_)if(std::find(downloads_.begin(),downloads_.end(),i.id)!=downloads_.end())v.push_back(i);for(const auto& i:store_)if(std::find(downloads_.begin(),downloads_.end(),i.id)!=downloads_.end())v.push_back(i);return v;}
 return {};
}
void App::submitLogin(){
 if(user_.size()<3||user_.size()>20||password_.size()<8||password_.size()>128){loginMessage_="Usuário 3–20 caracteres; senha mínimo 8.";return;}
 std::string body="{\"username\":"+json::quote(user_)+",\"password\":"+json::quote(password_)+"}";
 auto r=api_.postRaw(registerMode_?"/api/auth/register":"/api/auth/login",body);
 if(!r.ok()){loginMessage_=r.data["error"].asString(r.error.empty()?"Falha no DARK LOGIN":r.error);return;}
 token_=r.data["token"].asString();profile_=r.data["user"];displayName_=profile_["display_name"].asString(user_);offline_=false;saveSession();password_.clear();loginMessage_="DARK LOGIN conectado.";setPage(Page::Home);
}
void App::sendChat(){if(token_.empty()||chatText_.empty())return;std::string body,path;if(selectedGroupId_>0){path="/api/groups/"+std::to_string(selectedGroupId_)+"/messages";body="{\"message\":"+json::quote(chatText_)+",\"message_type\":\"text\"}";}else{if(selectedFriend_.empty())return;path="/api/chat/messages";body="{\"with\":"+json::quote(selectedFriend_)+",\"message\":"+json::quote(chatText_)+",\"message_type\":\"text\"}";}auto r=api_.postRaw(path,body,token_);if(r.ok()){chatText_.clear();refreshChat();status_="Mensagem enviada.";}else status_=r.data["error"].asString("Falha ao enviar mensagem.");}
void App::createGroup(){if(token_.empty()){status_="Entre no DARK LOGIN para criar grupos.";return;}std::vector<std::string> names;std::stringstream ss(groupMembersDraft_);std::string name;while(std::getline(ss,name,',')){auto first=name.find_first_not_of(" \t");if(first==std::string::npos)continue;auto last=name.find_last_not_of(" \t");name=name.substr(first,last-first+1);if(!name.empty())names.push_back(name);}if(groupNameDraft_.size()<3||groupNameDraft_.size()>32||names.empty()||names.size()>11){status_="Nome: 3–32 caracteres; informe 1–11 amigos aceitos separados por vírgulas.";return;}std::string members="[";for(std::size_t i=0;i<names.size();++i){if(i)members+=",";members+=json::quote(names[i]);}members+="]";std::string body="{\"name\":"+json::quote(groupNameDraft_)+",\"members\":"+members+"}";auto r=api_.postRaw("/api/groups",body,token_);if(r.ok()){status_="Grupo criado: "+r.data["group"]["name"].asString(groupNameDraft_);groupNameDraft_.clear();groupMembersDraft_.clear();createGroupMode_=false;selected_=0;refreshGroups();}else status_=r.data["error"].asString("Falha ao criar grupo.");}

void App::downloadSelected(){
 auto it=std::find_if(roms_.begin(),roms_.end(),[&](const Item& x){return x.id==selectedItemId_;});
 if(it==roms_.end()||it->downloadUrl.empty()){status_="Este item não tem URL de download publicada.";return;}
 openDestinationChooser();
}
bool App::isInsideRomRoot(const std::string& path)const{return rompaths::isInside(fs::path(romRoot_),fs::path(path));}

void App::openDestinationChooser(){
 std::vector<fs::path> candidates;const std::string override=envv("DARKZ_ROMS_ROOT");if(!override.empty())candidates.emplace_back(override);
 candidates.emplace_back("/roms");candidates.emplace_back("/roms2");candidates.emplace_back("/storage/roms");
 fs::path root="/roms";bool found=false;
 for(const auto& p:candidates){std::error_code ec;if(fs::is_directory(p,ec)&&!ec){root=fs::weakly_canonical(p,ec);if(!ec){found=true;break;}}}
 romRoot_=root.string();romRootAvailable_=found;destinationFolders_.clear();std::error_code ec;
 if(found){for(const auto& entry:fs::directory_iterator(root,ec)){if(ec)break;if(entry.is_directory(ec)&&!ec){const std::string path=entry.path().string();if(isInsideRomRoot(path))destinationFolders_.push_back(entry.path().filename().string());}}}
 std::sort(destinationFolders_.begin(),destinationFolders_.end(),[](const std::string&a,const std::string&b){return lower(a)<lower(b);});
 destinationNotice_=found?std::string():"A partição ROMS não foi detectada. Verifique o cartão SD.";
 selected_=0;modal_=true;modalKind_=ModalKind::RomDestination;
}
void App::chooseDestination(){
 auto item=std::find_if(roms_.begin(),roms_.end(),[&](const Item& x){return x.id==selectedItemId_;});if(item==roms_.end()){modal_=false;return;}
 const fs::path root(romRoot_);const fs::path automatic=rompaths::automaticDestination(root,item->system);
 if(selected_==0)destinationPath_=automatic.string();
 else if(selected_==1)destinationPath_=root.string();
 else if(selected_==2){modalKind_=ModalKind::ExistingFolders;selected_=0;destinationNotice_=destinationFolders_.empty()?"Nenhuma subpasta existe ainda em ROMS.":"";return;}
 else if(selected_==3){modalKind_=ModalKind::NewFolder;newFolderDraft_.clear();selected_=0;return;}
 else {modal_=false;modalKind_=ModalKind::ItemDetails;selected_=0;return;}
 prepareRomDownload();
}
void App::prepareRomDownload(){
 auto item=std::find_if(roms_.begin(),roms_.end(),[&](const Item& x){return x.id==selectedItemId_;});if(item==roms_.end()){status_="ROM não encontrada no catálogo atual.";modal_=false;return;}
 if(!romRootAvailable_){destinationNotice_="Nenhuma partição ROMS foi detectada. Não vou gravar no sistema interno do aparelho.";modalKind_=ModalKind::RomDestination;selected_=0;return;}
 if(!isInsideRomRoot(destinationPath_)){destinationNotice_="O destino precisa permanecer dentro de "+romRoot_+".";modalKind_=ModalKind::RomDestination;selected_=0;return;}
 try{
  fs::create_directories(destinationPath_);if(!isInsideRomRoot(destinationPath_))throw std::runtime_error("A pasta escolhida saiu da raiz ROMS.");
  downloadFilename_=safeRomFilename(item->fileName.empty()?item->title:item->fileName);downloadTitle_=item->title;downloadItemId_=item->id;downloadTarget_=(fs::path(destinationPath_)/downloadFilename_).string();
  if(item->size>0){const auto space=fs::space(destinationPath_);const std::uint64_t margin=32ULL*1024ULL*1024ULL;if(space.available<item->size+margin)throw std::runtime_error("Espaço insuficiente. Livre: "+std::to_string(space.available)+" bytes; necessário: "+std::to_string(item->size+margin)+" bytes.");}
  if(fs::exists(downloadTarget_)){modalKind_=ModalKind::Overwrite;selected_=0;destinationNotice_="Já existe um arquivo com esse nome. A cópia nova só substituirá após validar o tamanho e checksum.";return;}
  startRomDownload();
 }catch(const std::exception& e){destinationNotice_=e.what();modalKind_=ModalKind::RomDestination;selected_=0;}
}
void App::startRomDownload(){
 auto item=std::find_if(roms_.begin(),roms_.end(),[&](const Item& x){return x.id==downloadItemId_;});if(item==roms_.end()){destinationNotice_="ROM não localizada.";modalKind_=ModalKind::RomDestination;return;}
 if(downloadThread_.joinable())downloadThread_.join();
 const std::string url=item->downloadUrl,token=token_,target=downloadTarget_,sha1=item->sha1,md5=item->md5;const std::uint64_t expected=item->size;
 downloadBytes_=0;downloadTotal_=expected;downloadCancel_=false;downloadDone_=false;downloadRunning_=true;downloadError_.clear();modal_=true;modalKind_=ModalKind::Downloading;status_="Preparando download de "+downloadTitle_+"...";
 downloadThread_=std::thread([this,url,token,target,expected,sha1,md5](){
  std::string error;const bool ok=api_.download(url,token,target,expected,sha1,md5,[this](std::uint64_t now,std::uint64_t total){downloadBytes_.store(now);if(total>0)downloadTotal_.store(total);return !downloadCancel_.load();},error);
  {std::lock_guard<std::mutex> lock(downloadMutex_);downloadError_=ok?std::string():error;}downloadDone_.store(true);
 });
}
void App::finishRomDownload(){
 if(!downloadDone_.exchange(false))return;if(downloadThread_.joinable())downloadThread_.join();downloadRunning_=false;
 std::string error;{std::lock_guard<std::mutex> lock(downloadMutex_);error=downloadError_;}
 if(error.empty()){
  if(std::find(downloads_.begin(),downloads_.end(),downloadItemId_)==downloads_.end())downloads_.push_back(downloadItemId_);
  saveLocal();bool gameListOk=true;try{updateGamelist(destinationPath_,downloadFilename_,downloadTitle_);}catch(const std::exception& e){gameListOk=false;status_="Download validado; gamelist.xml não atualizado: "+std::string(e.what());}
  if(!token_.empty())api_.postRaw("/api/profile/event","{\"type\":\"rom_downloaded\",\"ref\":"+json::quote(downloadItemId_)+"}",token_);
  if(gameListOk)status_="Download concluído: "+downloadFilename_+" → "+destinationPath_;
 }else status_="Download não concluído: "+error;
 modal_=false;modalKind_=ModalKind::ItemDetails;selected_=0;
}
void App::updateGamelist(const std::string& folder,const std::string& filename,const std::string& title){
 const fs::path path=fs::path(folder)/"gamelist.xml";std::string content;
 {std::ifstream in(path);if(in){std::ostringstream ss;ss<<in.rdbuf();content=ss.str();}}
 const std::string rel="./"+xmlEscape(filename),safeTitle=xmlEscape(title);
 if(content.find("<path>"+rel+"</path>")!=std::string::npos)return;
 const std::string node="  <game>\n    <path>"+rel+"</path>\n    <name>"+safeTitle+"</name>\n  </game>\n";
 const auto close=content.rfind("</gameList>");
 if(content.empty())content="<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<gameList>\n"+node+"</gameList>\n";
 else{
  if(content.find("<gameList")==std::string::npos||close==std::string::npos)
   throw std::runtime_error("gamelist.xml existente parece malformado; ele foi preservado sem alterações.");
  content.insert(close,node);
 }
 std::string tmp=path.string()+".darkz-part.XXXXXX";
 int fd=::mkstemp(&tmp[0]);if(fd<0)throw std::runtime_error("Não foi possível criar temporário seguro para gamelist.xml.");
 FILE* out=::fdopen(fd,"wb");if(!out){::close(fd);std::remove(tmp.c_str());throw std::runtime_error("Não foi possível abrir temporário de gamelist.xml.");}
 const bool written=std::fwrite(content.data(),1,content.size(),out)==content.size()&&std::fflush(out)==0&&::fsync(::fileno(out))==0;
 const int closeResult=std::fclose(out);
 if(!written||closeResult!=0){std::remove(tmp.c_str());throw std::runtime_error("Falha ao gravar gamelist.xml; arquivo original preservado.");}
 if(std::rename(tmp.c_str(),path.string().c_str())!=0){std::remove(tmp.c_str());throw std::runtime_error("Não foi possível finalizar gamelist.xml.");}
}
void App::activate(){
 if(page_==Page::Login){switch(selected_){case 0:keyboard_.open(&user_);break;case 1:keyboard_.open(&password_);break;case 2:showPassword_=!showPassword_;break;case 3:submitLogin();break;case 4:offline_=true;token_.clear();setPage(Page::Home);break;case 5:registerMode_=!registerMode_;break;default:break;}return;}
 if(modal_){
  if(modalKind_==ModalKind::SocialConfirm){if(selected_==0)confirmSocialAction();else{modal_=false;socialAction_.clear();socialTarget_.clear();selected_=0;}return;}
  if(modalKind_==ModalKind::SocialConfirm){
  const std::string heading=socialAction_=="block"?"BLOQUEAR USUÁRIO":socialAction_=="remove_friend"?"REMOVER AMIZADE":"SAIR DO GRUPO";
  const std::string target=socialTarget_.empty()?std::string():("ALVO: "+socialTarget_);
  text(heading,66,74,WHITE,big_);text(target.substr(0,65),68,130,ACCENT,small_);
  text("Esta ação será enviada ao DARK LOGIN e não pode ser desfeita aqui.",68,170,MUTED,small_);
  if(selected_==0)fill(64,260,510,42,{48,29,25,255});text("CONFIRMAR",78,273,selected_==0?WHITE:MUTED,small_);
  if(selected_==1)fill(64,316,510,42,{48,29,25,255});text("CANCELAR",78,329,selected_==1?WHITE:MUTED,small_);
  text("A CONFIRMAR  ·  B VOLTAR",67,420,MUTED,small_);return;
 }
 if(modalKind_==ModalKind::RomDestination){chooseDestination();return;}
  if(modalKind_==ModalKind::ExistingFolders){
   if(selected_<static_cast<int>(destinationFolders_.size())){destinationPath_=(fs::path(romRoot_)/destinationFolders_[static_cast<std::size_t>(selected_)]).string();prepareRomDownload();}
   else{modalKind_=ModalKind::RomDestination;selected_=0;}return;
  }
  if(modalKind_==ModalKind::NewFolder){
   if(selected_==0){keyboard_.open(&newFolderDraft_);return;}
   if(selected_==2){modalKind_=ModalKind::RomDestination;selected_=0;return;}
   std::string name=newFolderDraft_;while(!name.empty()&&std::isspace(static_cast<unsigned char>(name.front())))name.erase(name.begin());while(!name.empty()&&std::isspace(static_cast<unsigned char>(name.back())))name.pop_back();
   if(!rompaths::safeFolderName(name)){destinationNotice_="Nome de pasta inválido. Use um nome simples.";selected_=0;return;}
   destinationPath_=(fs::path(romRoot_)/name).string();prepareRomDownload();return;
  }
  if(modalKind_==ModalKind::Overwrite){if(selected_==0)startRomDownload();else{modalKind_=ModalKind::RomDestination;selected_=0;}return;}
  if(modalKind_==ModalKind::Downloading){downloadCancel_=true;status_="Cancelando download...";return;}
  auto items=pageItems();auto it=std::find_if(items.begin(),items.end(),[&](const Item& x){return x.id==selectedItemId_;});if(it==items.end()){modal_=false;return;}
  if(selected_==0){auto f=std::find(favorites_.begin(),favorites_.end(),selectedItemId_);if(f==favorites_.end()){favorites_.push_back(selectedItemId_);if(!token_.empty())api_.postRaw("/api/profile/event","{\"type\":\"favorite_added\",\"ref\":"+json::quote(selectedItemId_)+"}",token_);}else favorites_.erase(f);saveLocal();status_="Favoritos atualizados.";}
  else if(selected_==1){const bool isRom=std::find_if(roms_.begin(),roms_.end(),[&](const Item& item){return item.id==it->id;})!=roms_.end();if(isRom)downloadSelected();else{if(std::find(library_.begin(),library_.end(),it->id)==library_.end()){library_.push_back(it->id);saveLocal();if(!token_.empty())api_.postRaw("/api/profile/event","{\"type\":\"game_added\",\"ref\":"+json::quote(it->id)+"}",token_);}status_="Adicionado à coleção local; nenhum pacote foi baixado.";modal_=false;}}
  return;
 }
 if(page_==Page::Home){if(selected_==0)setPage(Page::Roms);else if(selected_==1)setPage(Page::Ports);else setPage(Page::Streaming);return;}
 if(page_==Page::Streaming){const auto& hs=manifest_["pages"]["streaming"]["hotspots"].items();if(selected_>=0&&selected_<static_cast<int>(hs.size()))status_=hs[static_cast<std::size_t>(selected_)]["description"].asString("Serviço externo não conectado.");return;}
 if(page_==Page::Account){if(selected_==0)keyboard_.open(&displayNameEdit_);else if(selected_==1)keyboard_.open(&bioEdit_);else if(selected_==2)keyboard_.open(&profileNoteEdit_);else if(selected_==3){static const std::vector<std::string> langs={"pt-BR","en-US","es-ES"};auto it=std::find(langs.begin(),langs.end(),accountLanguage_);int idx=it==langs.end()?0:static_cast<int>(std::distance(langs.begin(),it));accountLanguage_=langs[static_cast<std::size_t>((idx+1)%static_cast<int>(langs.size()))];}else if(selected_==4)saveAccount();else if(selected_==5)logout();return;}
 if(page_==Page::Network){if(selected_==0)runNetwork("status");else if(selected_==1)runNetwork("scan");else if(selected_==2)keyboard_.open(&wifiSsid_);else if(selected_==3)keyboard_.open(&wifiPass_);else if(selected_==4){runNetwork("connect",wifiSsid_,wifiPass_);wifiPass_.clear();}return;}
 if(page_==Page::Guide){status_="Veja native/powershell/Setup-DARKZ-HRZ-STORE.ps1 e docs/NATIVE-CPP-PORT.md.";return;}
 if(page_==Page::Chat){if(createGroupMode_){if(selected_==0)keyboard_.open(&groupNameDraft_);else if(selected_==1)keyboard_.open(&groupMembersDraft_);else createGroup();return;}if(!selectedFriend_.empty()||selectedGroupId_>0){keyboard_.open(&chatText_);return;}if(selected_<static_cast<int>(friends_.size())){selectedFriend_=friends_[static_cast<std::size_t>(selected_)];selectedGroupId_=-1;refreshChat();return;}int gi=selected_-static_cast<int>(friends_.size());if(gi>=0&&gi<static_cast<int>(groupIds_.size())){selectedFriend_.clear();selectedGroupId_=groupIds_[static_cast<std::size_t>(gi)];refreshChat();}return;}
 if(page_==Page::Friends){
  if(selected_<static_cast<int>(incoming_.size())){const std::string name=incoming_[static_cast<std::size_t>(selected_)];auto r=api_.postRaw("/api/friends/respond","{\"username\":"+json::quote(name)+",\"action\":\"accept\"}",token_);status_=r.ok()?"Pedido aceito.":r.data["error"].asString("Falha ao aceitar pedido.");refreshFriends();return;}
  const int friendIndex=selected_-static_cast<int>(incoming_.size());
  if(friendIndex>=0&&friendIndex<static_cast<int>(friends_.size())){selectedFriend_=friends_[static_cast<std::size_t>(friendIndex)];selectedGroupId_=-1;setPage(Page::Chat);return;}
  const int outgoingIndex=friendIndex-static_cast<int>(friends_.size());
  if(outgoingIndex>=0&&outgoingIndex<static_cast<int>(outgoing_.size())){status_="Pedido enviado para "+outgoing_[static_cast<std::size_t>(outgoingIndex)]+". Aguardando resposta.";return;}
  friendName_.clear();keyboard_.open(&friendName_);return;
 }
 auto items=pageItems();if(!items.empty()&&selected_<static_cast<int>(items.size())){selectedItemId_=items[static_cast<std::size_t>(selected_)].id;modal_=true;modalKind_=ModalKind::ItemDetails;selected_=0;}
}
void App::handle(const InputEvent& e){
 if(e.action==Action::Quit&&e.pressed){running_=false;return;}
 const bool wasStartDown=startDown_;
 if(e.action==Action::Start)startDown_=e.pressed;
 if(e.action==Action::Select)selectDown_=e.pressed;
 if(startDown_&&selectDown_){running_=false;return;}
 if(e.action==Action::Start&&!e.pressed&&wasStartDown&&!selectDown_){if(keyboard_.isOpen())keyboard_.activate();else activate();return;}
 if(!e.pressed)return;
 if(keyboard_.isOpen()){switch(e.action){case Action::Up:keyboard_.move(0,-1);break;case Action::Down:keyboard_.move(0,1);break;case Action::Left:keyboard_.move(-1,0);break;case Action::Right:keyboard_.move(1,0);break;case Action::Confirm:keyboard_.activate();break;case Action::Back:keyboard_.close();break;case Action::L1:keyboard_.setLayer(VirtualKeyboard::Layer::Upper);break;case Action::R1:keyboard_.setLayer(VirtualKeyboard::Layer::Symbols);break;case Action::L2:keyboard_.cursorMove(-1);break;case Action::R2:keyboard_.cursorMove(1);break;default:break;}return;}
 if(modal_){
  int count=2;
  if(modalKind_==ModalKind::RomDestination)count=5;
  else if(modalKind_==ModalKind::ExistingFolders)count=static_cast<int>(destinationFolders_.size())+1;
  else if(modalKind_==ModalKind::NewFolder)count=3;
  else if(modalKind_==ModalKind::Overwrite)count=2;
  else if(modalKind_==ModalKind::Downloading)count=1;
  else if(modalKind_==ModalKind::SocialConfirm)count=2;
  if(e.action==Action::Up)selected_=std::max(0,selected_-1);
  else if(e.action==Action::Down)selected_=std::min(std::max(0,count-1),selected_+1);
  else if(e.action==Action::Confirm)activate();
  else if(e.action==Action::Back)back();
  return;
 }
 if(page_==Page::Login){if(e.action==Action::Up)selected_=std::max(0,selected_-1);else if(e.action==Action::Down)selected_=std::min(5,selected_+1);else if(e.action==Action::Confirm)activate();else if(e.action==Action::X)showPassword_=!showPassword_;else if(e.action==Action::Y)registerMode_=!registerMode_;else if(e.action==Action::Back)selected_=4;return;}
 if(page_==Page::Chat&&!createGroupMode_&&!selectedFriend_.empty()&&e.action==Action::L2){queueSocialConfirmation("block",selectedFriend_);return;}
 if(page_==Page::Chat&&selectedGroupId_>0&&e.action==Action::L2){showGroupMembers_=!showGroupMembers_;if(showGroupMembers_)refreshGroupMembers();return;}
 if(page_==Page::Chat&&selectedGroupId_>0&&e.action==Action::R2){queueSocialConfirmation("leave_group",std::to_string(selectedGroupId_));return;}
 if(e.action==Action::L1||e.action==Action::R1){int ix=static_cast<int>(std::find(nav_.begin(),nav_.end(),page_)-nav_.begin());int step=e.action==Action::L1?-1:1;ix=(ix+step+static_cast<int>(nav_.size()))%static_cast<int>(nav_.size());setPage(nav_[static_cast<std::size_t>(ix)]);return;}
 if(e.action==Action::Back){back();return;}
 int max=static_cast<int>(pageItems().size());if(page_==Page::Home)max=3;if(page_==Page::Network)max=5;if(page_==Page::Friends)max=static_cast<int>(incoming_.size()+friends_.size()+outgoing_.size()+1);if(page_==Page::Chat)max=createGroupMode_?3:((selectedFriend_.empty()&&selectedGroupId_<0)?static_cast<int>(friends_.size()+groupIds_.size()):0);if(page_==Page::Account)max=6;
   const bool capturedPage=page_==Page::Home||page_==Page::Roms||page_==Page::Ports||page_==Page::Streaming;
  if(capturedPage&&(e.action==Action::Up||e.action==Action::Down||e.action==Action::Left||e.action==Action::Right)){
   moveCaptured(e.action);
   return;
  }
  const bool threeColumnPage=(page_==Page::Roms);
 const bool twoColumnPage=(page_==Page::Ports||page_==Page::Store||page_==Page::Search||page_==Page::Library||page_==Page::Downloads);
 if(page_==Page::Home){if(e.action==Action::Up)selected_=std::max(0,selected_-1);else if(e.action==Action::Down)selected_=std::min(2,selected_+1);}
 else if(threeColumnPage){if(e.action==Action::Up)selected_=std::max(0,selected_-3);else if(e.action==Action::Down)selected_=std::min(std::max(0,max-1),selected_+3);else if(e.action==Action::Left&&selected_%3>0)--selected_;else if(e.action==Action::Right&&selected_%3<2&&selected_+1<max)++selected_;scroll_=(selected_/6)*6;}
 else if(twoColumnPage){if(e.action==Action::Up)selected_=std::max(0,selected_-2);else if(e.action==Action::Down)selected_=std::min(std::max(0,max-1),selected_+2);else if(e.action==Action::Left&&selected_%2==1)--selected_;else if(e.action==Action::Right&&selected_%2==0&&selected_+1<max)++selected_;scroll_=(selected_/6)*6;}
 else {if(e.action==Action::Up){selected_=std::max(0,selected_-1);if(selected_<scroll_)scroll_=selected_;}else if(e.action==Action::Down){selected_=std::min(std::max(0,max-1),selected_+1);if(selected_>=scroll_+7)scroll_=selected_-6;}}
 if(e.action==Action::X){if(page_==Page::Chat){if(createGroupMode_){if(selected_==0)keyboard_.open(&groupNameDraft_);else if(selected_==1)keyboard_.open(&groupMembersDraft_);}else if(selectedGroupId_>0){showGroupMembers_=!showGroupMembers_;if(showGroupMembers_)refreshGroupMembers();}else if(!selectedFriend_.empty())reportLastMessage();}else if(page_==Page::Account){if(selected_==0)keyboard_.open(&displayNameEdit_);else if(selected_==1)keyboard_.open(&bioEdit_);else if(selected_==2)keyboard_.open(&profileNoteEdit_);}else if(page_==Page::Search)keyboard_.open(&search_);else if(page_==Page::Friends){
  const int addIndex=static_cast<int>(incoming_.size()+friends_.size()+outgoing_.size());
  if(selected_==addIndex)keyboard_.open(&friendName_);
  else if(selected_<static_cast<int>(incoming_.size())||selected_>=static_cast<int>(incoming_.size()+friends_.size()))declineOrCancelFriend();
  else queueSocialConfirmation("remove_friend",friends_[static_cast<std::size_t>(selected_-static_cast<int>(incoming_.size()))]);
 }else if(page_==Page::Chat)keyboard_.open(&chatText_);else if(page_==Page::Network){if(selected_==2)keyboard_.open(&wifiSsid_);else if(selected_==3)keyboard_.open(&wifiPass_);else runNetwork("status");}}
 else if(e.action==Action::Y){if(page_==Page::Chat){if(createGroupMode_)createGroup();else if(!selectedFriend_.empty()||selectedGroupId_>0)sendChat();else{createGroupMode_=true;selected_=0;}}else if(page_==Page::Account){static const std::vector<std::string> langs={"pt-BR","en-US","es-ES"};auto it=std::find(langs.begin(),langs.end(),accountLanguage_);int idx=it==langs.end()?0:static_cast<int>(std::distance(langs.begin(),it));accountLanguage_=langs[static_cast<std::size_t>((idx+1)%static_cast<int>(langs.size()))];accountMessage_="Idioma selecionado: "+accountLanguage_;}else if(page_==Page::Friends){
  if(selected_==static_cast<int>(incoming_.size()+friends_.size()+outgoing_.size()))keyboard_.open(&friendName_);
  else if(selected_<static_cast<int>(incoming_.size())){const std::string name=incoming_[static_cast<std::size_t>(selected_)];auto r=api_.postRaw("/api/friends/respond","{\"username\":"+json::quote(name)+",\"action\":\"accept\"}",token_);status_=r.ok()?"Pedido aceito.":r.data["error"].asString("Falha");refreshFriends();}
  else status_="Use A para abrir o amigo ou pedido selecionado.";
 }else if(page_==Page::Network){if(selected_==1)runNetwork("scan");else if(selected_==4){runNetwork("connect",wifiSsid_,wifiPass_);wifiPass_.clear();}}}
 else if(e.action==Action::Confirm)activate();
   if(page_==Page::Search)visible_=pageItems();
  if(page_==Page::Roms||page_==Page::Ports)keepCapturedVisible();
}
void App::back(){
 if(keyboard_.isOpen()){keyboard_.close();return;}
 if(modal_){
  if(modalKind_==ModalKind::Downloading){downloadCancel_=true;status_="Cancelando download...";return;}
  if(modalKind_==ModalKind::ExistingFolders||modalKind_==ModalKind::NewFolder||modalKind_==ModalKind::Overwrite){modalKind_=ModalKind::RomDestination;selected_=0;return;}
  if(modalKind_==ModalKind::RomDestination){modal_=false;modalKind_=ModalKind::ItemDetails;selected_=0;return;}
  modal_=false;modalKind_=ModalKind::ItemDetails;selected_=0;return;
 }
 if(page_==Page::Chat&&showGroupMembers_){showGroupMembers_=false;selected_=0;return;}
 if(page_==Page::Chat){if(createGroupMode_){createGroupMode_=false;groupNameDraft_.clear();groupMembersDraft_.clear();selected_=0;return;}if(!selectedFriend_.empty()||selectedGroupId_>0){selectedFriend_.clear();selectedGroupId_=-1;chatText_.clear();messages_.clear();selected_=0;return;}setPage(Page::Home);return;}
 if(page_!=Page::Home){setPage(Page::Home);return;}running_=false;
}
void App::runNetwork(const std::string& action,const std::string& ssid,const std::string& pass){
 std::string output;if(action=="connect"){std::string sudo=fs::exists("/usr/bin/sudo")?"/usr/bin/sudo":"/bin/sudo";output=runScript(sudo,{"-n",appDir_+"/scripts/usb-wifi.sh","connect"},ssid+"\n"+pass+"\n");}
 else output=runScript(appDir_+"/scripts/usb-wifi.sh",{action},"");
 wifiOutput_.clear();std::stringstream ss(output);std::string line;while(std::getline(ss,line))wifiOutput_.push_back(line);status_=output.empty()?"Script sem saída; verifique se foi instalado.":wifiOutput_.back();
}
std::string App::runScript(const std::string& script,const std::vector<std::string>& args,const std::string& input){
 int op[2],ip[2];if(pipe(op)!=0||pipe(ip)!=0)return "Falha ao criar comunicação do processo.";pid_t pid=fork();if(pid<0)return "Falha ao iniciar o script.";
 if(pid==0){dup2(ip[0],STDIN_FILENO);dup2(op[1],STDOUT_FILENO);dup2(op[1],STDERR_FILENO);close(ip[0]);close(ip[1]);close(op[0]);close(op[1]);std::vector<std::string> a{script};for(const auto& x:args)a.push_back(x);std::vector<char*> av;for(auto& x:a)av.push_back(x.data());av.push_back(nullptr);execv(script.c_str(),av.data());_exit(127);}
 close(ip[0]);close(op[1]);if(!input.empty())(void)write(ip[1],input.data(),input.size());close(ip[1]);std::string out;char buf[512];ssize_t n;while((n=read(op[0],buf,sizeof(buf)))>0)out.append(buf,static_cast<std::size_t>(n));close(op[0]);int st=0;waitpid(pid,&st,0);if(WIFEXITED(st)&&WEXITSTATUS(st)!=0)out+="\n[exit "+std::to_string(WEXITSTATUS(st))+"]";return out;
}
void App::text(const std::string& s,int x,int y,SDL_Color c,TTF_Font* f){
 if(!f)f=font_;if(!f||s.empty())return;
 std::ostringstream key;key<<static_cast<const void*>(f)<<':'<<static_cast<int>(c.r)<<':'<<static_cast<int>(c.g)<<':'<<static_cast<int>(c.b)<<':'<<static_cast<int>(c.a)<<':'<<s;
 auto it=textCache_.find(key.str());
 if(it==textCache_.end()){
  SDL_Surface* surf=TTF_RenderUTF8_Blended(f,s.c_str(),c);if(!surf)return;
  SDL_Texture* tex=SDL_CreateTextureFromSurface(renderer_,surf);int w=surf->w,h=surf->h;SDL_FreeSurface(surf);if(!tex)return;
  if(textCache_.size()>=512){auto old=textCache_.begin();if(old->second.texture)SDL_DestroyTexture(old->second.texture);textCache_.erase(old);}
  it=textCache_.emplace(key.str(),CachedText{tex,w,h}).first;
 }
 SDL_Rect d{x,y,it->second.width,it->second.height};SDL_RenderCopy(renderer_,it->second.texture,nullptr,&d);
}
void App::fill(int x,int y,int w,int h,SDL_Color c){SDL_SetRenderDrawColor(renderer_,c.r,c.g,c.b,c.a);SDL_Rect r{x,y,w,h};SDL_RenderFillRect(renderer_,&r);}
void App::outline(int x,int y,int w,int h,SDL_Color c){SDL_SetRenderDrawColor(renderer_,c.r,c.g,c.b,c.a);SDL_Rect r{x,y,w,h};SDL_RenderDrawRect(renderer_,&r);}
SDL_Texture* App::texture(const std::string& p){
 auto it=textures_.find(p);if(it!=textures_.end())return it->second;
 SDL_Surface* surface=IMG_Load(p.c_str());if(!surface)return nullptr;
 SDL_Texture* result=SDL_CreateTextureFromSurface(renderer_,surface);SDL_FreeSurface(surface);if(!result)return nullptr;
 textures_[p]=result;return result;
}
void App::image(const std::string& p,int x,int y,int w,int h){SDL_Texture* t=texture(p);if(!t)return;SDL_Rect d{x,y,w,h};SDL_RenderCopy(renderer_,t,nullptr,&d);}
void App::imageRegion(const std::string& p,const SDL_Rect& source,const SDL_Rect& destination){SDL_Texture* t=texture(p);if(t)SDL_RenderCopy(renderer_,t,&source,&destination);}
void App::drawCapturedNavigation(){}
std::array<double,4> App::capturedRect(const std::string& key,int index)const{
 const auto& hotspots=manifest_["pages"][key]["hotspots"].items();
 if(index>=0&&static_cast<std::size_t>(index)<hotspots.size()){
  const auto& h=hotspots[static_cast<std::size_t>(index)];
  return {h["x"].asNumber(),h["y"].asNumber(),h["w"].asNumber(),h["h"].asNumber()};
 }
 const double pageHeight=manifest_["pages"][key]["height"].asNumber();
 if(key=="roms"){const int n=std::max(0,index-static_cast<int>(hotspots.size()));return {12.0+(n%3)*208.0,pageHeight+(n/3)*266.5,200.0,258.5};}
 if(key=="retro"){const int n=std::max(0,index-static_cast<int>(hotspots.size()));return {12.0+(n%2)*313.0,pageHeight+(n/2)*288.5,303.0,278.5};}
 return {0.0,pageHeight,0.0,0.0};
}
void App::keepCapturedVisible(){
 const std::string key=page_==Page::Home?"home":page_==Page::Roms?"roms":page_==Page::Ports?"retro":"streaming";
 const auto& hotspots=manifest_["pages"][key]["hotspots"].items();
 const int itemCount=static_cast<int>(pageItems().size());const int count=(key=="home"||key=="streaming")?static_cast<int>(hotspots.size()):itemCount;
 if(selected_<0||selected_>=count)return;
 const auto box=capturedRect(key,selected_);const double top=box[1],bottom=box[1]+box[3];
 const double view=479.0;double height=manifest_["pages"][key]["height"].asNumber(480.0);
 if(count>static_cast<int>(hotspots.size())){const auto last=capturedRect(key,count-1);height=std::max(height,last[1]+last[3]);}
 const int maxScroll=std::max(0,static_cast<int>(height-view));
 if(top<backgroundScroll_+8)backgroundScroll_=std::max(0,static_cast<int>(top-8));
 else if(bottom>backgroundScroll_+view-8)backgroundScroll_=std::min(maxScroll,static_cast<int>(bottom-view+8));
}
void App::moveCaptured(Action action){
 const std::string key=page_==Page::Home?"home":page_==Page::Roms?"roms":page_==Page::Ports?"retro":"streaming";
 const auto& hotspots=manifest_["pages"][key]["hotspots"].items();
 const int itemCount=static_cast<int>(pageItems().size());const int count=(key=="home"||key=="streaming")?static_cast<int>(hotspots.size()):itemCount;
 if(count<=0){selected_=-1;return;}
 if(selected_<0||selected_>=count){selected_=0;keepCapturedVisible();return;}
 const auto here=capturedRect(key,selected_);const double cx=here[0]+here[2]/2.0,cy=here[1]+here[3]/2.0;
 const bool vertical=action==Action::Up||action==Action::Down;const int direction=(action==Action::Up||action==Action::Left)?-1:1;
 double best=1e30;int chosen=-1;
 for(int i=0;i<count;++i){if(i==selected_)continue;const auto other=capturedRect(key,i);const double ox=other[0]+other[2]/2.0,oy=other[1]+other[3]/2.0;const double dx=ox-cx,dy=oy-cy;
  if(vertical){if(dy*direction<=1.0)continue;}else{if(dx*direction<=1.0)continue;}
  const double score=vertical?std::abs(dy)+2.0*std::abs(dx):std::abs(dx)+2.0*std::abs(dy);
  if(score<best){best=score;chosen=i;}
 }
 if(chosen>=0)selected_=chosen;keepCapturedVisible();
}
void App::drawCapturedPage(const std::string& key){
 const int vx=150,vy=50,vw=490,vh=404;
 const double scale=static_cast<double>(vw)/640.0;
 // Reuse the original web portal's active horizontal tab strip.
 const SDL_Rect tabSource{0,70,640,48};
 const SDL_Rect tabTarget{vx,vy,vw,static_cast<int>(std::lround(48*scale))};
 imageRegion("ui/"+key+"-header.jpg",tabSource,tabTarget);
 const int bodyY=tabTarget.y+tabTarget.h;
 const int bodyHeight=vy+vh-bodyY;
 SDL_Rect clip{vx,bodyY,vw,bodyHeight};
 SDL_RenderSetClipRect(renderer_,&clip);
 fill(vx,bodyY,vw,bodyHeight,BG);
 const auto& pageInfo=manifest_["pages"][key];
 const auto& tiles=pageInfo["tiles"].items();
 int sourceOffset=std::max(0,backgroundScroll_);
 int destY=bodyY,remaining=bodyHeight;
 for(const auto& tile:tiles){
  const std::string name=tile.asString();
  SDL_Texture* tex=texture("ui/"+name);
  if(!tex)continue;
  int w=0,h=0;SDL_QueryTexture(tex,nullptr,nullptr,&w,&h);
  if(w<=0||h<=0)continue;
  if(sourceOffset>=h){sourceOffset-=h;continue;}
  const int sourceY=sourceOffset;sourceOffset=0;
  const int sourceTake=std::min(h-sourceY,static_cast<int>(std::ceil(static_cast<double>(remaining)/scale)));
  if(sourceTake<=0)continue;
  const int destH=std::min(remaining,std::max(1,static_cast<int>(std::lround(sourceTake*scale))));
  SDL_Rect src{0,sourceY,std::min(640,w),sourceTake};
  SDL_Rect dst{vx,destY,vw,destH};
  SDL_RenderCopy(renderer_,tex,&src,&dst);
  destY+=destH;remaining-=destH;
  if(remaining<=0)break;
 }
 const auto items=pageItems();
 const auto& hotspots=pageInfo["hotspots"].items();
 if(page_==Page::Roms||page_==Page::Ports){
  const std::size_t count=items.size();
  for(std::size_t i=hotspots.size();i<count;++i){
   const auto box=capturedRect(key,static_cast<int>(i));
   const int x=vx+static_cast<int>(std::lround(box[0]*scale));
   const int y=bodyY+static_cast<int>(std::lround((box[1]-backgroundScroll_)*scale));
   const int w=static_cast<int>(std::lround(box[2]*scale));
   const int h=static_cast<int>(std::lround(box[3]*scale));
   if(y>=bodyY+bodyHeight)break;if(y+h<=bodyY)continue;
   fill(x,y,w,h,PANEL2);outline(x,y,w,h,LINE);fill(x,y,w,3,ACCENT);
   if(key=="roms"){
    text(items[i].title.substr(0,27),x+7,y+14,WHITE,small_);
    text(items[i].category.substr(0,24),x+7,y+34,MUTED,small_);
    text(items[i].format+" · "+std::to_string(items[i].size/1024)+" KB",x+7,y+54,ACCENT,small_);
   }else{
    text(items[i].title.substr(0,31),x+9,y+15,WHITE,small_);
    text(items[i].category.substr(0,28),x+9,y+36,MUTED,small_);
    text(items[i].status.substr(0,29),x+9,y+57,ACCENT,small_);
   }
  }
 }
 const int count=(key=="home"||key=="streaming")?static_cast<int>(hotspots.size()):static_cast<int>(items.size());
 if(selected_>=0&&selected_<count){
  const auto box=capturedRect(key,selected_);
  const int x=vx+static_cast<int>(std::lround(box[0]*scale));
  const int y=bodyY+static_cast<int>(std::lround((box[1]-backgroundScroll_)*scale));
  const int w=static_cast<int>(std::lround(box[2]*scale));
  const int h=static_cast<int>(std::lround(box[3]*scale));
  SDL_RenderSetClipRect(renderer_,&clip);
  outline(x,y,w,h,ACCENT);
  SDL_Rect inner{x+2,y+2,std::max(1,w-4),std::max(1,h-4)};
  outline(inner.x,inner.y,inner.w,inner.h,WHITE);
 }
 SDL_RenderSetClipRect(renderer_,nullptr);
}
void App::drawLogin(){
 fill(0,0,640,480,LOGIN_BG);fill(0,0,640,58,{9,13,18,255});text("DARKZ HRZ STORE",20,12,LOGIN_WHITE,big_);text("DARK LOGIN  /  CONTA PRÓPRIA",20,68,LOGIN_GREEN,small_);fill(18,96,282,301,LOGIN_PANEL);fill(318,96,304,301,LOGIN_PANEL2);
 text(registerMode_?"CRIAR CONTA":"ENTRAR",34,112,LOGIN_WHITE,big_);text("Usuário DARK LOGIN",34,156,LOGIN_MUTED,small_);fill(32,176,250,34,selected_==0?SDL_Color{40,65,37,255}:LOGIN_BG);text(user_.empty()?"Digite seu usuário":user_,42,186,LOGIN_WHITE);
 text("Senha",34,226,LOGIN_MUTED,small_);fill(32,246,250,34,selected_==1?SDL_Color{40,65,37,255}:LOGIN_BG);text(password_.empty()?"Digite sua senha":(showPassword_?password_:std::string(password_.size(),'*')),42,256,LOGIN_WHITE);
 text(showPassword_?"Y  OCULTAR SENHA":"Y  MOSTRAR SENHA",38,294,selected_==2?LOGIN_GREEN:LOGIN_MUTED,small_);fill(32,321,250,34,selected_==3?LOGIN_GREEN:SDL_Color{43,59,40,255});text(registerMode_?"CRIAR CONTA":"ENTRAR",111,332,selected_==3?LOGIN_BG:LOGIN_WHITE,small_);
 text("ENTRAR OFFLINE / PULAR",45,367,selected_==4?LOGIN_GREEN:LOGIN_MUTED,small_);text(registerMode_?"X: já tenho conta":"X: criar conta",32,388,LOGIN_MUTED,small_);text(loginMessage_,22,416,LOGIN_RED,small_);text("A CONFIRMAR  B VOLTAR",20,458,LOGIN_MUTED,small_);
 text("TECLADO VIRTUAL",338,111,LOGIN_GREEN,small_);text("A abre o teclado do campo focado.",338,140,LOGIN_MUTED);text("L1: maiúsculas   R1: símbolos",338,166,LOGIN_MUTED);text("Camada ACC: acentos PT-BR.",338,191,LOGIN_MUTED);text("Senha nunca é salva localmente.",338,216,LOGIN_MUTED);
 if(keyboard_.isOpen())keyboard_.render(renderer_,small_,318,242,304,150,page_==Page::Login&&selected_==1&&!showPassword_);
}
void App::drawMain(){
 fill(0,0,640,480,BG);
 // Persistent DARKZ browser-style top bar.
 fill(0,0,640,49,{13,14,12,255});
 fill(0,48,640,1,LINE);
 image("assets/darkz-mark.png",11,8,31,31);
 text("DARKZ",48,5,WHITE,big_);
 text("HRZ STORE  /  GAME LIBRARY",49,29,MUTED,small_);
 text(displayName_.empty()?(offline_?"OFFLINE":"VISITANTE"):displayName_,472,17,WHITE,small_);

 // The browser portal's vertical navigation remains visible on every page.
 fill(0,49,145,405,{11,12,10,255});
 fill(144,49,1,405,LINE);
 int navY=56;
 for(std::size_t i=0;i<nav_.size();++i){
  if(i==4||i==8){
   fill(10,navY+2,124,1,LINE);
   navY+=8;
   text(i==4?"SUA BIBLIOTECA":"SOCIAL / CONTA",12,navY,MUTED,small_);
   navY+=17;
  }
  const Page item=nav_[i];
  const bool active=item==page_;
  const int y=navY;
  if(active){
   fill(5,y-1,134,19,{34,25,22,255});
   fill(5,y-1,3,19,ACCENT);
  }
  std::string label=pageTitle(item);
  if(item==Page::Network)label="REDE";
  if(item==Page::Device)label="CARTÃO R36S";
  if(item==Page::Guide)label="ASSISTENTE";
  text(label,15,y+3,active?WHITE:MUTED,small_);
  navY+=18;
 }

 const bool capturedPage=page_==Page::Home||page_==Page::Roms||page_==Page::Ports||page_==Page::Streaming;
 if(capturedPage){
  const std::string key=page_==Page::Home?"home":page_==Page::Roms?"roms":page_==Page::Ports?"retro":"streaming";
  drawCapturedPage(key);
  fill(0,454,640,26,{10,11,9,255});
  fill(0,454,640,1,LINE);
  text("A CONFIRMAR   B VOLTAR   L1/R1 PÁGINAS   START+SELECT SAIR",10,461,MUTED,small_);
  text(status_.substr(0,28),430,461,ACCENT,small_);
  return;
 }
 text(pageTitle(page_),162,62,WHITE,big_);
 text(pageHint(page_),162,91,MUTED,small_);
 fill(158,111,470,334,PANEL);
if(page_==Page::Network){const std::vector<std::string> labels={"VER STATUS","PROCURAR REDES","SSID","SENHA WI-FI","CONECTAR"};for(std::size_t i=0;i<labels.size();i++){if(static_cast<int>(i)==selected_)fill(170,134+static_cast<int>(i)*33,430,28,{48,29,25,255});text(labels[i],182,142+static_cast<int>(i)*33,static_cast<int>(i)==selected_?WHITE:MUTED,small_);}text("SSID: "+wifiSsid_,330,175,MUTED,small_);text("SENHA: "+std::string(wifiPass_.size(),'*'),330,208,MUTED,small_);for(std::size_t i=0;i<wifiOutput_.size()&&i<5;i++)text(wifiOutput_[i],174,320+static_cast<int>(i)*20,MUTED,small_);}
 else if(page_==Page::Guide){const std::vector<std::string> v={"1 [PENDENTE] Ferramentas: CMake, compilador C++17 e bibliotecas SDL2.","2 [PENDENTE] Baixar fontes; preservar a Build 008 e não formatar SD.","3 [PENDENTE] Compilar: cmake -S native -B native/build; cmake --build.","4 [PENDENTE] Testar: ctest --test-dir native/build --output-on-failure.","5 [PENDENTE] Empacotar: native/scripts/package.sh.","6 [PENDENTE] Extrair ZIP em /roms/ports, manter launcher e pasta app.","7 [PENDENTE] Configurar USB Wi-Fi e conferir driver do chipset.","8 [PENDENTE] Testar LCD, controles, login, downloads e saída no R36S."};for(std::size_t i=0;i<v.size();i++)text(v[i],174,136+static_cast<int>(i)*32,i==0?ACCENT:MUTED,small_);}
 else if(page_==Page::Device){for(std::size_t i=0;i<deviceInfo_.size();i++)text(deviceInfo_[i],174,143+static_cast<int>(i)*27,MUTED,small_);text("Leitura local somente; nada foi apagado ou movido.",174,355,ACCENT,small_);}
 else if(page_==Page::Friends){
  text("PEDIDOS RECEBIDOS",174,130,ACCENT,small_);
  int row=0;auto drawRow=[&](const std::string& label,const std::string& kind){
   const int y=154+row*27;const bool active=static_cast<int>(row)==selected_;
   if(active)fill(170,y-3,430,24,{48,29,25,255});
   text((active?"> ":"  ")+label,182,y,active?WHITE:MUTED,small_);++row;
  };
  for(const auto& name:incoming_)drawRow("ACEITAR / RECUSAR  @"+name,"incoming");
  text("AMIGOS ACEITOS",174,154+row*27+5,ACCENT,small_);row++;
  for(const auto& name:friends_)drawRow("@"+name+"  ·  ABRIR / REMOVER","friend");
  text("PEDIDOS ENVIADOS",174,154+row*27+5,ACCENT,small_);row++;
  for(const auto& name:outgoing_)drawRow("@"+name+"  ·  CANCELAR","outgoing");
  drawRow("+ ADICIONAR AMIGO","add");
  text("A ABRIR  ·  X ACEITAR  ·  Y RECUSAR/CANCELAR/REMOVER",174,425,ACCENT,small_);
}
 else if(page_==Page::Chat){
  if(createGroupMode_){
   text("CRIAR GRUPO PRIVADO",174,135,ACCENT,small_);
   const std::vector<std::string> labels={"NOME: "+groupNameDraft_,"AMIGOS ACEITOS (vírgulas): "+groupMembersDraft_,"CRIAR GRUPO"};
   for(std::size_t i=0;i<labels.size();++i){int y=170+static_cast<int>(i)*58;if(static_cast<int>(i)==selected_)fill(170,y-5,430,42,{48,29,25,255});text(labels[i],182,y,static_cast<int>(i)==selected_?WHITE:MUTED,small_);}
   text("Use de 1 a 11 amigos que já aceitaram seu pedido.",174,360,MUTED,small_);text("Y EDITAR CAMPO  ·  X CRIAR  ·  B CANCELAR",174,408,ACCENT,small_);
  }else if(!selectedFriend_.empty()||selectedGroupId_>0){
   std::string header="CONVERSA PRIVADA / @"+selectedFriend_;
   if(selectedGroupId_>0){auto gi=std::find(groupIds_.begin(),groupIds_.end(),selectedGroupId_);std::size_t ix=gi==groupIds_.end()?groupNames_.size():static_cast<std::size_t>(std::distance(groupIds_.begin(),gi));header="GRUPO / "+(ix<groupNames_.size()?groupNames_[ix]:"CHAT");}
   text(header,174,134,ACCENT,small_);
   if(showGroupMembers_&&selectedGroupId_>0){
    text("MEMBROS DO GRUPO",174,162,WHITE,small_);int y=188;
    for(std::size_t i=0;i<groupMemberNames_.size()&&i<10;++i,y+=23)text(groupMemberNames_[i],184,y,MUTED,small_);
    text("Y / L2 OCULTAR  ·  R2 SAIR DO GRUPO",174,425,ACCENT,small_);
   }else{
    int y=160;const std::size_t start=messages_.size()>10?messages_.size()-10:0;
    for(std::size_t i=start;i<messages_.size();++i,y+=21)text(messages_[i],174,y,WHITE,small_);
    fill(174,396,430,30,{8,12,17,255});text(chatText_.empty()?"A PARA DIGITAR MENSAGEM":chatText_,184,405,MUTED,small_);
    if(selectedGroupId_>0)text("Y / L2 MEMBROS  ·  R2 SAIR  ·  X ENVIAR",174,433,MUTED,small_);
    else text("Y DENUNCIAR  ·  L2 BLOQUEAR  ·  X ENVIAR",174,433,MUTED,small_);
   }
  }else{
   text("AMIGOS",174,132,ACCENT,small_);int y=156;
   for(std::size_t i=0;i<friends_.size()&&y<300;i++,y+=21)text((static_cast<int>(i)==selected_?"> ":"  ")+friends_[i],174,y,static_cast<int>(i)==selected_?WHITE:MUTED,small_);
   text("GRUPOS",390,132,ACCENT,small_);
   for(std::size_t i=0;i<groupNames_.size()&&i<10;i++)text((static_cast<int>(friends_.size()+i)==selected_?"> ":"  ")+groupNames_[i],390,156+static_cast<int>(i)*21,static_cast<int>(friends_.size()+i)==selected_?WHITE:MUTED,small_);
   text("A ABRIR  ·  X CRIAR GRUPO  ·  B VOLTAR",174,416,ACCENT,small_);
  }
 }
 else if(page_==Page::Account){text("PERFIL DARK LOGIN",174,135,ACCENT,small_);const std::vector<std::string> labels={"NOME PÚBLICO: "+displayNameEdit_,"BIO: "+bioEdit_,"RECADO DO PERFIL: "+profileNoteEdit_,"IDIOMA: "+accountLanguage_,"SALVAR PERFIL NA NUVEM","SAIR DA CONTA"};for(std::size_t i=0;i<labels.size();i++){int y=157+static_cast<int>(i)*42;if(static_cast<int>(i)==selected_)fill(170,y-4,430,34,{48,29,25,255});text(labels[i],182,y,static_cast<int>(i)==selected_?WHITE:MUTED,small_);}text(accountMessage_,174,423,ACCENT,small_);}
 else if(page_==Page::Achievements){text("DARK POINTS",174,140,ACCENT,small_);text(std::to_string(static_cast<int>(profile_["dark_points"].asNumber()))+" DP",174,164,WHITE,big_);text("NÍVEL "+std::to_string(static_cast<int>(profile_["level"].asNumber(1)))+"  ·  "+std::to_string(static_cast<int>(profile_["xp"].asNumber()))+" XP",174,205,WHITE);text("Dados carregados do seu perfil DARK LOGIN.",174,246,MUTED,small_);}
 else if(page_==Page::Settings){const std::vector<std::string> v={"IDIOMA DA CONTA: use preferências do DARK LOGIN no portal.","CONTROLES: A confirma · B volta · L1/R1 muda de página.","REDE: abra REDE / USB WI-FI no menu lateral.","ROMs: salvas em /roms/gba e /roms/psx (ou DARKZ_ROM_ROOT).","SESSÃO: token protegido com permissão 0600; senha não persiste."};for(std::size_t i=0;i<v.size();i++)text((static_cast<int>(i)==selected_?"> ":"  ")+v[i],174,145+static_cast<int>(i)*43,static_cast<int>(i)==selected_?ACCENT:MUTED,small_);}
 else if(page_==Page::Streaming){text("STREAMING / SERVIÇOS",174,140,ACCENT,small_);text("Moonlight / Sunshine: configure seu host local e cliente no ArkOS.",174,178,WHITE);text("xCloud: exige navegador/serviço externo compatível; não é emulado aqui.",174,211,MUTED);text("Esta tela não finge iniciar uma sessão de streaming.",174,260,ACCENT,small_);}
 else if(page_==Page::About){text("DARKZ × HRZ — TWO TEAMS. ONE VISION.",174,148,ACCENT,small_);text("Port nativo C++17 / SDL2 para R36S RK3326 ARM64.",174,180,WHITE);text("Portal e Worker Cloudflare continuam sendo a fonte de dados.",174,215,MUTED);text("BUILD 001 / trilha C++ independente; Build 008 preservada.",174,250,ACCENT,small_);}
 else{
  auto items=pageItems();visible_=items;const bool gridPage=(page_==Page::Home||page_==Page::Ports||page_==Page::Roms||page_==Page::Store||page_==Page::Search||page_==Page::Library||page_==Page::Downloads);if(page_==Page::Search)text("Y PESQUISAR: "+(search_.empty()?std::string("vazio"):search_),174,130,ACCENT,small_);
  if(gridPage){int y0=page_==Page::Search?164:134;for(std::size_t i=static_cast<std::size_t>(scroll_);i<items.size()&&i<static_cast<std::size_t>(scroll_+6);i++){int local=static_cast<int>(i)-scroll_,col=local%2,row=local/2,x=170+col*222,y=y0+row*91;bool active=static_cast<int>(i)==selected_;fill(x,y,210,82,active?SDL_Color{48,29,25,255}:PANEL2);outline(x,y,210,82,active?ACCENT:LINE);if(!items[i].image.empty())image(items[i].image,x+5,y+7,56,68);text(items[i].title,x+67,y+11,active?WHITE:MUTED,small_);text(items[i].category,x+67,y+31,MUTED,small_);text(items[i].status,x+67,y+52,active?ACCENT:MUTED,small_);}text(std::to_string(items.empty()?0:std::min(items.size(),static_cast<std::size_t>(selected_+1)))+" / "+std::to_string(items.size()),570,420,ACCENT,small_);}
  else {int y=134;for(std::size_t i=static_cast<std::size_t>(scroll_);i<items.size()&&i<static_cast<std::size_t>(scroll_+7);i++,y+=43){bool active=static_cast<int>(i)==selected_;if(active)fill(168,y-4,430,38,{48,29,25,255});if(!items[i].image.empty())image(items[i].image,174,y,42,31);text(items[i].title,224,y,active?WHITE:MUTED,small_);text(items[i].status,224,y+17,active?ACCENT:MUTED,small_);}}
 }
 fill(0,454,640,26,{7,10,14,255});text("A CONFIRMAR   B VOLTAR   L1/R1 PÁGINAS   START+SELECT SAIR",10,461,MUTED,small_);text(status_.substr(0,32),421,461,ACCENT,small_);if(keyboard_.isOpen())keyboard_.render(renderer_,small_);
}
void App::drawModal(){
 if(!modal_)return;
 fill(0,0,640,480,{0,0,0,205});fill(44,48,552,388,{18,23,25,252});outline(44,48,552,388,{72,82,74,255});fill(44,48,552,4,{220,75,54,255});
 if(modalKind_==ModalKind::RomDestination){
  text("DESTINO DA INSTALAÇÃO",66,66,WHITE,big_);text("ROM ROOT: "+romRoot_,68,110,ACCENT,small_);
  const auto item=std::find_if(roms_.begin(),roms_.end(),[&](const Item& x){return x.id==selectedItemId_;});
  std::string automatic=romRoot_+(item!=roms_.end()&&item->system=="PS1"?"/psx":"/gba");
  const std::vector<std::string> options={"AUTOMÁTICO  →  "+automatic,"RAIZ ROMS  →  "+romRoot_,"ESCOLHER PASTA EXISTENTE","CRIAR NOVA PASTA","CANCELAR"};
  int y=149;for(std::size_t i=0;i<options.size();++i){if(static_cast<int>(i)==selected_)fill(64,y-5,510,39,{48,29,25,255});text(options[i],78,y,static_cast<int>(i)==selected_?WHITE:MUTED,small_);y+=48;}
  if(!destinationNotice_.empty())text(destinationNotice_.substr(0,75),67,395,ACCENT,small_);
  text("A SELECIONAR  ·  B VOLTAR",67,420,MUTED,small_);return;
 }
 if(modalKind_==ModalKind::ExistingFolders){
  text("ESCOLHER PASTA EXISTENTE",66,66,WHITE,big_);text("Somente pastas dentro de "+romRoot_,68,108,ACCENT,small_);
  int y=144;std::size_t shown=std::min<std::size_t>(destinationFolders_.size(),6);
  for(std::size_t i=0;i<shown;++i){if(static_cast<int>(i)==selected_)fill(64,y-4,510,34,{48,29,25,255});text(destinationFolders_[i]+"/",78,y,static_cast<int>(i)==selected_?WHITE:MUTED,small_);y+=40;}
  const int cancel=static_cast<int>(destinationFolders_.size());if(selected_==cancel)fill(64,y-4,510,34,{48,29,25,255});text("VOLTAR",78,y,selected_==cancel?WHITE:MUTED,small_);
  if(destinationFolders_.empty())text("Crie uma pasta ou escolha o destino automático.",68,170,MUTED,small_);
  text("A SELECIONAR  ·  B VOLTAR",67,420,MUTED,small_);return;
 }
 if(modalKind_==ModalKind::NewFolder){
  text("CRIAR NOVA PASTA",66,66,WHITE,big_);text("A pasta será criada dentro de "+romRoot_,68,109,ACCENT,small_);
  if(selected_==0)fill(64,148,510,48,{48,29,25,255});else fill(64,148,510,48,{20,26,27,255});
  text(newFolderDraft_.empty()?"NOME DA PASTA (A PARA EDITAR)":newFolderDraft_,78,164,selected_==0?WHITE:MUTED,small_);
  if(selected_==1)fill(64,219,510,40,{48,29,25,255});text("CRIAR E USAR ESTA PASTA",78,231,selected_==1?WHITE:MUTED,small_);
  if(selected_==2)fill(64,274,510,40,{48,29,25,255});text("CANCELAR",78,286,selected_==2?WHITE:MUTED,small_);
  if(!destinationNotice_.empty())text(destinationNotice_.substr(0,78),68,352,ACCENT,small_);
  text("A EDITAR / CONFIRMAR  ·  B VOLTAR",67,420,MUTED,small_);
  if(keyboard_.isOpen())keyboard_.render(renderer_,small_,8,244,624,228);
  return;
 }
 if(modalKind_==ModalKind::Overwrite){
  text("ARQUIVO JÁ EXISTE",66,66,WHITE,big_);text(downloadFilename_,68,125,ACCENT,small_);
  text("Destino: "+destinationPath_,68,159,MUTED,small_);text("O arquivo antigo será mantido se o novo download falhar.",68,192,MUTED,small_);
  text("A cópia só substitui após tamanho e checksum serem validados.",68,220,MUTED,small_);
  if(selected_==0)fill(64,280,510,42,{48,29,25,255});text("SUBSTITUIR APÓS VALIDAR",78,293,selected_==0?WHITE:MUTED,small_);
  if(selected_==1)fill(64,336,510,42,{48,29,25,255});text("CANCELAR",78,349,selected_==1?WHITE:MUTED,small_);
  text("A CONFIRMAR  ·  B VOLTAR",67,420,MUTED,small_);return;
 }
 if(modalKind_==ModalKind::Downloading){
  text("BAIXANDO ROM",66,66,WHITE,big_);text(downloadTitle_,68,113,ACCENT,small_);text(downloadFilename_,68,138,MUTED,small_);
  text("DESTINO: "+destinationPath_,68,175,MUTED,small_);
  const std::uint64_t got=downloadBytes_.load(),total=downloadTotal_.load();int percent=total?static_cast<int>(std::min<std::uint64_t>(100,got*100/total)):0;
  fill(68,232,504,22,{9,14,16,255});outline(68,232,504,22,{74,88,77,255});if(total)fill(70,234,500*percent/100,18,{220,75,54,255});
  text(total?std::to_string(percent)+"%":"TRANSFERINDO",68,270,ACCENT,small_);text(std::to_string(got/1024)+" KB / "+(total?std::to_string(total/1024)+" KB":"TAMANHO DESCONHECIDO"),68,295,MUTED,small_);
  text(downloadCancel_?"CANCELANDO...  A AGUARDE":"A OU B CANCELA O DOWNLOAD",68,360,ACCENT,small_);return;
 }
 auto items=pageItems();auto it=std::find_if(items.begin(),items.end(),[&](const Item& x){return x.id==selectedItemId_;});if(it==items.end())return;
 if(!it->image.empty())image(it->image,66,78,150,115);text(it->title,238,76,WHITE,big_);text(it->category,238,111,ACCENT,small_);text(it->status,238,134,MUTED,small_);text(it->description.substr(0,90),68,214,WHITE,small_);
 text("AÇÕES",68,274,ACCENT,small_);text((selected_==0?"> ":"  ")+(std::find(favorites_.begin(),favorites_.end(),it->id)!=favorites_.end()?std::string("REMOVER FAVORITO"):std::string("ADICIONAR AOS FAVORITOS")),68,303,selected_==0?WHITE:MUTED);
 const bool isRom=std::find_if(roms_.begin(),roms_.end(),[&](const Item& item){return item.id==it->id;})!=roms_.end();text((selected_==1?"> ":"  ")+(isRom?std::string("ESCOLHER DESTINO / BAIXAR ROM"):std::string("ADICIONAR À COLEÇÃO LOCAL")),68,336,selected_==1?WHITE:MUTED);
 text("B FECHA  ·  A SELECIONA",68,420,MUTED,small_);
}
void App::draw(){SDL_SetRenderDrawColor(renderer_,BG.r,BG.g,BG.b,255);SDL_RenderClear(renderer_);if(page_==Page::Login)drawLogin();else drawMain();drawModal();SDL_RenderPresent(renderer_);}
void App::run(){
 while(running_){
  SDL_Event e;while(SDL_PollEvent(&e)){
   if(e.type==SDL_TEXTINPUT&&keyboard_.isOpen())keyboard_.insertText(e.text.text);
   if(e.type==SDL_KEYDOWN&&keyboard_.isOpen()&&e.key.keysym.sym==SDLK_BACKSPACE)keyboard_.backspace();
   if(e.type==SDL_KEYDOWN&&keyboard_.isOpen()&&(SDL_GetModState()&KMOD_CTRL)&&e.key.keysym.sym==SDLK_v){char* c=SDL_GetClipboardText();if(c){keyboard_.insertText(c);SDL_free(c);}}
   input_.process(e);
  }
  for(const auto& a:input_.takeEvents(SDL_GetTicks()))handle(a);
  if(downloadDone_.load())finishRomDownload();
  if(page_==Page::Chat&&!keyboard_.isOpen()&&(!selectedFriend_.empty()||selectedGroupId_>0)&&SDL_GetTicks()>=nextChatPoll_)refreshChat();
  draw();SDL_Delay(4);
 }
}
void App::shutdown(){
 if(downloadRunning_.load()){downloadCancel_=true;if(downloadThread_.joinable())downloadThread_.join();downloadRunning_=false;}
 else if(downloadThread_.joinable())downloadThread_.join();
 input_.shutdown();keyboard_.close();
 for(auto& kv:textures_)if(kv.second)SDL_DestroyTexture(kv.second);
 for(auto& kv:textCache_)if(kv.second.texture)SDL_DestroyTexture(kv.second.texture);textCache_.clear();
 if(font_)TTF_CloseFont(font_);if(small_&&small_!=font_)TTF_CloseFont(small_);if(big_&&big_!=font_&&big_!=small_)TTF_CloseFont(big_);
 if(renderer_)SDL_DestroyRenderer(renderer_);if(window_)SDL_DestroyWindow(window_);TTF_Quit();IMG_Quit();SDL_Quit();
}
}

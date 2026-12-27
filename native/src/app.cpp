#include "darkz/app.hpp"
#include "darkz/rom_paths.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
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
const SDL_Color BG{8,11,16,255},PANEL{16,23,34,255},PANEL2{21,30,43,255},LINE{42,55,71,255},WHITE{244,247,251,255},MUTED{155,169,184,255},GREEN{168,237,88,255},RED{241,102,102,255};
std::string envv(const char* k,const std::string& d={}){const char* p=std::getenv(k);return p&&*p?p:d;}
std::string safeName(std::string s){for(char& c:s)if(!(std::isalnum(static_cast<unsigned char>(c))||c=='.'||c=='-'||c=='_'))c='_';return s;}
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
 buildNav();loadCatalogues();loadLocal();loadSession();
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
void App::setPage(Page p){page_=p;modal_=false;selected_=0;scroll_=0;keyboard_.close();refreshPage();}
std::string App::pageTitle(Page p)const{switch(p){case Page::Home:return "INÍCIO";case Page::Ports:return "PORTS HRZ";case Page::Roms:return "ROMS";case Page::Streaming:return "STREAMING";case Page::Store:return "LOJA";case Page::Search:return "BUSCAR";case Page::Library:return "MEUS JOGOS";case Page::Downloads:return "DOWNLOADS";case Page::Chat:return "CHAT";case Page::Friends:return "AMIGOS";case Page::Achievements:return "CONQUISTAS";case Page::Account:return "MINHA CONTA";case Page::Settings:return "CONFIGURAÇÕES";case Page::About:return "SOBRE";case Page::Device:return "CARTÃO R36S";case Page::Network:return "REDE / USB WI-FI";case Page::Guide:return "ASSISTENTE";default:return "DARK LOGIN";}}
std::string App::pageHint(Page p)const{switch(p){case Page::Network:return "X STATUS  Y SCAN  /  CONFIRMAR CAMPOS E CONECTAR";case Page::Guide:return "GUIA DE PREPARAÇÃO · POWERSHELL + ARKOS";case Page::Friends:return "X ADICIONAR  Y ENVIAR/ACEITAR  B ABRIR CHAT";case Page::Account:return "X EDITAR  B SALVAR  Y ALTERAR IDIOMA";case Page::Chat:return "X ESCREVER  Y ENVIAR  L1/R1 TROCAR AMIGO";case Page::Roms:return "ABRIR ITEM E ESCOLHER BAIXAR ROM";default:return "D-PAD NAVEGAR  B CONFIRMAR  A VOLTAR  L1/R1 PÁGINAS";}}
std::vector<Item> App::pageItems()const{
 if(page_==Page::Home)return {};
 if(page_==Page::Store)return store_;
 if(page_==Page::Ports)return ports_;
 if(page_==Page::Roms)return roms_;
 if(page_==Page::Search){
  std::vector<Item> v;for(const auto& i:store_)if(search_.empty()||lower(i.title+" "+i.category).find(lower(search_))!=std::string::npos)v.push_back(i);
  for(const auto& i:roms_)if(!search_.empty()&&lower(i.title+" "+i.fileName).find(lower(search_))!=std::string::npos)v.push_back(i);\n  for(const auto& i:ports_)if(!search_.empty()&&lower(i.title+" "+i.category).find(lower(search_))!=std::string::npos)v.push_back(i);\n  return v;
 }
 if(page_==Page::Library){std::vector<Item> v;for(const auto& i:store_)if(std::find(library_.begin(),library_.end(),i.id)!=library_.end())v.push_back(i);for(const auto& i:roms_)if(std::find(downloads_.begin(),downloads_.end(),i.id)!=downloads_.end())v.push_back(i);return v;}
 if(page_==Page::Downloads){
  std::vector<Item> v;for(const auto& i:roms_)if(std::find(downloads_.begin(),downloads_.end(),i.id)!=downloads_.end())v.push_back(i);
  for(const auto& i:store_)if(std::find(downloads_.begin(),downloads_.end(),i.id)!=downloads_.end())v.push_back(i);return v;
 }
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
 if(content.empty()||content.find("<gameList")==std::string::npos||close==std::string::npos)content="<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<gameList>\n"+node+"</gameList>\n";
 else content.insert(close,node);
 const fs::path tmp=path.string()+".darkz-part";
 {std::ofstream out(tmp,std::ios::binary|std::ios::trunc);if(!out)throw std::runtime_error("Não foi possível atualizar gamelist.xml.");out<<content;out.flush();if(!out)throw std::runtime_error("Falha ao gravar gamelist.xml.");}
 if(std::rename(tmp.string().c_str(),path.string().c_str())!=0){std::remove(tmp.string().c_str());throw std::runtime_error("Não foi possível finalizar gamelist.xml.");}
}
void App::activate(){
 if(page_==Page::Login){switch(selected_){case 0:keyboard_.open(&user_);break;case 1:keyboard_.open(&password_);break;case 2:showPassword_=!showPassword_;break;case 3:submitLogin();break;case 4:offline_=true;token_.clear();setPage(Page::Home);break;case 5:registerMode_=!registerMode_;break;default:break;}return;}
 if(modal_){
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
  else if(selected_==1){if(page_==Page::Roms)downloadSelected();else{if(std::find(library_.begin(),library_.end(),it->id)==library_.end()){library_.push_back(it->id);saveLocal();if(!token_.empty())api_.postRaw("/api/profile/event","{\"type\":\"game_added\",\"ref\":"+json::quote(it->id)+"}",token_);}status_="Adicionado à coleção local; nenhum pacote foi baixado.";modal_=false;}}
  return;
 }
 if(page_==Page::Home){if(selected_==0)setPage(Page::Roms);else if(selected_==1)setPage(Page::Ports);else setPage(Page::Streaming);return;}
 if(page_==Page::Account){if(selected_==0)keyboard_.open(&displayNameEdit_);else if(selected_==1)keyboard_.open(&bioEdit_);else if(selected_==2)keyboard_.open(&profileNoteEdit_);else if(selected_==3){static const std::vector<std::string> langs={"pt-BR","en-US","es-ES"};auto it=std::find(langs.begin(),langs.end(),accountLanguage_);int idx=it==langs.end()?0:static_cast<int>(std::distance(langs.begin(),it));accountLanguage_=langs[static_cast<std::size_t>((idx+1)%static_cast<int>(langs.size()))];}else if(selected_==4)saveAccount();else if(selected_==5)logout();return;}
 if(page_==Page::Network){if(selected_==0)runNetwork("status");else if(selected_==1)runNetwork("scan");else if(selected_==2)keyboard_.open(&wifiSsid_);else if(selected_==3)keyboard_.open(&wifiPass_);else if(selected_==4){runNetwork("connect",wifiSsid_,wifiPass_);wifiPass_.clear();}return;}
 if(page_==Page::Guide){status_="Veja native/powershell/Setup-DARKZ-HRZ-STORE.ps1 e docs/NATIVE-CPP-PORT.md.";return;}
 if(page_==Page::Chat){if(createGroupMode_){if(selected_==0)keyboard_.open(&groupNameDraft_);else if(selected_==1)keyboard_.open(&groupMembersDraft_);else createGroup();return;}if(!selectedFriend_.empty()||selectedGroupId_>0){keyboard_.open(&chatText_);return;}if(selected_<static_cast<int>(friends_.size())){selectedFriend_=friends_[static_cast<std::size_t>(selected_)];selectedGroupId_=-1;refreshChat();return;}int gi=selected_-static_cast<int>(friends_.size());if(gi>=0&&gi<static_cast<int>(groupIds_.size())){selectedFriend_.clear();selectedGroupId_=groupIds_[static_cast<std::size_t>(gi)];refreshChat();}return;}
 if(page_==Page::Friends){if(!friends_.empty()&&selected_<static_cast<int>(friends_.size())){selectedFriend_=friends_[static_cast<std::size_t>(selected_)];setPage(Page::Chat);}return;}
 auto items=pageItems();if(!items.empty()&&selected_<static_cast<int>(items.size())){selectedItemId_=items[static_cast<std::size_t>(selected_)].id;modal_=true;modalKind_=ModalKind::ItemDetails;selected_=0;}
}
void App::handle(const InputEvent& e){
 if(e.action==Action::Quit&&e.pressed){running_=false;return;}
 if(e.action==Action::Start)startDown_=e.pressed;if(e.action==Action::Select)selectDown_=e.pressed;if(startDown_&&selectDown_){running_=false;return;}if(!e.pressed)return;
 if(keyboard_.isOpen()){switch(e.action){case Action::Up:keyboard_.move(0,-1);break;case Action::Down:keyboard_.move(0,1);break;case Action::Left:keyboard_.move(-1,0);break;case Action::Right:keyboard_.move(1,0);break;case Action::Confirm:keyboard_.activate();break;case Action::Back:keyboard_.close();break;case Action::L1:keyboard_.setLayer(VirtualKeyboard::Layer::Upper);break;case Action::R1:keyboard_.setLayer(VirtualKeyboard::Layer::Symbols);break;case Action::L2:keyboard_.cursorMove(-1);break;case Action::R2:keyboard_.cursorMove(1);break;default:break;}return;}
 if(modal_){
  int count=2;
  if(modalKind_==ModalKind::RomDestination)count=5;
  else if(modalKind_==ModalKind::ExistingFolders)count=static_cast<int>(destinationFolders_.size())+1;
  else if(modalKind_==ModalKind::NewFolder)count=3;
  else if(modalKind_==ModalKind::Overwrite)count=2;
  else if(modalKind_==ModalKind::Downloading)count=1;
  if(e.action==Action::Up)selected_=std::max(0,selected_-1);
  else if(e.action==Action::Down)selected_=std::min(std::max(0,count-1),selected_+1);
  else if(e.action==Action::Confirm)activate();
  else if(e.action==Action::Back)back();
  return;
 }
 if(page_==Page::Login){if(e.action==Action::Up)selected_=std::max(0,selected_-1);else if(e.action==Action::Down)selected_=std::min(5,selected_+1);else if(e.action==Action::Confirm)activate();else if(e.action==Action::X)showPassword_=!showPassword_;else if(e.action==Action::Y)registerMode_=!registerMode_;else if(e.action==Action::Back)selected_=4;return;}
 if(e.action==Action::L1||e.action==Action::R1){int ix=static_cast<int>(std::find(nav_.begin(),nav_.end(),page_)-nav_.begin());int step=e.action==Action::L1?-1:1;ix=(ix+step+static_cast<int>(nav_.size()))%static_cast<int>(nav_.size());setPage(nav_[static_cast<std::size_t>(ix)]);return;}
 if(e.action==Action::Back){back();return;}
 int max=static_cast<int>(pageItems().size());if(page_==Page::Home)max=3;if(page_==Page::Network)max=5;if(page_==Page::Friends)max=static_cast<int>(friends_.size());if(page_==Page::Chat)max=createGroupMode_?3:((selectedFriend_.empty()&&selectedGroupId_<0)?static_cast<int>(friends_.size()+groupIds_.size()):0);if(page_==Page::Account)max=6;
 const bool threeColumnPage=(page_==Page::Roms);
 const bool twoColumnPage=(page_==Page::Ports||page_==Page::Store||page_==Page::Search||page_==Page::Library||page_==Page::Downloads);
 if(page_==Page::Home){if(e.action==Action::Up)selected_=std::max(0,selected_-1);else if(e.action==Action::Down)selected_=std::min(2,selected_+1);}
 else if(threeColumnPage){if(e.action==Action::Up)selected_=std::max(0,selected_-3);else if(e.action==Action::Down)selected_=std::min(std::max(0,max-1),selected_+3);else if(e.action==Action::Left&&selected_%3>0)--selected_;else if(e.action==Action::Right&&selected_%3<2&&selected_+1<max)++selected_;scroll_=(selected_/6)*6;}
 else if(twoColumnPage){if(e.action==Action::Up)selected_=std::max(0,selected_-2);else if(e.action==Action::Down)selected_=std::min(std::max(0,max-1),selected_+2);else if(e.action==Action::Left&&selected_%2==1)--selected_;else if(e.action==Action::Right&&selected_%2==0&&selected_+1<max)++selected_;scroll_=(selected_/6)*6;}
 else {if(e.action==Action::Up){selected_=std::max(0,selected_-1);if(selected_<scroll_)scroll_=selected_;}else if(e.action==Action::Down){selected_=std::min(std::max(0,max-1),selected_+1);if(selected_>=scroll_+7)scroll_=selected_-6;}}
 if(e.action==Action::X){if(page_==Page::Chat){if(createGroupMode_){if(selected_==0)keyboard_.open(&groupNameDraft_);else if(selected_==1)keyboard_.open(&groupMembersDraft_);}else if(!selectedFriend_.empty()||selectedGroupId_>0)keyboard_.open(&chatText_);}else if(page_==Page::Account){if(selected_==0)keyboard_.open(&displayNameEdit_);else if(selected_==1)keyboard_.open(&bioEdit_);else if(selected_==2)keyboard_.open(&profileNoteEdit_);}else if(page_==Page::Search)keyboard_.open(&search_);else if(page_==Page::Friends)keyboard_.open(&friendName_);else if(page_==Page::Chat)keyboard_.open(&chatText_);else if(page_==Page::Network){if(selected_==2)keyboard_.open(&wifiSsid_);else if(selected_==3)keyboard_.open(&wifiPass_);else runNetwork("status");}}
 else if(e.action==Action::Y){if(page_==Page::Chat){if(createGroupMode_)createGroup();else if(!selectedFriend_.empty()||selectedGroupId_>0)sendChat();else{createGroupMode_=true;selected_=0;}}else if(page_==Page::Account){static const std::vector<std::string> langs={"pt-BR","en-US","es-ES"};auto it=std::find(langs.begin(),langs.end(),accountLanguage_);int idx=it==langs.end()?0:static_cast<int>(std::distance(langs.begin(),it));accountLanguage_=langs[static_cast<std::size_t>((idx+1)%static_cast<int>(langs.size()))];accountMessage_="Idioma selecionado: "+accountLanguage_;}else if(page_==Page::Friends){if(!friendName_.empty()){auto r=api_.postRaw("/api/friends/request","{\"username\":"+json::quote(friendName_)+"}",token_);status_=r.data["message"].asString(r.data["error"].asString("Solicitação enviada."));friendName_.clear();refreshFriends();}else if(!incoming_.empty()){auto r=api_.postRaw("/api/friends/respond","{\"username\":"+json::quote(incoming_[0])+",\"action\":\"accept\"}",token_);status_=r.ok()?"Pedido aceito.":r.data["error"].asString("Falha");refreshFriends();}}else if(page_==Page::Network){if(selected_==1)runNetwork("scan");else if(selected_==4){runNetwork("connect",wifiSsid_,wifiPass_);wifiPass_.clear();}}}
 else if(e.action==Action::Confirm)activate();
 if(page_==Page::Search)visible_=pageItems();
}
void App::back(){
 if(keyboard_.isOpen()){keyboard_.close();return;}
 if(modal_){
  if(modalKind_==ModalKind::Downloading){downloadCancel_=true;status_="Cancelando download...";return;}
  if(modalKind_==ModalKind::ExistingFolders||modalKind_==ModalKind::NewFolder||modalKind_==ModalKind::Overwrite){modalKind_=ModalKind::RomDestination;selected_=0;return;}
  if(modalKind_==ModalKind::RomDestination){modal_=false;modalKind_=ModalKind::ItemDetails;selected_=0;return;}
  modal_=false;modalKind_=ModalKind::ItemDetails;selected_=0;return;
 }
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
void App::drawCapturedNavigation(){
 const std::vector<std::pair<std::string,Page>> tabs={{"ROMS",Page::Roms},{"PORTS",Page::Ports},{"STREAM",Page::Streaming}};
 for(std::size_t i=0;i<tabs.size();++i){
  int x=210+static_cast<int>(i)*116;bool active=page_==tabs[i].second;
  fill(x,88,112,24,active?SDL_Color{220,75,54,255}:SDL_Color{20,22,18,230});
  outline(x,88,112,24,active?SDL_Color{245,241,230,255}:SDL_Color{67,74,61,255});
  text(tabs[i].first,x+30,95,active?WHITE:MUTED,small_);
 }
}
void App::drawCapturedPage(const std::string& key){
 fill(0,0,640,480,{16,17,15,255});
 image("ui/"+key+"-header.jpg",0,0,640,118);
 const std::vector<std::string> tiles=key=="home"?std::vector<std::string>{"ui/home-00.jpg"}:
  key=="roms"?std::vector<std::string>{"ui/roms-00.jpg","ui/roms-01.jpg"}:
  key=="retro"?std::vector<std::string>{"ui/retro-00.jpg","ui/retro-01.jpg","ui/retro-02.jpg","ui/retro-03.jpg","ui/retro-04.jpg","ui/retro-05.jpg"}:
  std::vector<std::string>{"ui/streaming-00.jpg"};
 int destinationY=118;int crop=backgroundScroll_;
 for(const auto& name:tiles){
  SDL_Texture* t=texture(name);if(!t)continue;
  int w=0,h=0;SDL_QueryTexture(t,nullptr,nullptr,&w,&h);if(w<=0||h<=0)continue;
  if(crop>=h){crop-=h;continue;}
  int sourceY=crop;crop=0;int take=std::min(480-destinationY,h-sourceY);if(take<=0)continue;
  SDL_Rect src{0,sourceY,std::min(640,w),take};SDL_Rect dst{0,destinationY,640,take};SDL_RenderCopy(renderer_,t,&src,&dst);
  destinationY+=take;if(destinationY>=480)break;
 }
 drawCapturedNavigation();
 if(page_==Page::Home){
  const std::vector<std::string> labels={"ROMS","PORTS / RETRO","STREAMING"};
  const std::vector<std::string> desc={"YOUR GAMES · YOUR DUMPS","RETRO HORIZON / DARKZ","CLOUD & LOCAL SESSIONS"};
  for(std::size_t i=0;i<labels.size();++i){int y=156+static_cast<int>(i)*94;bool active=static_cast<int>(i)==selected_;fill(14,y,612,80,active?SDL_Color{45,43,34,242}:SDL_Color{18,21,18,225});outline(14,y,612,80,active?SDL_Color{220,75,54,255}:SDL_Color{70,76,63,255});fill(14,y,5,80,{220,75,54,255});text("0"+std::to_string(i+1),32,y+12,GREEN,small_);text(labels[i],82,y+12,WHITE,big_);text(desc[i],82,y+47,MUTED,small_);}
 }else if(page_==Page::Roms){
  const auto items=pageItems();text("DARKZ CLOUD  /  GAME BOY ADVANCE + PLAYSTATION",18,128,WHITE,small_);
  for(std::size_t i=static_cast<std::size_t>(scroll_);i<items.size()&&i<static_cast<std::size_t>(scroll_+6);++i){
   int local=static_cast<int>(i)-scroll_,col=local%3,row=local/3,x=12+col*208,y=154+row*138;bool active=static_cast<int>(i)==selected_;
   fill(x,y,200,126,active?SDL_Color{54,48,37,247}:SDL_Color{19,23,20,240});outline(x,y,200,126,active?SDL_Color{220,75,54,255}:SDL_Color{64,72,59,255});
   fill(x,y,200,4,{220,75,54,255});text(items[i].title.substr(0,25),x+9,y+14,active?WHITE:MUTED,small_);text(items[i].category,x+9,y+39,MUTED,small_);
   text(items[i].format.empty()?items[i].system:items[i].format,x+9,y+66,GREEN,small_);text(items[i].size?std::to_string(items[i].size/1024)+" KB":"SIZE N/A",x+9,y+91,MUTED,small_);
  }
  text(items.empty()?"CATÁLOGO VAZIO / VERIFIQUE A REDE":std::to_string(std::min(items.size(),static_cast<std::size_t>(selected_+1)))+" / "+std::to_string(items.size())+" ROMS",18,437,GREEN,small_);
 }else if(page_==Page::Ports){
  const auto items=pageItems();text("RETRO HORIZON  /  PORTS E PROJETOS",18,128,WHITE,small_);
  for(std::size_t i=static_cast<std::size_t>(scroll_);i<items.size()&&i<static_cast<std::size_t>(scroll_+6);++i){
   int local=static_cast<int>(i)-scroll_,col=local%2,row=local/2,x=12+col*312,y=154+row*92;bool active=static_cast<int>(i)==selected_;
   fill(x,y,303,82,active?SDL_Color{54,48,37,247}:SDL_Color{19,23,20,240});outline(x,y,303,82,active?SDL_Color{220,75,54,255}:SDL_Color{64,72,59,255});
   text(items[i].title.substr(0,29),x+11,y+11,active?WHITE:MUTED,small_);text(items[i].category.substr(0,37),x+11,y+34,MUTED,small_);text(items[i].status.substr(0,36),x+11,y+57,GREEN,small_);
  }
  text("ITENS SEM PACOTE PUBLICADO NÃO PODEM SER INSTALADOS.",18,437,GREEN,small_);
 }else if(page_==Page::Streaming){
  const std::vector<std::string> labels={"CLOUD GAMING","PC STREAMING","RECENT SESSIONS"};
  const std::vector<std::string> desc={"Conexões externas e serviços de nuvem.","Conecte o PC pela rede local com um cliente compatível.","Histórico real das sessões após integração do motor."};
  for(std::size_t i=0;i<labels.size();++i){int y=154+static_cast<int>(i)*90;bool active=static_cast<int>(i)==selected_;fill(12,y,616,78,active?SDL_Color{54,48,37,247}:SDL_Color{19,23,20,240});outline(12,y,616,78,active?SDL_Color{220,75,54,255}:SDL_Color{64,72,59,255});text(labels[i],30,y+12,WHITE,big_);text(desc[i],30,y+48,MUTED,small_);}
 }
}
void App::drawLogin(){
 fill(0,0,640,480,BG);fill(0,0,640,58,{9,13,18,255});text("DARKZ HRZ STORE",20,12,WHITE,big_);text("DARK LOGIN  /  CONTA PRÓPRIA",20,68,GREEN,small_);fill(18,96,282,301,PANEL);fill(318,96,304,301,PANEL2);
 text(registerMode_?"CRIAR CONTA":"ENTRAR",34,112,WHITE,big_);text("Usuário DARK LOGIN",34,156,MUTED,small_);fill(32,176,250,34,selected_==0?SDL_Color{40,65,37,255}:BG);text(user_.empty()?"Digite seu usuário":user_,42,186,WHITE);
 text("Senha",34,226,MUTED,small_);fill(32,246,250,34,selected_==1?SDL_Color{40,65,37,255}:BG);text(password_.empty()?"Digite sua senha":(showPassword_?password_:std::string(password_.size(),'*')),42,256,WHITE);
 text(showPassword_?"X  OCULTAR SENHA":"X  MOSTRAR SENHA",38,294,selected_==2?GREEN:MUTED,small_);fill(32,321,250,34,selected_==3?GREEN:SDL_Color{43,59,40,255});text(registerMode_?"CRIAR CONTA":"ENTRAR",111,332,selected_==3?BG:WHITE,small_);
 text("ENTRAR OFFLINE / PULAR",45,367,selected_==4?GREEN:MUTED,small_);text(registerMode_?"Y: já tenho conta":"Y: criar conta",32,388,MUTED,small_);text(loginMessage_,22,416,RED,small_);text("B CONFIRMAR  A VOLTAR",20,458,MUTED,small_);
 text("TECLADO VIRTUAL",338,111,GREEN,small_);text("B abre o teclado do campo focado.",338,140,MUTED);text("L1: maiúsculas   R1: símbolos",338,166,MUTED);text("Camada ACC: acentos PT-BR.",338,191,MUTED);text("Senha nunca é salva localmente.",338,216,MUTED);
 if(keyboard_.isOpen())keyboard_.render(renderer_,small_,318,242,304,150,page_==Page::Login&&selected_==1&&!showPassword_);
}
void App::drawMain(){
 if(page_==Page::Home||page_==Page::Roms||page_==Page::Ports||page_==Page::Streaming){
  const std::string key=page_==Page::Home?"home":page_==Page::Roms?"roms":page_==Page::Ports?"retro":"streaming";
  drawCapturedPage(key);
  fill(0,454,640,26,{8,10,12,235});
  text("B CONFIRMAR   A VOLTAR   L1/R1 NAVEGAR   START+SELECT SAIR",10,461,{208,216,203,255},small_);
  text(status_.substr(0,34),432,461,{220,75,54,255},small_);
  if(keyboard_.isOpen())keyboard_.render(renderer_,small_);
  return;
 }
 fill(0,0,640,480,BG);fill(0,0,640,54,{9,13,18,255});text("DARKZ",17,9,GREEN,big_);text("HRZ STORE",100,16,WHITE,small_);text(displayName_.empty()?(offline_?"OFFLINE":"VISITANTE"):displayName_,425,18,WHITE,small_);fill(0,54,146,400,{10,14,19,255});fill(145,54,1,400,LINE);
 for(std::size_t i=0;i<nav_.size();i++){int y=59+static_cast<int>(i)*22;if(nav_[i]==page_)fill(6,y-2,134,22,{34,55,31,255});text(pageTitle(nav_[i]),14,y,nav_[i]==page_?GREEN:MUTED,small_);}
 text(pageTitle(page_),162,65,WHITE,big_);text(pageHint(page_),162,94,MUTED,small_);fill(158,119,470,325,PANEL);
 if(page_==Page::Network){const std::vector<std::string> labels={"VER STATUS","PROCURAR REDES","SSID","SENHA WI-FI","CONECTAR"};for(std::size_t i=0;i<labels.size();i++){if(static_cast<int>(i)==selected_)fill(170,134+static_cast<int>(i)*33,430,28,{35,57,31,255});text(labels[i],182,142+static_cast<int>(i)*33,static_cast<int>(i)==selected_?WHITE:MUTED,small_);}text("SSID: "+wifiSsid_,330,175,MUTED,small_);text("SENHA: "+std::string(wifiPass_.size(),'*'),330,208,MUTED,small_);for(std::size_t i=0;i<wifiOutput_.size()&&i<5;i++)text(wifiOutput_[i],174,320+static_cast<int>(i)*20,MUTED,small_);}
 else if(page_==Page::Guide){const std::vector<std::string> v={"1 [PENDENTE] Ferramentas: CMake, compilador C++17 e bibliotecas SDL2.","2 [PENDENTE] Baixar fontes; preservar a Build 008 e não formatar SD.","3 [PENDENTE] Compilar: cmake -S native -B native/build; cmake --build.","4 [PENDENTE] Testar: ctest --test-dir native/build --output-on-failure.","5 [PENDENTE] Empacotar: native/scripts/package.sh.","6 [PENDENTE] Extrair ZIP em /roms/ports, manter launcher e pasta app.","7 [PENDENTE] Configurar USB Wi-Fi e conferir driver do chipset.","8 [PENDENTE] Testar LCD, controles, login, downloads e saída no R36S."};for(std::size_t i=0;i<v.size();i++)text(v[i],174,136+static_cast<int>(i)*32,i==0?GREEN:MUTED,small_);}
 else if(page_==Page::Device){for(std::size_t i=0;i<deviceInfo_.size();i++)text(deviceInfo_[i],174,143+static_cast<int>(i)*27,MUTED,small_);text("Leitura local somente; nada foi apagado ou movido.",174,355,GREEN,small_);}
 else if(page_==Page::Friends){text("AMIGOS ACEITOS",174,133,GREEN,small_);int y=157;for(std::size_t i=0;i<friends_.size()&&y<306;i++,y+=22)text((static_cast<int>(i)==selected_?"> ":"  ")+friends_[i],174,y,static_cast<int>(i)==selected_?WHITE:MUTED);text("PEDIDOS RECEBIDOS",174,320,GREEN,small_);for(std::size_t i=0;i<incoming_.size()&&i<3;i++)text(incoming_[i]+"  (Y aceita)",174,343+static_cast<int>(i)*20,MUTED,small_);text("X: digitar usuário  ·  Y: enviar pedido ou aceitar",174,420,MUTED,small_);}
 else if(page_==Page::Chat){if(createGroupMode_){text("CRIAR GRUPO PRIVADO",174,135,GREEN,small_);const std::vector<std::string> labels={"NOME: "+groupNameDraft_,"AMIGOS ACEITOS (vírgulas): "+groupMembersDraft_,"CRIAR GRUPO"};for(std::size_t i=0;i<labels.size();++i){int y=170+static_cast<int>(i)*58;if(static_cast<int>(i)==selected_)fill(170,y-5,430,42,{35,57,31,255});text(labels[i],182,y,static_cast<int>(i)==selected_?WHITE:MUTED,small_);}text("Use de 1 a 11 amigos que já aceitaram seu pedido.",174,360,MUTED,small_);text("X editar campo · B criar · A cancelar",174,408,GREEN,small_);}else if(!selectedFriend_.empty()||selectedGroupId_>0){std::string header="CONVERSA PRIVADA / @"+selectedFriend_;if(selectedGroupId_>0){auto gi=std::find(groupIds_.begin(),groupIds_.end(),selectedGroupId_);std::size_t ix=gi==groupIds_.end()?groupNames_.size():static_cast<std::size_t>(std::distance(groupIds_.begin(),gi));header="GRUPO / "+(ix<groupNames_.size()?groupNames_[ix]:"CHAT");}text(header,174,134,GREEN,small_);int y=160;for(std::size_t i=0;i<messages_.size()&&i<10;i++,y+=21)text(messages_[i],174,y,WHITE,small_);fill(174,396,430,30,{8,12,17,255});text(chatText_.empty()?"X para digitar mensagem":chatText_,184,405,MUTED,small_);text("Limites, bloqueios e filtros são aplicados pelo Worker.",174,433,MUTED,small_);}else{text("AMIGOS",174,132,GREEN,small_);int y=156;for(std::size_t i=0;i<friends_.size()&&y<300;i++,y+=21)text((static_cast<int>(i)==selected_?"> ":"  ")+friends_[i],174,y,static_cast<int>(i)==selected_?WHITE:MUTED,small_);text("GRUPOS",390,132,GREEN,small_);for(std::size_t i=0;i<groupNames_.size()&&i<10;i++)text((static_cast<int>(friends_.size()+i)==selected_?"> ":"  ")+groupNames_[i],390,156+static_cast<int>(i)*21,static_cast<int>(friends_.size()+i)==selected_?WHITE:MUTED,small_);text("B abrir conversa · Y criar grupo · A voltar",174,416,GREEN,small_);}}
 else if(page_==Page::Account){text("PERFIL DARK LOGIN",174,135,GREEN,small_);const std::vector<std::string> labels={"NOME PÚBLICO: "+displayNameEdit_,"BIO: "+bioEdit_,"RECADO DO PERFIL: "+profileNoteEdit_,"IDIOMA: "+accountLanguage_,"SALVAR PERFIL NA NUVEM","SAIR DA CONTA"};for(std::size_t i=0;i<labels.size();i++){int y=157+static_cast<int>(i)*42;if(static_cast<int>(i)==selected_)fill(170,y-4,430,34,{35,57,31,255});text(labels[i],182,y,static_cast<int>(i)==selected_?WHITE:MUTED,small_);}text(accountMessage_,174,423,GREEN,small_);}
 else if(page_==Page::Achievements){text("DARK POINTS",174,140,GREEN,small_);text(std::to_string(static_cast<int>(profile_["dark_points"].asNumber()))+" DP",174,164,WHITE,big_);text("NÍVEL "+std::to_string(static_cast<int>(profile_["level"].asNumber(1)))+"  ·  "+std::to_string(static_cast<int>(profile_["xp"].asNumber()))+" XP",174,205,WHITE);text("Dados carregados do seu perfil DARK LOGIN.",174,246,MUTED,small_);}
 else if(page_==Page::Settings){const std::vector<std::string> v={"IDIOMA DA CONTA: use preferências do DARK LOGIN no portal.","CONTROLES: B confirma · A volta · L1/R1 muda de página.","REDE: abra REDE / USB WI-FI no menu lateral.","ROMs: salvas em /roms/gba e /roms/psx (ou DARKZ_ROM_ROOT).","SESSÃO: token protegido com permissão 0600; senha não persiste."};for(std::size_t i=0;i<v.size();i++)text((static_cast<int>(i)==selected_?"> ":"  ")+v[i],174,145+static_cast<int>(i)*43,static_cast<int>(i)==selected_?GREEN:MUTED,small_);}
 else if(page_==Page::Streaming){text("STREAMING / SERVIÇOS",174,140,GREEN,small_);text("Moonlight / Sunshine: configure seu host local e cliente no ArkOS.",174,178,WHITE);text("xCloud: exige navegador/serviço externo compatível; não é emulado aqui.",174,211,MUTED);text("Esta tela não finge iniciar uma sessão de streaming.",174,260,RED,small_);}
 else if(page_==Page::About){text("DARKZ × HRZ — TWO TEAMS. ONE VISION.",174,148,GREEN,small_);text("Port nativo C++17 / SDL2 para R36S RK3326 ARM64.",174,180,WHITE);text("Portal e Worker Cloudflare continuam sendo a fonte de dados.",174,215,MUTED);text("BUILD 001 / trilha C++ independente; Build 008 preservada.",174,250,RED,small_);}
 else{
  auto items=pageItems();visible_=items;const bool gridPage=(page_==Page::Home||page_==Page::Ports||page_==Page::Roms||page_==Page::Store||page_==Page::Search||page_==Page::Library||page_==Page::Downloads);if(page_==Page::Search)text("X PESQUISAR: "+(search_.empty()?std::string("vazio"):search_),174,130,GREEN,small_);
  if(gridPage){int y0=page_==Page::Search?164:134;for(std::size_t i=static_cast<std::size_t>(scroll_);i<items.size()&&i<static_cast<std::size_t>(scroll_+6);i++){int local=static_cast<int>(i)-scroll_,col=local%2,row=local/2,x=170+col*222,y=y0+row*91;bool active=static_cast<int>(i)==selected_;fill(x,y,210,82,active?SDL_Color{35,57,31,255}:PANEL2);outline(x,y,210,82,active?GREEN:LINE);if(!items[i].image.empty())image(items[i].image,x+5,y+7,56,68);text(items[i].title,x+67,y+11,active?WHITE:MUTED,small_);text(items[i].category,x+67,y+31,MUTED,small_);text(items[i].status,x+67,y+52,active?GREEN:MUTED,small_);}text(std::to_string(items.empty()?0:std::min(items.size(),static_cast<std::size_t>(selected_+1)))+" / "+std::to_string(items.size()),570,420,GREEN,small_);}
  else {int y=134;for(std::size_t i=static_cast<std::size_t>(scroll_);i<items.size()&&i<static_cast<std::size_t>(scroll_+7);i++,y+=43){bool active=static_cast<int>(i)==selected_;if(active)fill(168,y-4,430,38,{35,57,31,255});if(!items[i].image.empty())image(items[i].image,174,y,42,31);text(items[i].title,224,y,active?WHITE:MUTED,small_);text(items[i].status,224,y+17,active?GREEN:MUTED,small_);}}
 }
 fill(0,454,640,26,{7,10,14,255});text("B CONFIRMAR   A VOLTAR   L1/R1 PÁGINAS   START+SELECT SAIR",10,461,MUTED,small_);text(status_.substr(0,32),421,461,GREEN,small_);if(keyboard_.isOpen())keyboard_.render(renderer_,small_);
}
void App::drawModal(){
 if(!modal_)return;
 fill(0,0,640,480,{0,0,0,205});fill(44,48,552,388,{18,23,25,252});outline(44,48,552,388,{72,82,74,255});fill(44,48,552,4,{220,75,54,255});
 if(modalKind_==ModalKind::RomDestination){
  text("DESTINO DA INSTALAÇÃO",66,66,WHITE,big_);text("ROM ROOT: "+romRoot_,68,110,GREEN,small_);
  const auto item=std::find_if(roms_.begin(),roms_.end(),[&](const Item& x){return x.id==selectedItemId_;});
  std::string automatic=romRoot_+(item!=roms_.end()&&item->system=="PS1"?"/psx":"/gba");
  const std::vector<std::string> options={"AUTOMÁTICO  →  "+automatic,"RAIZ ROMS  →  "+romRoot_,"ESCOLHER PASTA EXISTENTE","CRIAR NOVA PASTA","CANCELAR"};
  int y=149;for(std::size_t i=0;i<options.size();++i){if(static_cast<int>(i)==selected_)fill(64,y-5,510,39,{54,48,37,255});text(options[i],78,y,static_cast<int>(i)==selected_?WHITE:MUTED,small_);y+=48;}
  if(!destinationNotice_.empty())text(destinationNotice_.substr(0,75),67,395,RED,small_);
  text("B SELECIONAR  ·  A VOLTAR",67,420,MUTED,small_);return;
 }
 if(modalKind_==ModalKind::ExistingFolders){
  text("ESCOLHER PASTA EXISTENTE",66,66,WHITE,big_);text("Somente pastas dentro de "+romRoot_,68,108,GREEN,small_);
  int y=144;std::size_t shown=std::min<std::size_t>(destinationFolders_.size(),6);
  for(std::size_t i=0;i<shown;++i){if(static_cast<int>(i)==selected_)fill(64,y-4,510,34,{54,48,37,255});text(destinationFolders_[i]+"/",78,y,static_cast<int>(i)==selected_?WHITE:MUTED,small_);y+=40;}
  const int cancel=static_cast<int>(destinationFolders_.size());if(selected_==cancel)fill(64,y-4,510,34,{54,48,37,255});text("VOLTAR",78,y,selected_==cancel?WHITE:MUTED,small_);
  if(destinationFolders_.empty())text("Crie uma pasta ou escolha o destino automático.",68,170,MUTED,small_);
  text("B SELECIONAR  ·  A VOLTAR",67,420,MUTED,small_);return;
 }
 if(modalKind_==ModalKind::NewFolder){
  text("CRIAR NOVA PASTA",66,66,WHITE,big_);text("A pasta será criada dentro de "+romRoot_,68,109,GREEN,small_);
  if(selected_==0)fill(64,148,510,48,{54,48,37,255});else fill(64,148,510,48,{20,26,27,255});
  text(newFolderDraft_.empty()?"NOME DA PASTA (B PARA EDITAR)":newFolderDraft_,78,164,selected_==0?WHITE:MUTED,small_);
  if(selected_==1)fill(64,219,510,40,{54,48,37,255});text("CRIAR E USAR ESTA PASTA",78,231,selected_==1?WHITE:MUTED,small_);
  if(selected_==2)fill(64,274,510,40,{54,48,37,255});text("CANCELAR",78,286,selected_==2?WHITE:MUTED,small_);
  if(!destinationNotice_.empty())text(destinationNotice_.substr(0,78),68,352,RED,small_);
  text("B EDITAR / CONFIRMAR  ·  A VOLTAR",67,420,MUTED,small_);
  if(keyboard_.isOpen())keyboard_.render(renderer_,small_,8,244,624,228);
  return;
 }
 if(modalKind_==ModalKind::Overwrite){
  text("ARQUIVO JÁ EXISTE",66,66,WHITE,big_);text(downloadFilename_,68,125,GREEN,small_);
  text("Destino: "+destinationPath_,68,159,MUTED,small_);text("O arquivo antigo será mantido se o novo download falhar.",68,192,MUTED,small_);
  text("A cópia só substitui após tamanho e checksum serem validados.",68,220,MUTED,small_);
  if(selected_==0)fill(64,280,510,42,{54,48,37,255});text("SUBSTITUIR APÓS VALIDAR",78,293,selected_==0?WHITE:MUTED,small_);
  if(selected_==1)fill(64,336,510,42,{54,48,37,255});text("CANCELAR",78,349,selected_==1?WHITE:MUTED,small_);
  text("B CONFIRMAR  ·  A VOLTAR",67,420,MUTED,small_);return;
 }
 if(modalKind_==ModalKind::Downloading){
  text("BAIXANDO ROM",66,66,WHITE,big_);text(downloadTitle_,68,113,GREEN,small_);text(downloadFilename_,68,138,MUTED,small_);
  text("DESTINO: "+destinationPath_,68,175,MUTED,small_);
  const std::uint64_t got=downloadBytes_.load(),total=downloadTotal_.load();int percent=total?static_cast<int>(std::min<std::uint64_t>(100,got*100/total)):0;
  fill(68,232,504,22,{9,14,16,255});outline(68,232,504,22,{74,88,77,255});if(total)fill(70,234,500*percent/100,18,{220,75,54,255});
  text(total?std::to_string(percent)+"%":"TRANSFERINDO",68,270,GREEN,small_);text(std::to_string(got/1024)+" KB / "+(total?std::to_string(total/1024)+" KB":"TAMANHO DESCONHECIDO"),68,295,MUTED,small_);
  text(downloadCancel_?"CANCELANDO...  A AGUARDE":"A OU B CANCELA O DOWNLOAD",68,360,RED,small_);return;
 }
 auto items=pageItems();auto it=std::find_if(items.begin(),items.end(),[&](const Item& x){return x.id==selectedItemId_;});if(it==items.end())return;
 if(!it->image.empty())image(it->image,66,78,150,115);text(it->title,238,76,WHITE,big_);text(it->category,238,111,GREEN,small_);text(it->status,238,134,MUTED,small_);text(it->description.substr(0,90),68,214,WHITE,small_);
 text("AÇÕES",68,274,GREEN,small_);text((selected_==0?"> ":"  ")+(std::find(favorites_.begin(),favorites_.end(),it->id)!=favorites_.end()?std::string("REMOVER FAVORITO"):std::string("ADICIONAR AOS FAVORITOS")),68,303,selected_==0?WHITE:MUTED);
 text((selected_==1?"> ":"  ")+(page_==Page::Roms?std::string("ESCOLHER DESTINO / BAIXAR ROM"):std::string("ADICIONAR À COLEÇÃO LOCAL")),68,336,selected_==1?WHITE:MUTED);
 text("A FECHA  ·  B SELECIONA",68,420,MUTED,small_);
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

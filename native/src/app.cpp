#include "darkz/app.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cctype>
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
}
bool App::loadJsonFile(const std::string& path,json::Value& out){std::ifstream f(path);if(!f)return false;std::stringstream ss;ss<<f.rdbuf();try{out=json::parse(ss.str());return true;}catch(...){return false;}}
bool App::initialize(){
 if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_EVENTS|SDL_INIT_GAMECONTROLLER|SDL_INIT_JOYSTICK)!=0)return false;
 if((IMG_Init(IMG_INIT_PNG|IMG_INIT_JPG)&(IMG_INIT_PNG|IMG_INIT_JPG))==0)return false;
 if(TTF_Init()!=0)return false;
 SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"1");SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
 Uint32 flags=SDL_WINDOW_SHOWN;if(envv("DARKZ_FULLSCREEN")=="1")flags|=SDL_WINDOW_FULLSCREEN_DESKTOP;
 window_=SDL_CreateWindow("DARKZ HRZ STORE",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,640,480,flags);if(!window_)return false;
 renderer_=SDL_CreateRenderer(window_,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);if(!renderer_)renderer_=SDL_CreateRenderer(window_,-1,SDL_RENDERER_SOFTWARE);if(!renderer_)return false;
 SDL_RenderSetLogicalSize(renderer_,640,480);input_.initialize();
 font_=TTF_OpenFont("assets/fonts/manrope-600.ttf",12);small_=TTF_OpenFont("assets/fonts/barlow-condensed-700.ttf",11);big_=TTF_OpenFont("assets/fonts/barlow-condensed-900.ttf",25);
 if(!font_)font_=TTF_OpenFont("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",12);if(!small_)small_=font_;if(!big_)big_=font_;
 appDir_=fs::current_path().string();configDir_=envv("HOME","/home/ark")+"/.config/darkz-hrz-store-cpp";fs::create_directories(configDir_);
 buildNav();loadCatalogues();loadLocal();loadSession();
 if(!token_.empty()){auto r=api_.get("/api/auth/me",token_);if(r.ok()){profile_=r.data["user"];displayName_=profile_["display_name"].asString(profile_["username"].asString());page_=Page::Home;offline_=false;}else{token_.clear();saveSession();page_=Page::Login;loginMessage_="Sessão expirada. Entre novamente.";}}
 else page_=Page::Login;
 refreshPage();return true;
}
void App::buildNav(){nav_={Page::Home,Page::Ports,Page::Roms,Page::Streaming,Page::Store,Page::Search,Page::Library,Page::Downloads,Page::Chat,Page::Friends,Page::Achievements,Page::Settings,Page::About,Page::Device,Page::Network,Page::Guide};}
void App::loadCatalogues(){
 json::Value root;if(loadJsonFile("data/store.json",root))for(const auto& v:root.items())store_.push_back({v["id"].asString(),v["title"].asString(),v["category"].asString(),v["description"].asString(),v["status"].asString(),v["image"].asString(),v["download_url"].asString(),{},0});
 root={};if(loadJsonFile("data/ports.json",root))for(const auto& v:root.items())ports_.push_back({v["id"].asString(),v["title"].asString(),v["category"].asString(),v["description"].asString(),v["status"].asString(),v["image"].asString(),v["download_url"].asString(),{},0});
}
void App::loadLocal(){json::Value v;if(loadJsonFile(configDir_+"/state.json",v)){for(const auto& x:v["favorites"].items())favorites_.push_back(x.asString());for(const auto& x:v["library"].items())library_.push_back(x.asString());for(const auto& x:v["downloads"].items())downloads_.push_back(x.asString());}}
void App::saveLocal(){std::ofstream f(configDir_+"/state.json");if(!f)return;auto arr=[](const std::vector<std::string>& v){std::string s="[";for(std::size_t i=0;i<v.size();++i){if(i)s+=",";s+=json::quote(v[i]);}return s+"]";};f<<"{\"favorites\":"<<arr(favorites_)<<",\"library\":"<<arr(library_)<<",\"downloads\":"<<arr(downloads_)<<"}\n";}
void App::loadSession(){json::Value v;if(loadJsonFile(configDir_+"/session.json",v))token_=v["token"].asString();}
void App::saveSession(){std::ofstream f(configDir_+"/session.json");if(f){f<<"{\"token\":"<<json::quote(token_)<<"}\n";f.close();chmod((configDir_+"/session.json").c_str(),0600);}}
void App::setPage(Page p){page_=p;modal_=false;selected_=0;scroll_=0;keyboard_.close();refreshPage();}
std::string App::pageTitle(Page p)const{switch(p){case Page::Home:return "INÍCIO";case Page::Ports:return "PORTS HRZ";case Page::Roms:return "ROMS";case Page::Streaming:return "STREAMING";case Page::Store:return "LOJA";case Page::Search:return "BUSCAR";case Page::Library:return "MEUS JOGOS";case Page::Downloads:return "DOWNLOADS";case Page::Chat:return "CHAT";case Page::Friends:return "AMIGOS";case Page::Achievements:return "CONQUISTAS";case Page::Settings:return "CONFIGURAÇÕES";case Page::About:return "SOBRE";case Page::Device:return "CARTÃO R36S";case Page::Network:return "REDE / USB WI-FI";case Page::Guide:return "ASSISTENTE";default:return "DARK LOGIN";}}
std::string App::pageHint(Page p)const{switch(p){case Page::Network:return "X STATUS  Y SCAN  /  CONFIRMAR CAMPOS E CONECTAR";case Page::Guide:return "GUIA DE PREPARAÇÃO · POWERSHELL + ARKOS";case Page::Friends:return "X ADICIONAR  Y ENVIAR/ACEITAR  B ABRIR CHAT";case Page::Chat:return "X ESCREVER  Y ENVIAR  L1/R1 TROCAR AMIGO";case Page::Roms:return "ABRIR ITEM E ESCOLHER BAIXAR ROM";default:return "D-PAD NAVEGAR  B CONFIRMAR  A VOLTAR  L1/R1 PÁGINAS";}}
std::vector<Item> App::pageItems()const{
 if(page_==Page::Home){std::vector<Item> v;for(const auto& i:store_)if(i.id=="stumble"||i.id=="minecraft"||i.id=="fortnite"||i.id=="farcry"||i.id=="gta")v.push_back(i);return v;}
 if(page_==Page::Store)return store_;if(page_==Page::Ports)return ports_;if(page_==Page::Roms)return roms_;
 if(page_==Page::Search){std::vector<Item> v;for(const auto& i:store_)if(search_.empty()||lower(i.title+" "+i.category).find(lower(search_))!=std::string::npos)v.push_back(i);return v;}
 if(page_==Page::Library){std::vector<Item> v;for(const auto& i:store_)if(std::find(library_.begin(),library_.end(),i.id)!=library_.end())v.push_back(i);return v;}
 if(page_==Page::Downloads){std::vector<Item> v;for(const auto& i:roms_)if(std::find(downloads_.begin(),downloads_.end(),i.id)!=downloads_.end())v.push_back(i);return v;}
 return {};
}
void App::refreshProfile(){if(token_.empty())return;auto r=api_.get("/api/profile",token_);if(r.ok())profile_=r.data["user"];else if(r.status==401){token_.clear();saveSession();offline_=true;status_="Sessão expirada; entre novamente para sincronizar.";} }
void App::refreshFriends(){friends_.clear();incoming_.clear();outgoing_.clear();if(token_.empty())return;auto r=api_.get("/api/friends",token_);if(!r.ok()){status_="Amigos: "+r.data["error"].asString(r.error);return;}for(const auto& x:r.data["friends"].items())friends_.push_back(x["username"].asString());for(const auto& x:r.data["incoming_requests"].items())incoming_.push_back(x["username"].asString());for(const auto& x:r.data["outgoing_requests"].items())outgoing_.push_back(x["username"].asString());}
void App::refreshChat(){messages_.clear();if(token_.empty()||selectedFriend_.empty())return;auto r=api_.get("/api/chat/messages?with="+selectedFriend_+"&after=0",token_);if(!r.ok()){status_="Chat: "+r.data["error"].asString(r.error);return;}for(const auto& m:r.data["messages"].items())messages_.push_back(m["sender"].asString()+": "+m["body"].asString());}
void App::refreshPage(){
 if(page_==Page::Roms){roms_.clear();auto r=api_.get("/api/roms/catalog");if(r.ok()){for(const auto& src:r.data["sources"].items())for(const auto& f:src["files"].items()){Item i;i.id=f["id"].asString();i.title=f["title"].asString(f["name"].asString());i.category=src["label"].asString();i.status=f["name"].asString();i.description=f["format"].asString()+" · "+std::to_string(static_cast<unsigned long long>(f["size"].asNumber()))+" bytes";i.downloadUrl=f["download_url"].asString();i.system=src["system"].asString();i.size=static_cast<std::uint64_t>(f["size"].asNumber());roms_.push_back(std::move(i));}if(roms_.size()>1000)roms_.resize(1000);}else status_="Catálogo ROM indisponível: "+r.error;}
 if(page_==Page::Friends||page_==Page::Chat)refreshFriends();
 if(page_==Page::Chat)refreshChat();
 if(page_==Page::Achievements)refreshProfile();
 if(page_==Page::Device){deviceInfo_.clear();deviceInfo_.push_back(std::string("ROM PATH: ")+(fs::exists("/roms")?"/roms detectado":"/roms não encontrado"));deviceInfo_.push_back("VIDEO: "+std::string(SDL_GetCurrentVideoDriver()?SDL_GetCurrentVideoDriver():"não inicializado"));deviceInfo_.push_back("APP: "+appDir_);deviceInfo_.push_back("ARQUITETURA: consulte uname -m no R36S.");}
 if(page_==Page::Network)runNetwork("status");
}
void App::submitLogin(){
 if(user_.size()<3||user_.size()>20||password_.size()<8||password_.size()>128){loginMessage_="Usuário 3–20 caracteres; senha mínimo 8.";return;}
 std::string body="{\"username\":"+json::quote(user_)+",\"password\":"+json::quote(password_)+"}";
 auto r=api_.postRaw(registerMode_?"/api/auth/register":"/api/auth/login",body);
 if(!r.ok()){loginMessage_=r.data["error"].asString(r.error.empty()?"Falha no DARK LOGIN":r.error);return;}
 token_=r.data["token"].asString();profile_=r.data["user"];displayName_=profile_["display_name"].asString(user_);offline_=false;saveSession();password_.clear();loginMessage_="DARK LOGIN conectado.";setPage(Page::Home);
}
void App::sendChat(){if(token_.empty()||selectedFriend_.empty()||chatText_.empty())return;std::string b="{\"with\":"+json::quote(selectedFriend_)+",\"message\":"+json::quote(chatText_)+",\"message_type\":\"text\"}";auto r=api_.postRaw("/api/chat/messages",b,token_);if(r.ok()){chatText_.clear();refreshChat();status_="Mensagem enviada.";}else status_=r.data["error"].asString("Falha ao enviar mensagem.");}
void App::downloadSelected(){
 auto items=pageItems();auto it=std::find_if(items.begin(),items.end(),[&](const Item& x){return x.id==selectedItemId_;});if(it==items.end()||it->downloadUrl.empty()){status_="Este item não tem pacote publicado.";return;}
 std::string root=envv("DARKZ_ROM_ROOT",fs::exists("/roms")?"/roms":configDir_+"/roms");std::string folder=root+(it->system=="PS1"?"/psx":"/gba");fs::create_directories(folder);
 std::string original=it->status;std::string filename=original.empty()?safeName(it->title)+".rom":safeName(original);std::string dest=folder+"/"+filename;std::string err;status_="Baixando "+it->title+"...";
 if(api_.download(it->downloadUrl,token_,dest,err)){status_="Download concluído: "+filename;downloads_.push_back(it->id);saveLocal();if(!token_.empty())api_.postRaw("/api/profile/event","{\"type\":\"rom_downloaded\",\"ref\":"+json::quote(it->id)+"}",token_);}else status_="Falha no download: "+err;
}
void App::activate(){
 if(page_==Page::Login){switch(selected_){case 0:keyboard_.open(&user_);break;case 1:keyboard_.open(&password_);break;case 2:showPassword_=!showPassword_;break;case 3:submitLogin();break;case 4:offline_=true;token_.clear();setPage(Page::Home);break;case 5:registerMode_=!registerMode_;break;default:break;}return;}
 if(modal_){auto items=pageItems();auto it=std::find_if(items.begin(),items.end(),[&](const Item& x){return x.id==selectedItemId_;});if(it==items.end()){modal_=false;return;}if(selected_==0){auto f=std::find(favorites_.begin(),favorites_.end(),selectedItemId_);if(f==favorites_.end()){favorites_.push_back(selectedItemId_);if(!token_.empty())api_.postRaw("/api/profile/event","{\"type\":\"favorite_added\",\"ref\":"+json::quote(selectedItemId_)+"}",token_);}else favorites_.erase(f);saveLocal();status_="Favoritos atualizados.";}else if(selected_==1){if(page_==Page::Roms)downloadSelected();else{if(std::find(library_.begin(),library_.end(),it->id)==library_.end()){library_.push_back(it->id);saveLocal();if(!token_.empty())api_.postRaw("/api/profile/event","{\"type\":\"game_added\",\"ref\":"+json::quote(it->id)+"}",token_);}status_="Adicionado à coleção local; nenhum pacote foi baixado.";}}modal_=false;selected_=0;return;}
 if(page_==Page::Network){if(selected_==0)runNetwork("status");else if(selected_==1)runNetwork("scan");else if(selected_==2)keyboard_.open(&wifiSsid_);else if(selected_==3)keyboard_.open(&wifiPass_);else if(selected_==4){runNetwork("connect",wifiSsid_,wifiPass_);wifiPass_.clear();}return;}
 if(page_==Page::Guide){status_="Veja native/powershell/Setup-DARKZ-HRZ-STORE.ps1 e docs/NATIVE-CPP-PORT.md.";return;}
 if(page_==Page::Chat){if(!selectedFriend_.empty())keyboard_.open(&chatText_);else if(!friends_.empty()){selectedFriend_=friends_[static_cast<std::size_t>(std::clamp(selected_,0,static_cast<int>(friends_.size()-1)))];refreshChat();}return;}
 if(page_==Page::Friends){if(!friends_.empty()&&selected_<static_cast<int>(friends_.size())){selectedFriend_=friends_[static_cast<std::size_t>(selected_)];setPage(Page::Chat);}return;}
 auto items=pageItems();if(!items.empty()&&selected_<static_cast<int>(items.size())){selectedItemId_=items[static_cast<std::size_t>(selected_)].id;modal_=true;selected_=0;}
}
void App::handle(const InputEvent& e){
 if(e.action==Action::Quit&&e.pressed){running_=false;return;}
 if(e.action==Action::Start)startDown_=e.pressed;if(e.action==Action::Select)selectDown_=e.pressed;if(startDown_&&selectDown_){running_=false;return;}if(!e.pressed)return;
 if(keyboard_.isOpen()){switch(e.action){case Action::Up:keyboard_.move(0,-1);break;case Action::Down:keyboard_.move(0,1);break;case Action::Left:keyboard_.move(-1,0);break;case Action::Right:keyboard_.move(1,0);break;case Action::Confirm:keyboard_.activate();break;case Action::Back:keyboard_.close();break;case Action::L1:keyboard_.setLayer(VirtualKeyboard::Layer::Upper);break;case Action::R1:keyboard_.setLayer(VirtualKeyboard::Layer::Symbols);break;case Action::L2:keyboard_.cursorMove(-1);break;case Action::R2:keyboard_.cursorMove(1);break;default:break;}return;}
 if(modal_){if(e.action==Action::Up||e.action==Action::Down)selected_=selected_==0?1:0;else if(e.action==Action::Confirm)activate();else if(e.action==Action::Back)back();return;}
 if(page_==Page::Login){if(e.action==Action::Up)selected_=std::max(0,selected_-1);else if(e.action==Action::Down)selected_=std::min(5,selected_+1);else if(e.action==Action::Confirm)activate();else if(e.action==Action::X)showPassword_=!showPassword_;else if(e.action==Action::Y)registerMode_=!registerMode_;else if(e.action==Action::Back)selected_=4;return;}
 if(e.action==Action::L1||e.action==Action::R1){int ix=static_cast<int>(std::find(nav_.begin(),nav_.end(),page_)-nav_.begin());int step=e.action==Action::L1?-1:1;ix=(ix+step+static_cast<int>(nav_.size()))%static_cast<int>(nav_.size());setPage(nav_[static_cast<std::size_t>(ix)]);return;}
 if(e.action==Action::Back){back();return;}
 int max=static_cast<int>(pageItems().size());if(page_==Page::Network)max=5;if(page_==Page::Friends)max=static_cast<int>(friends_.size());if(page_==Page::Chat)max=static_cast<int>(friends_.size());
 if(e.action==Action::Up){selected_=std::max(0,selected_-1);if(selected_<scroll_)scroll_=selected_;}
 else if(e.action==Action::Down){selected_=std::min(std::max(0,max-1),selected_+1);if(selected_>=scroll_+7)scroll_=selected_-6;}
 else if(e.action==Action::X){if(page_==Page::Search)keyboard_.open(&search_);else if(page_==Page::Friends)keyboard_.open(&friendName_);else if(page_==Page::Chat)keyboard_.open(&chatText_);else if(page_==Page::Network){if(selected_==2)keyboard_.open(&wifiSsid_);else if(selected_==3)keyboard_.open(&wifiPass_);else runNetwork("status");}}
 else if(e.action==Action::Y){if(page_==Page::Chat)sendChat();else if(page_==Page::Friends){if(!friendName_.empty()){auto r=api_.postRaw("/api/friends/request","{\"username\":"+json::quote(friendName_)+"}",token_);status_=r.data["message"].asString(r.data["error"].asString("Solicitação enviada."));friendName_.clear();refreshFriends();}else if(!incoming_.empty()){auto r=api_.postRaw("/api/friends/respond","{\"username\":"+json::quote(incoming_[0])+",\"action\":\"accept\"}",token_);status_=r.ok()?"Pedido aceito.":r.data["error"].asString("Falha");refreshFriends();}}else if(page_==Page::Network){if(selected_==1)runNetwork("scan");else if(selected_==4){runNetwork("connect",wifiSsid_,wifiPass_);wifiPass_.clear();}}}
 else if(e.action==Action::Confirm)activate();
 if(page_==Page::Search)visible_=pageItems();
}
void App::back(){if(keyboard_.isOpen()){keyboard_.close();return;}if(modal_){modal_=false;selected_=0;return;}if(page_==Page::Chat){selectedFriend_.clear();setPage(Page::Friends);return;}if(page_!=Page::Home){setPage(Page::Home);return;}running_=false;}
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
void App::text(const std::string& s,int x,int y,SDL_Color c,TTF_Font* f){if(!f)f=font_;if(!f||s.empty())return;SDL_Surface* surf=TTF_RenderUTF8_Blended(f,s.c_str(),c);if(!surf)return;SDL_Texture* t=SDL_CreateTextureFromSurface(renderer_,surf);SDL_Rect d{x,y,surf->w,surf->h};SDL_RenderCopy(renderer_,t,nullptr,&d);SDL_DestroyTexture(t);SDL_FreeSurface(surf);}
void App::fill(int x,int y,int w,int h,SDL_Color c){SDL_SetRenderDrawColor(renderer_,c.r,c.g,c.b,c.a);SDL_Rect r{x,y,w,h};SDL_RenderFillRect(renderer_,&r);}
void App::outline(int x,int y,int w,int h,SDL_Color c){SDL_SetRenderDrawColor(renderer_,c.r,c.g,c.b,c.a);SDL_Rect r{x,y,w,h};SDL_RenderDrawRect(renderer_,&r);}
void App::image(const std::string& p,int x,int y,int w,int h){auto it=textures_.find(p);if(it==textures_.end()){SDL_Surface* s=IMG_Load(p.c_str());if(!s)return;SDL_Texture* t=SDL_CreateTextureFromSurface(renderer_,s);SDL_FreeSurface(s);if(!t)return;textures_[p]=t;it=textures_.find(p);}SDL_Rect d{x,y,w,h};SDL_RenderCopy(renderer_,it->second,nullptr,&d);}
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
 fill(0,0,640,480,BG);fill(0,0,640,54,{9,13,18,255});text("DARKZ",17,9,GREEN,big_);text("HRZ STORE",100,16,WHITE,small_);text(displayName_.empty()?(offline_?"OFFLINE":"VISITANTE"):displayName_,425,18,WHITE,small_);fill(0,54,146,400,{10,14,19,255});fill(145,54,1,400,LINE);
 for(std::size_t i=0;i<nav_.size();i++){int y=61+static_cast<int>(i)*24;if(nav_[i]==page_)fill(6,y-2,134,22,{34,55,31,255});text(pageTitle(nav_[i]),14,y,nav_[i]==page_?GREEN:MUTED,small_);}
 text(pageTitle(page_),162,65,WHITE,big_);text(pageHint(page_),162,94,MUTED,small_);fill(158,119,470,325,PANEL);
 if(page_==Page::Network){const std::vector<std::string> labels={"VER STATUS","PROCURAR REDES","SSID","SENHA WI-FI","CONECTAR"};for(std::size_t i=0;i<labels.size();i++){if(static_cast<int>(i)==selected_)fill(170,134+static_cast<int>(i)*33,430,28,{35,57,31,255});text(labels[i],182,142+static_cast<int>(i)*33,static_cast<int>(i)==selected_?WHITE:MUTED,small_);}text("SSID: "+wifiSsid_,330,175,MUTED,small_);text("SENHA: "+std::string(wifiPass_.size(),'*'),330,208,MUTED,small_);for(std::size_t i=0;i<wifiOutput_.size()&&i<5;i++)text(wifiOutput_[i],174,320+static_cast<int>(i)*20,MUTED,small_);}
 else if(page_==Page::Guide){const std::vector<std::string> v={"1 [PENDENTE] Ferramentas: CMake, compilador C++17 e bibliotecas SDL2.","2 [PENDENTE] Baixar fontes; preservar a Build 008 e não formatar SD.","3 [PENDENTE] Compilar: cmake -S native -B native/build; cmake --build.","4 [PENDENTE] Testar: ctest --test-dir native/build --output-on-failure.","5 [PENDENTE] Empacotar: native/scripts/package.sh.","6 [PENDENTE] Extrair ZIP em /roms/ports, manter launcher e pasta app.","7 [PENDENTE] Configurar USB Wi-Fi e conferir driver do chipset.","8 [PENDENTE] Testar LCD, controles, login, downloads e saída no R36S."};for(std::size_t i=0;i<v.size();i++)text(v[i],174,136+static_cast<int>(i)*32,i==0?GREEN:MUTED,small_);}
 else if(page_==Page::Device){for(std::size_t i=0;i<deviceInfo_.size();i++)text(deviceInfo_[i],174,143+static_cast<int>(i)*27,MUTED,small_);text("Leitura local somente; nada foi apagado ou movido.",174,355,GREEN,small_);}
 else if(page_==Page::Friends){text("AMIGOS ACEITOS",174,133,GREEN,small_);int y=157;for(std::size_t i=0;i<friends_.size()&&y<306;i++,y+=22)text((static_cast<int>(i)==selected_?"> ":"  ")+friends_[i],174,y,static_cast<int>(i)==selected_?WHITE:MUTED);text("PEDIDOS RECEBIDOS",174,320,GREEN,small_);for(std::size_t i=0;i<incoming_.size()&&i<3;i++)text(incoming_[i]+"  (Y aceita)",174,343+static_cast<int>(i)*20,MUTED,small_);text("X: digitar usuário  ·  Y: enviar pedido ou aceitar",174,420,MUTED,small_);}
 else if(page_==Page::Chat){text(selectedFriend_.empty()?"Escolha um amigo para iniciar o chat.":"CONVERSA PRIVADA / @"+selectedFriend_,174,134,GREEN,small_);int y=160;for(std::size_t i=0;i<messages_.size()&&i<10;i++,y+=21)text(messages_[i],174,y,WHITE,small_);fill(174,396,430,30,{8,12,17,255});text(chatText_.empty()?"X para digitar mensagem":chatText_,184,405,MUTED,small_);text("Mensagens de texto; limites e filtros são aplicados pelo Worker.",174,433,MUTED,small_);}
 else if(page_==Page::Achievements){text("DARK POINTS",174,140,GREEN,small_);text(std::to_string(static_cast<int>(profile_["dark_points"].asNumber()))+" DP",174,164,WHITE,big_);text("NÍVEL "+std::to_string(static_cast<int>(profile_["level"].asNumber(1)))+"  ·  "+std::to_string(static_cast<int>(profile_["xp"].asNumber()))+" XP",174,205,WHITE);text("Dados carregados do seu perfil DARK LOGIN.",174,246,MUTED,small_);}
 else if(page_==Page::Settings){const std::vector<std::string> v={"IDIOMA DA CONTA: use preferências do DARK LOGIN no portal.","CONTROLES: B confirma · A volta · L1/R1 muda de página.","REDE: abra REDE / USB WI-FI no menu lateral.","ROMs: salvas em /roms/gba e /roms/psx (ou DARKZ_ROM_ROOT).","SESSÃO: token protegido com permissão 0600; senha não persiste."};for(std::size_t i=0;i<v.size();i++)text((static_cast<int>(i)==selected_?"> ":"  ")+v[i],174,145+static_cast<int>(i)*43,static_cast<int>(i)==selected_?GREEN:MUTED,small_);}
 else if(page_==Page::Streaming){text("STREAMING / SERVIÇOS",174,140,GREEN,small_);text("Moonlight / Sunshine: configure seu host local e cliente no ArkOS.",174,178,WHITE);text("xCloud: exige navegador/serviço externo compatível; não é emulado aqui.",174,211,MUTED);text("Esta tela não finge iniciar uma sessão de streaming.",174,260,RED,small_);}
 else if(page_==Page::About){text("DARKZ × HRZ — TWO TEAMS. ONE VISION.",174,148,GREEN,small_);text("Port nativo C++17 / SDL2 para R36S RK3326 ARM64.",174,180,WHITE);text("Portal e Worker Cloudflare continuam sendo a fonte de dados.",174,215,MUTED);text("BUILD 001 / trilha C++ independente; Build 008 preservada.",174,250,RED,small_);}
 else{
  auto items=pageItems();visible_=items;if(page_==Page::Search)text("X para abrir pesquisa: "+(search_.empty()?std::string("vazia"):search_),174,130,GREEN,small_);
  int y=page_==Page::Search?164:134;for(std::size_t i=static_cast<std::size_t>(scroll_);i<items.size()&&i<static_cast<std::size_t>(scroll_+6);i++,y+=45){bool active=static_cast<int>(i)==selected_;if(active)fill(168,y-4,430,39,{35,57,31,255});if(!items[i].image.empty())image(items[i].image,174,y,44,33);text(items[i].title,226,y,active?WHITE:MUTED,small_);text(items[i].status,226,y+17,active?GREEN:MUTED,small_);}text(std::to_string(items.empty()?0:std::min(items.size(),static_cast<std::size_t>(selected_+1)))+" / "+std::to_string(items.size()),570,420,GREEN,small_);
 }
 fill(0,454,640,26,{7,10,14,255});text("B CONFIRMAR   A VOLTAR   L1/R1 PÁGINAS   START+SELECT SAIR",10,461,MUTED,small_);text(status_.substr(0,32),421,461,GREEN,small_);if(keyboard_.isOpen())keyboard_.render(renderer_,small_);
}
void App::drawModal(){if(!modal_)return;fill(0,0,640,480,{0,0,0,210});fill(55,48,530,390,PANEL2);outline(55,48,530,390,LINE);auto items=pageItems();auto it=std::find_if(items.begin(),items.end(),[&](const Item& x){return x.id==selectedItemId_;});if(it==items.end())return;if(!it->image.empty())image(it->image,78,72,150,115);text(it->title,245,74,WHITE,big_);text(it->category,245,109,GREEN,small_);text(it->status,245,132,MUTED,small_);text(it->description,78,207,WHITE,small_);text("AÇÕES",78,274,GREEN,small_);text((selected_==0?"> ":"  ")+(std::find(favorites_.begin(),favorites_.end(),it->id)!=favorites_.end()?std::string("REMOVER FAVORITO"):std::string("ADICIONAR AOS FAVORITOS")),78,303,selected_==0?WHITE:MUTED);text((selected_==1?"> ":"  ")+(page_==Page::Roms?std::string("BAIXAR ROM"):std::string("ADICIONAR À COLEÇÃO LOCAL")),78,333,selected_==1?WHITE:MUTED);text("A fecha · B seleciona",78,405,MUTED,small_);}
void App::draw(){SDL_SetRenderDrawColor(renderer_,BG.r,BG.g,BG.b,255);SDL_RenderClear(renderer_);if(page_==Page::Login)drawLogin();else drawMain();drawModal();SDL_RenderPresent(renderer_);}
void App::run(){while(running_){SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_TEXTINPUT&&keyboard_.isOpen())keyboard_.insertText(e.text.text);if(e.type==SDL_KEYDOWN&&keyboard_.isOpen()&&e.key.keysym.sym==SDLK_BACKSPACE)keyboard_.backspace();if(e.type==SDL_KEYDOWN&&keyboard_.isOpen()&&(SDL_GetModState()&KMOD_CTRL)&&e.key.keysym.sym==SDLK_v){char* c=SDL_GetClipboardText();if(c){keyboard_.insertText(c);SDL_free(c);}}input_.process(e);}for(const auto& a:input_.takeEvents(SDL_GetTicks()))handle(a);draw();SDL_Delay(2);}}
void App::shutdown(){input_.shutdown();keyboard_.close();for(auto& kv:textures_)if(kv.second)SDL_DestroyTexture(kv.second);if(font_)TTF_CloseFont(font_);if(small_&&small_!=font_)TTF_CloseFont(small_);if(big_&&big_!=font_&&big_!=small_)TTF_CloseFont(big_);if(renderer_)SDL_DestroyRenderer(renderer_);if(window_)SDL_DestroyWindow(window_);TTF_Quit();IMG_Quit();SDL_Quit();}
}

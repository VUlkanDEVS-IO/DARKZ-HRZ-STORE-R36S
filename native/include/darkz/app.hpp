#pragma once
#include "darkz/api.hpp"
#include "darkz/input.hpp"
#include "darkz/keyboard.hpp"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <map>
#include <string>
#include <vector>
namespace darkz {
struct Item{std::string id,title,category,description,status,image,downloadUrl,system;std::uint64_t size=0;};\nstruct CachedText{SDL_Texture* texture=nullptr;int width=0;int height=0;};
class App{
public:bool initialize();void run();void shutdown();
private:
 enum class Page{Login,Home,Ports,Roms,Streaming,Store,Search,Library,Downloads,Chat,Friends,Achievements,Account,Settings,About,Device,Network,Guide};
 SDL_Window* window_=nullptr;SDL_Renderer* renderer_=nullptr;TTF_Font* font_=nullptr;TTF_Font* small_=nullptr;TTF_Font* big_=nullptr;Uint32 nextChatPoll_=0;InputManager input_;VirtualKeyboard keyboard_;ApiClient api_{"https://darkz-hrz-store-auth.enzolas140.workers.dev"};
 Page page_=Page::Login;std::vector<Page> nav_;int selected_=0,scroll_=0;bool running_=true,modal_=false,showPassword_=false,registerMode_=true,offline_=false,startDown_=false,selectDown_=false;
 std::string user_,password_,search_,friendName_,chatText_,wifiSsid_,wifiPass_,token_,displayName_,loginMessage_,status_,selectedFriend_,selectedItemId_,configDir_,appDir_;
 std::string displayNameEdit_,bioEdit_,profileNoteEdit_,accountMessage_,accountLanguage_="pt-BR";
 std::vector<Item> store_,ports_,roms_,visible_;std::vector<std::string> friends_,incoming_,outgoing_,messages_,downloads_,library_,favorites_,wifiOutput_,deviceInfo_,groupNames_;std::vector<int> groupIds_;json::Value profile_;std::map<std::string,CachedText> textCache_;\n int selectedGroupId_=-1;bool createGroupMode_=false;std::string groupNameDraft_,groupMembersDraft_;std::map<std::string,SDL_Texture*> textures_;
 bool loadJsonFile(const std::string&,json::Value&);void loadLocal();void saveLocal();void loadCatalogues();void loadSession();void saveSession();void buildNav();void refreshPage();void refreshProfile();void refreshFriends();void refreshGroups();void saveAccount();void logout();void refreshChat();void sendChat();void createGroup();void submitLogin();void downloadSelected();
 void handle(const InputEvent&);void activate();void back();void setPage(Page);std::string pageTitle(Page)const;std::string pageHint(Page)const;std::vector<Item> pageItems()const;
 void runNetwork(const std::string&,const std::string& ssid={},const std::string& pass={});std::string runScript(const std::string&,const std::vector<std::string>&,const std::string&);
 void draw();void drawLogin();void drawMain();void drawModal();void text(const std::string&,int,int,SDL_Color,TTF_Font* f=nullptr);void fill(int,int,int,int,SDL_Color);void outline(int,int,int,int,SDL_Color);void image(const std::string&,int,int,int,int);
};
}

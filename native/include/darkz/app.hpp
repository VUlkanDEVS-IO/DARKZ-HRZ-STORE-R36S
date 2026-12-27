#pragma once
#include "darkz/api.hpp"
#include "darkz/input.hpp"
#include "darkz/keyboard.hpp"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <map>
#include <mutex>
#include <thread>
#include <string>
#include <vector>
namespace darkz {
struct Item{std::string id,title,category,description,status,image,downloadUrl,system;std::uint64_t size=0;std::string fileName,sha1,md5,format;};
struct CachedText{SDL_Texture* texture=nullptr;int width=0;int height=0;};
class App{
public:bool initialize();void run();void shutdown();
private:
 enum class Page{Login,Home,Ports,Roms,Streaming,Store,Search,Library,Downloads,Chat,Friends,Achievements,Account,Settings,About,Device,Network,Guide};
 enum class ModalKind{ItemDetails,RomDestination,ExistingFolders,NewFolder,Overwrite,Downloading,SocialConfirm};
 SDL_Window* window_=nullptr;SDL_Renderer* renderer_=nullptr;TTF_Font* font_=nullptr;TTF_Font* small_=nullptr;TTF_Font* big_=nullptr;Uint32 nextChatPoll_=0;InputManager input_;VirtualKeyboard keyboard_;ApiClient api_{"https://darkz-hrz-store-auth.enzolas140.workers.dev"};
 Page page_=Page::Login;std::vector<Page> nav_;int selected_=0,scroll_=0,backgroundScroll_=0;ModalKind modalKind_=ModalKind::ItemDetails;bool running_=true,modal_=false,showPassword_=false,registerMode_=true,offline_=false,startDown_=false,selectDown_=false;
 std::string user_,password_,search_,friendName_,chatText_,wifiSsid_,wifiPass_,token_,displayName_,loginMessage_,status_,selectedFriend_,selectedItemId_,configDir_,appDir_;
 std::string displayNameEdit_,bioEdit_,profileNoteEdit_,accountMessage_,accountLanguage_="pt-BR";\n std::string socialAction_,socialTarget_;
 bool romRootAvailable_=false;std::string romRoot_,destinationPath_,downloadTarget_,downloadFilename_,downloadTitle_,downloadItemId_,newFolderDraft_,destinationNotice_,downloadError_;
 std::vector<std::string> destinationFolders_;std::atomic<bool> downloadRunning_{false},downloadDone_{false},downloadCancel_{false};std::atomic<std::uint64_t> downloadBytes_{0},downloadTotal_{0};std::thread downloadThread_;std::mutex downloadMutex_;
 std::vector<Item> store_,ports_,roms_,visible_;json::Value manifest_;std::vector<std::string> friends_,incoming_,outgoing_,messages_,messageSenders_,groupMemberNames_,downloads_,library_,favorites_,wifiOutput_,deviceInfo_,groupNames_;std::vector<int> groupIds_,messageIds_;json::Value profile_;std::map<std::string,CachedText> textCache_;
 int selectedGroupId_=-1;bool createGroupMode_=false,showGroupMembers_=false;std::string groupNameDraft_,groupMembersDraft_;std::map<std::string,SDL_Texture*> textures_;
 bool loadJsonFile(const std::string&,json::Value&);void loadLocal();void saveLocal();void loadCatalogues();void loadSession();void saveSession();void buildNav();void refreshPage();void refreshProfile();void refreshFriends();void refreshGroups();void refreshGroupMembers();void declineOrCancelFriend();void blockSelectedFriend();void removeSelectedFriend();void reportLastMessage();void leaveSelectedGroup();void queueSocialConfirmation(const std::string& action,const std::string& target);void confirmSocialAction();void saveAccount();void logout();void refreshChat();void sendChat();void createGroup();void submitLogin();void downloadSelected();
 void openDestinationChooser();void chooseDestination();void prepareRomDownload();void startRomDownload();void finishRomDownload();void updateGamelist(const std::string& folder,const std::string& filename,const std::string& title);bool isInsideRomRoot(const std::string& path)const;
 void handle(const InputEvent&);void activate();void back();void setPage(Page);std::string pageTitle(Page)const;std::string pageHint(Page)const;std::vector<Item> pageItems()const;
 void runNetwork(const std::string&,const std::string& ssid={},const std::string& pass={});std::string runScript(const std::string&,const std::vector<std::string>&,const std::string&);
 void draw();void drawLogin();void drawMain();void drawModal();void drawCapturedPage(const std::string& key);void drawCapturedNavigation();
 std::array<double,4> capturedRect(const std::string& key,int index)const;void keepCapturedVisible();void moveCaptured(Action action);SDL_Texture* texture(const std::string& path);void imageRegion(const std::string& path,const SDL_Rect& source,const SDL_Rect& destination);void text(const std::string&,int,int,SDL_Color,TTF_Font* f=nullptr);void fill(int,int,int,int,SDL_Color);void outline(int,int,int,int,SDL_Color);void image(const std::string&,int,int,int,int);
};
}

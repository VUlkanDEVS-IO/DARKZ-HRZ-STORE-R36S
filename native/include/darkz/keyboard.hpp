#pragma once
#include <SDL.h>
#include <SDL_ttf.h>
#include <string>
#include <vector>
namespace darkz {
class VirtualKeyboard{
public:enum class Layer{Lower,Upper,Symbols,Accents};void open(std::string*);void close();bool isOpen()const{return open_;}void move(int,int);void cursorMove(int);void activate();void insertText(const std::string&);void backspace();void clear();void setLayer(Layer);void render(SDL_Renderer*,TTF_Font*,int x=8,int y=244,int w=624,int h=228,bool mask=false);
private:bool open_=false;std::string* target_=nullptr;std::size_t cursor_=0;int row_=0,col_=0;Layer layer_=Layer::Lower;std::vector<std::vector<std::string>> keys_;void rebuild();void insert(const std::string&);void normalize();
};
}

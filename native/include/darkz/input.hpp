#pragma once
#include <SDL.h>
#include <cstdint>
#include <vector>
namespace darkz {
enum class Action{Up,Down,Left,Right,Confirm,Back,X,Y,L1,R1,L2,R2,Start,Select,Quit};
struct InputEvent{Action action;bool pressed;bool repeat=false;std::uint32_t timestamp=0;};
class InputManager{
public:bool initialize();void shutdown();void process(const SDL_Event&);std::vector<InputEvent> takeEvents(std::uint32_t now);
private:SDL_GameController* controller_=nullptr;SDL_Joystick* joystick_=nullptr;bool held_[15]{};bool axisHeld_[4]{};std::uint32_t nextRepeat_[15]{};std::vector<InputEvent> pending_;void set(Action,bool,std::uint32_t);
};
}

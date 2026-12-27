#include "darkz/app.hpp"
#include <exception>
#include <iostream>
int main(){try{darkz::App app;if(!app.initialize())return 1;app.run();app.shutdown();return 0;}catch(const std::exception& e){std::cerr<<"DARKZ HRZ STORE: "<<e.what()<<"\n";return 2;}}

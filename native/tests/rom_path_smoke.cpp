#include "darkz/rom_paths.hpp"
#include <cassert>
#include <filesystem>
int main(){
 namespace fs=std::filesystem;
 const fs::path root=fs::temp_directory_path()/"darkz-rom-root-smoke";
 std::error_code ec;fs::remove_all(root,ec);fs::create_directories(root/"gba");fs::create_directories(root/"psx");
 assert(darkz::rompaths::automaticDestination(root,"GBA")==root/"gba");
 assert(darkz::rompaths::automaticDestination(root,"PS1")==root/"psx");
 assert(darkz::rompaths::isInside(root,root/"gba"));
 assert(!darkz::rompaths::isInside(root,root.parent_path()/"outside"));
 assert(darkz::rompaths::safeFolderName("meus jogos"));
 assert(!darkz::rompaths::safeFolderName("../roms"));
 assert(darkz::rompaths::safeFilename("game.gba")=="game.gba");
 bool rejected=false;try{(void)darkz::rompaths::safeFilename("../game.gba");}catch(...){rejected=true;}assert(rejected);
 fs::remove_all(root,ec);return 0;
}

#pragma once
#include <filesystem>
#include <stdexcept>
#include <string>
namespace darkz::rompaths {
namespace fs=std::filesystem;
inline std::string safeFilename(const std::string& value){
 if(value.empty()||value=="."||value==".."||value.size()>220)throw std::runtime_error("Nome de ROM inválido.");
 for(unsigned char c:value)if(c<32||c==127||c=='/'||c=='\\')throw std::runtime_error("Nome de ROM contém caminho ou caractere de controle.");
 return value;
}
inline bool safeFolderName(const std::string& value){
 if(value.empty()||value=="."||value==".."||value.front()=='.'||value.size()>64)return false;
 for(unsigned char c:value)if(c<32||c==127||c=='/'||c=='\\'||c==':')return false;
 return true;
}
inline bool isInside(const fs::path& rootPath,const fs::path& candidatePath){
 std::error_code ec;const fs::path root=fs::weakly_canonical(rootPath,ec);if(ec)return false;
 const fs::path candidate=fs::weakly_canonical(candidatePath,ec);if(ec)return false;
 const fs::path relative=fs::relative(candidate,root,ec);if(ec)return false;
 for(const auto& part:relative)if(part=="..")return false;
 return true;
}
inline fs::path automaticDestination(const fs::path& root,const std::string& system){
 if(system=="GBA")return root/"gba";
 if(system=="PS1")return root/"psx";
 throw std::invalid_argument("Sistema ROM não suportado.");
}
}

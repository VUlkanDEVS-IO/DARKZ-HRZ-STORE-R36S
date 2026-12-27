#pragma once
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>
namespace darkz::portpolicy {
inline std::string normalize(const std::string& value){
 std::string out;out.reserve(value.size());
 for(unsigned char c:value)if(std::isalnum(c))out.push_back(static_cast<char>(std::tolower(c)));
 return out;
}
inline bool hidden(const std::string& title){
 const std::string value=normalize(title);
 static const std::vector<std::string> prefixes={
  "cuphead","godofwarcollection","granny","nfau2","nfsu2","needforspeedunderground2","quake"
 };
 return std::any_of(prefixes.begin(),prefixes.end(),[&](const std::string& prefix){
  return !prefix.empty()&&value.rfind(prefix,0)==0;
 });
}
}

#pragma once
#include "darkz/json.hpp"
#include <cstdint>
#include <functional>
#include <string>
namespace darkz{
struct ApiResponse{long status=0;std::string body,error;json::Value data;bool ok()const{return error.empty()&&status>=200&&status<300;}};
class ApiClient{
public:
 using DownloadProgress=std::function<bool(std::uint64_t,std::uint64_t)>;
 explicit ApiClient(std::string baseUrl);
 ApiResponse get(const std::string& path,const std::string& bearer={})const;
 ApiResponse postRaw(const std::string& path,const std::string& body,const std::string& bearer={})const;
 bool download(const std::string& path,const std::string& bearer,const std::string& destination,
               std::uint64_t expectedSize,const std::string& sha1,const std::string& md5,
               const DownloadProgress& progress,std::string& error)const;
private:
 std::string baseUrl_;
 ApiResponse request(const std::string& method,const std::string& path,const std::string& body,const std::string& bearer,bool follow=false)const;
};
}

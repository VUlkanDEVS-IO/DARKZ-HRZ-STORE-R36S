#include "darkz/api.hpp"
#include <curl/curl.h>
#include <cstdio>
#include <mutex>
namespace darkz{
namespace{std::once_flag once;size_t writeBody(char* p,size_t s,size_t n,void* u){static_cast<std::string*>(u)->append(p,s*n);return s*n;}}
ApiClient::ApiClient(std::string b):baseUrl_(std::move(b)){std::call_once(once,[]{curl_global_init(CURL_GLOBAL_DEFAULT);});}
ApiResponse ApiClient::get(const std::string& p,const std::string& t)const{return request("GET",p,"",t);}
ApiResponse ApiClient::postRaw(const std::string& p,const std::string& b,const std::string& t)const{return request("POST",p,b,t);}
ApiResponse ApiClient::request(const std::string& method,const std::string& path,const std::string& body,const std::string& bearer,bool follow)const{
 ApiResponse o;CURL* c=curl_easy_init();if(!c){o.error="libcurl initialization failed";return o;}std::string url=path.rfind("http",0)==0?path:baseUrl_+path;struct curl_slist* h=nullptr;h=curl_slist_append(h,"Accept: application/json");if(method=="POST")h=curl_slist_append(h,"Content-Type: application/json");std::string auth;if(!bearer.empty()){auth="Authorization: Bearer "+bearer;h=curl_slist_append(h,auth.c_str());}
 curl_easy_setopt(c,CURLOPT_URL,url.c_str());curl_easy_setopt(c,CURLOPT_HTTPHEADER,h);curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,writeBody);curl_easy_setopt(c,CURLOPT_WRITEDATA,&o.body);curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,8L);curl_easy_setopt(c,CURLOPT_TIMEOUT,25L);curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,follow?1L:0L);curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L);curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L);curl_easy_setopt(c,CURLOPT_USERAGENT,"DARKZ-HRZ-STORE/Native-CPP");
 if(method=="POST"){curl_easy_setopt(c,CURLOPT_POST,1L);curl_easy_setopt(c,CURLOPT_POSTFIELDS,body.c_str());curl_easy_setopt(c,CURLOPT_POSTFIELDSIZE,static_cast<long>(body.size()));}
 CURLcode rc=curl_easy_perform(c);if(rc==CURLE_OK)curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&o.status);else o.error=curl_easy_strerror(rc);curl_slist_free_all(h);curl_easy_cleanup(c);
 try{o.data=json::parse(o.body);}catch(...){if(o.error.empty()&&o.status>=200&&o.status<300)o.error="Resposta JSON inválida";}return o;
}
bool ApiClient::download(const std::string& p,const std::string& bearer,const std::string& dest,std::string& error)const{
 std::string url=p.rfind("http",0)==0?p:baseUrl_+p;std::string tmp=dest+".part";FILE* f=std::fopen(tmp.c_str(),"wb");if(!f){error="Não foi possível criar o destino";return false;}CURL* c=curl_easy_init();if(!c){std::fclose(f);std::remove(tmp.c_str());error="libcurl indisponível";return false;}
 struct curl_slist* h=nullptr;std::string auth;if(!bearer.empty()){auth="Authorization: Bearer "+bearer;h=curl_slist_append(h,auth.c_str());}
 curl_easy_setopt(c,CURLOPT_URL,url.c_str());curl_easy_setopt(c,CURLOPT_HTTPHEADER,h);curl_easy_setopt(c,CURLOPT_WRITEDATA,f);curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,+[](char* p,size_t s,size_t n,void* u)->size_t{return std::fwrite(p,s,n,static_cast<FILE*>(u));});curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,1L);curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,10L);curl_easy_setopt(c,CURLOPT_TIMEOUT,300L);curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L);curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L);
 CURLcode rc=curl_easy_perform(c);long code=0;curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code);curl_slist_free_all(h);curl_easy_cleanup(c);std::fclose(f);if(rc!=CURLE_OK||code<200||code>=300){std::remove(tmp.c_str());error=rc==CURLE_OK?"Download HTTP "+std::to_string(code):curl_easy_strerror(rc);return false;}if(std::rename(tmp.c_str(),dest.c_str())!=0){std::remove(tmp.c_str());error="Falha ao finalizar arquivo";return false;}return true;
}}

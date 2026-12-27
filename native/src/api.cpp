#include "darkz/api.hpp"
#include <curl/curl.h>
#include <openssl/evp.h>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iomanip>
#include <mutex>
#include <sstream>
#include <unistd.h>
namespace darkz{
namespace{
std::once_flag once;
size_t writeBody(char* p,size_t s,size_t n,void* u){static_cast<std::string*>(u)->append(p,s*n);return s*n;}
struct DownloadSink{FILE* file=nullptr;EVP_MD_CTX* digest=nullptr;std::uint64_t written=0;};
size_t writeDownload(char* data,size_t size,size_t count,void* user){
 auto* sink=static_cast<DownloadSink*>(user);const size_t bytes=size*count;
 const size_t written=std::fwrite(data,1,bytes,sink->file);sink->written+=written;
 if(sink->digest&&written>0)EVP_DigestUpdate(sink->digest,data,written);
 return written;
}
struct ProgressContext{const ApiClient::DownloadProgress* callback=nullptr;std::uint64_t expected=0;};
int downloadProgress(void* user,curl_off_t total,curl_off_t now,curl_off_t,curl_off_t){
 auto* ctx=static_cast<ProgressContext*>(user);if(!ctx||!ctx->callback||!*ctx->callback)return 0;
 const auto t=total>0?static_cast<std::uint64_t>(total):ctx->expected;
 const auto n=now>0?static_cast<std::uint64_t>(now):0;
 return (*ctx->callback)(n,t)?0:1;
}
std::string lowerHex(const unsigned char* data,unsigned int size){std::ostringstream out;out<<std::hex<<std::setfill('0');for(unsigned int i=0;i<size;++i)out<<std::setw(2)<<static_cast<unsigned int>(data[i]);return out.str();}
}
ApiClient::ApiClient(std::string b):baseUrl_(std::move(b)){std::call_once(once,[]{curl_global_init(CURL_GLOBAL_DEFAULT);});}
ApiResponse ApiClient::get(const std::string& p,const std::string& t)const{return request("GET",p,"",t);}
ApiResponse ApiClient::postRaw(const std::string& p,const std::string& b,const std::string& t)const{return request("POST",p,b,t);}
ApiResponse ApiClient::request(const std::string& method,const std::string& path,const std::string& body,const std::string& bearer,bool follow)const{
 ApiResponse o;CURL* c=curl_easy_init();if(!c){o.error="libcurl initialization failed";return o;}
 std::string url=path.rfind("http",0)==0?path:baseUrl_+path;struct curl_slist* h=nullptr;
 h=curl_slist_append(h,"Accept: application/json");if(method=="POST")h=curl_slist_append(h,"Content-Type: application/json");
 std::string auth;if(!bearer.empty()){auth="Authorization: Bearer "+bearer;h=curl_slist_append(h,auth.c_str());}
 curl_easy_setopt(c,CURLOPT_URL,url.c_str());curl_easy_setopt(c,CURLOPT_HTTPHEADER,h);curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,writeBody);curl_easy_setopt(c,CURLOPT_WRITEDATA,&o.body);
 curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,8L);curl_easy_setopt(c,CURLOPT_TIMEOUT,25L);curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,follow?1L:0L);
 curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L);curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L);curl_easy_setopt(c,CURLOPT_USERAGENT,"DARKZ-HRZ-STORE/Native-CPP");
 if(method=="POST"){curl_easy_setopt(c,CURLOPT_POST,1L);curl_easy_setopt(c,CURLOPT_POSTFIELDS,body.c_str());curl_easy_setopt(c,CURLOPT_POSTFIELDSIZE,static_cast<long>(body.size()));}
 CURLcode rc=curl_easy_perform(c);if(rc==CURLE_OK)curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&o.status);else o.error=curl_easy_strerror(rc);
 curl_slist_free_all(h);curl_easy_cleanup(c);try{o.data=json::parse(o.body);}catch(...){if(o.error.empty()&&o.status>=200&&o.status<300)o.error="Resposta JSON inválida";}return o;
}
bool ApiClient::download(const std::string& p,const std::string& bearer,const std::string& dest,
                         std::uint64_t expectedSize,const std::string& sha1,const std::string& md5,
                         const DownloadProgress& progress,std::string& error)const{
 const std::string url=p.rfind("http",0)==0?p:baseUrl_+p;
 std::string tmp=dest+".darkz-part.XXXXXX";
 int tempFd=::mkstemp(&tmp[0]);if(tempFd<0){error="Não foi possível criar arquivo temporário seguro.";return false;}
 FILE* f=::fdopen(tempFd,"wb");if(!f){::close(tempFd);std::remove(tmp.c_str());error="Não foi possível abrir arquivo temporário seguro.";return false;}
 EVP_MD_CTX* digest=nullptr;const EVP_MD* algorithm=nullptr;
 if(!sha1.empty())algorithm=EVP_sha1();else if(!md5.empty())algorithm=EVP_md5();
 if(algorithm){digest=EVP_MD_CTX_new();if(!digest||EVP_DigestInit_ex(digest,algorithm,nullptr)!=1){if(digest)EVP_MD_CTX_free(digest);std::fclose(f);std::remove(tmp.c_str());error="Não foi possível iniciar a validação de checksum.";return false;}}
 CURL* c=curl_easy_init();if(!c){if(digest)EVP_MD_CTX_free(digest);std::fclose(f);std::remove(tmp.c_str());error="libcurl indisponível.";return false;}
 struct curl_slist* h=nullptr;std::string auth;if(!bearer.empty()){auth="Authorization: Bearer "+bearer;h=curl_slist_append(h,auth.c_str());}
 DownloadSink sink{f,digest,0};ProgressContext pc{&progress,expectedSize};
 curl_easy_setopt(c,CURLOPT_URL,url.c_str());curl_easy_setopt(c,CURLOPT_HTTPHEADER,h);curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,writeDownload);curl_easy_setopt(c,CURLOPT_WRITEDATA,&sink);
 curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,1L);curl_easy_setopt(c,CURLOPT_MAXREDIRS,8L);curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,15L);curl_easy_setopt(c,CURLOPT_TIMEOUT,900L);
 curl_easy_setopt(c,CURLOPT_LOW_SPEED_LIMIT,1024L);curl_easy_setopt(c,CURLOPT_LOW_SPEED_TIME,45L);curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L);curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L);
 curl_easy_setopt(c,CURLOPT_USERAGENT,"DARKZ-HRZ-STORE-R36S/Native-CPP");curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,downloadProgress);curl_easy_setopt(c,CURLOPT_XFERINFODATA,&pc);curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L);
 CURLcode rc=curl_easy_perform(c);long code=0;curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code);
 if(rc==CURLE_OK){std::fflush(f);::fsync(fileno(f));}
 std::fclose(f);curl_slist_free_all(h);curl_easy_cleanup(c);
 std::string actualDigest;
 if(digest&&rc==CURLE_OK){unsigned char bytes[EVP_MAX_MD_SIZE]{};unsigned int length=0;if(EVP_DigestFinal_ex(digest,bytes,&length)==1)actualDigest=lowerHex(bytes,length);}
 if(digest)EVP_MD_CTX_free(digest);
 if(rc!=CURLE_OK||code<200||code>=300){std::remove(tmp.c_str());error=rc==CURLE_ABORTED_BY_CALLBACK?"Download cancelado.":(rc==CURLE_OK?"Servidor respondeu HTTP "+std::to_string(code):curl_easy_strerror(rc));return false;}
 if(expectedSize>0&&sink.written!=expectedSize){std::remove(tmp.c_str());error="Tamanho divergente: esperado "+std::to_string(expectedSize)+" bytes, recebido "+std::to_string(sink.written)+".";return false;}
 std::string expected=!sha1.empty()?sha1:md5;std::transform(expected.begin(),expected.end(),expected.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
 if(!expected.empty()&&actualDigest!=expected){std::remove(tmp.c_str());error="Checksum "+(!sha1.empty()?std::string("SHA-1"):std::string("MD5"))+" não confere. O arquivo parcial foi descartado.";return false;}
 if(std::rename(tmp.c_str(),dest.c_str())!=0){std::remove(tmp.c_str());error="Não foi possível finalizar o arquivo no destino.";return false;}
 return true;
}
}

#pragma once
#include <cctype>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
namespace darkz::json {
struct Value {
 enum class Type { Null,Boolean,Number,String,Array,Object };
 Type type=Type::Null;bool boolean=false;double number=0;std::string string;std::vector<Value> array;std::map<std::string,Value> object;
 const Value& operator[](const std::string& k)const{static const Value empty{};auto i=object.find(k);return i==object.end()?empty:i->second;}
 std::string asString(const std::string& d={})const{return type==Type::String?string:d;}
 double asNumber(double d=0)const{return type==Type::Number?number:d;}
 bool asBool(bool d=false)const{return type==Type::Boolean?boolean:d;}
 const std::vector<Value>& items()const{return array;}
};
inline void utf8(std::string& o,std::uint32_t c){if(c<0x80)o.push_back(static_cast<char>(c));else if(c<0x800){o.push_back(static_cast<char>(0xc0|(c>>6)));o.push_back(static_cast<char>(0x80|(c&63)));}else if(c<0x10000){o.push_back(static_cast<char>(0xe0|(c>>12)));o.push_back(static_cast<char>(0x80|((c>>6)&63)));o.push_back(static_cast<char>(0x80|(c&63)));}else{o.push_back(static_cast<char>(0xf0|(c>>18)));o.push_back(static_cast<char>(0x80|((c>>12)&63)));o.push_back(static_cast<char>(0x80|((c>>6)&63)));o.push_back(static_cast<char>(0x80|(c&63)));}}
class Parser{
 const std::string& s;std::size_t p=0;
 [[noreturn]] void fail(const char* m)const{throw std::runtime_error(std::string("JSON ")+m+" at "+std::to_string(p));}
 void ws(){while(p<s.size()&&std::isspace(static_cast<unsigned char>(s[p])))++p;}
 bool eat(char c){ws();if(p<s.size()&&s[p]==c){++p;return true;}return false;}
 std::string str(){if(!eat('"'))fail("string expected");std::string o;while(p<s.size()){char c=s[p++];if(c=='"')return o;if(static_cast<unsigned char>(c)<32)fail("control character");if(c!='\\'){o+=c;continue;}if(p>=s.size())fail("bad escape");char e=s[p++];switch(e){case '"':o+='"';break;case '\\':o+='\\';break;case '/':o+='/';break;case 'b':o+='\b';break;case 'f':o+='\f';break;case 'n':o+='\n';break;case 'r':o+='\r';break;case 't':o+='\t';break;case 'u':{if(p+4>s.size())fail("short unicode");std::uint32_t cp=0;for(int i=0;i<4;i++){char h=s[p++];cp<<=4;if(h>='0'&&h<='9')cp+=static_cast<unsigned>(h-'0');else if(h>='a'&&h<='f')cp+=static_cast<unsigned>(h-'a'+10);else if(h>='A'&&h<='F')cp+=static_cast<unsigned>(h-'A'+10);else fail("unicode digit");}utf8(o,cp);break;}default:fail("unknown escape");}}fail("unterminated string");}
 Value val(){ws();if(p>=s.size())fail("unexpected end");char c=s[p];if(c=='{')return obj();if(c=='[')return arr();if(c=='"'){Value v;v.type=Value::Type::String;v.string=str();return v;}if(s.compare(p,4,"true")==0){p+=4;Value v;v.type=Value::Type::Boolean;v.boolean=true;return v;}if(s.compare(p,5,"false")==0){p+=5;Value v;v.type=Value::Type::Boolean;return v;}if(s.compare(p,4,"null")==0){p+=4;return {};}auto start=p;if(c=='-')++p;while(p<s.size()&&(std::isdigit(static_cast<unsigned char>(s[p]))||s[p]=='.'||s[p]=='e'||s[p]=='E'||s[p]=='+'||s[p]=='-'))++p;if(start==p)fail("invalid token");Value v;v.type=Value::Type::Number;try{v.number=std::stod(s.substr(start,p-start));}catch(...){fail("number parse");}return v;}
 Value obj(){eat('{');Value v;v.type=Value::Type::Object;if(eat('}'))return v;do{ws();if(p>=s.size()||s[p]!='"')fail("key expected");auto k=str();if(!eat(':'))fail("colon expected");v.object.emplace(k,val());if(eat('}'))return v;}while(eat(','));fail("object delimiter");}
 Value arr(){eat('[');Value v;v.type=Value::Type::Array;if(eat(']'))return v;do{v.array.push_back(val());if(eat(']'))return v;}while(eat(','));fail("array delimiter");}
public:explicit Parser(const std::string& x):s(x){}Value parse(){Value v=val();ws();if(p!=s.size())fail("trailing data");return v;}
};
inline Value parse(const std::string& s){return Parser(s).parse();}
inline std::string escape(const std::string& s){std::string o;for(unsigned char c:s){switch(c){case '"':o+="\\\"";break;case '\\':o+="\\\\";break;case '\n':o+="\\n";break;case '\r':o+="\\r";break;case '\t':o+="\\t";break;default:if(c<32)o+=' ';else o+=static_cast<char>(c);}}return o;}
inline std::string quote(const std::string& s){return "\""+escape(s)+"\"";}
}

#include "darkz/json.hpp"
#include <cassert>
int main(){auto v=darkz::json::parse("{\"user\":\"ark\",\"ok\":true,\"n\":12,\"items\":[\"a\",\"b\"]}");assert(v["user"].asString()=="ark");assert(v["ok"].asBool());assert(v["n"].asNumber()==12);assert(v["items"].items().size()==2);return 0;}

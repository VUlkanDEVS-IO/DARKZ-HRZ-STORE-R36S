#include "darkz/port_policy.hpp"
#include <cassert>
int main(){
 using darkz::portpolicy::hidden;
 assert(hidden("Cuphead"));
 assert(hidden("God of War Collection"));
 assert(hidden("God of War Collections"));
 assert(hidden("Granny"));
 assert(hidden("NFAU2"));
 assert(hidden("NFSU2"));
 assert(hidden("Need for Speed Underground 2"));
 assert(hidden("Quake"));
 assert(hidden("Quake II"));
 assert(!hidden("Ice Scream 1"));
 assert(!hidden("Grand Theft Auto IV"));
 assert(!hidden("Far Cry 3"));
 return 0;
}

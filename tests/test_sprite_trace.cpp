#include "../tools/oracle/sprite_trace.hpp"
#include <cstdio>
#include <stdexcept>
using namespace sprite_trace;
void check(bool ok){if(!ok)throw std::runtime_error("sprite normalization regression");}
int main(){try{
    std::vector<unsigned> draw(4+4*7,0);draw[0]=83;draw[1]=5;draw[2]=2;draw[3]=28;
    Trace a{{67,0,1,4},{67,0,11,0},{67,1,1,1},{89,0x244},draw};
    Trace b=a;b[3][1]=0x144;b.insert(b.begin()+4,{89,0x144});
    check(effective(a)==effective(b));
    b.back().back()=1;check(effective(a)!=effective(b)); // changed vertex is never ignored
    b=a;b[3][1]=0x240;bool rejected=false;try{effective(b);}catch(const std::runtime_error&){rejected=true;}check(rejected);
    b=a;b[2][3]=4;b.insert(b.begin()+3,{67,1,11,1});b.insert(b.begin()+4,{67,2,1,1});
    rejected=false;try{effective(b);}catch(const std::runtime_error&){rejected=true;}check(rejected); // stride cannot supply UV1
    b=a;b.pop_back();b[2][3]=2;check(effective(a)!=effective(b)); // state calls remain exact
    std::puts("Sprite effective trace: 5 controls passed");return 0;
}catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());return 1;}}

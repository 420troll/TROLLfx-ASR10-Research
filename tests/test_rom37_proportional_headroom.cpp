// Isolated arithmetic test; standalone g++ -std=c++17 -O2 -fsanitize=undefined.
// Use an independent quotient with 128-bit intermediate in GCC/Clang;
// on MSVC check the known bounds and bypass cases (no __int128).
#include "../src/rom37_proportional_headroom.hpp"
#include <cstdint>
#include <cstdio>
#include <initializer_list>
using namespace trollfx::rom37_headroom;
int main(){
    const std::int64_t unit=1LL<<24, rail=1LL<<47;
    unsigned long long count=0, changed=0, preserved=0;
    for(int c=-127;c<=127;++c)for(int w=0;w<=127;++w){
        const std::int32_t center=c*65536, width=w*65536;
        for(std::int64_t oscillator:{-8388608LL,-8388607LL,-4194304LL,-1LL,0LL,1LL,4194304LL,8388606LL,8388607LL})
        for(std::int64_t low:{0LL,1LL,16777215LL}){
            const auto original=std::int64_t(center)*unit+2*oscillator*width+low;
            const auto actual=normalize(original,center,width);
            const auto extent=-std::int64_t(center)+width;
            const bool active=c<0&&extent>limit;
#if defined(__SIZEOF_INT128__)
            const auto expected=active?static_cast<std::int64_t>(static_cast<__int128>(original)*limit/extent):original;
            if(actual!=expected)return 1;
#endif
            if(c<0&&(actual< -rail+unit*65535||actual>rail-unit*65535))return 2;
            if(!active){if(actual!=original)return 3;++preserved;}
            else if(actual!=original)++changed;
            ++count;
        }
    }
    std::printf("PASS %llu vectors, %llu bypass vectors, %llu adjusted vectors\n",count,preserved,changed);
    return count==881280&&preserved==661824&&changed==219435?0:4;
}

#include "trollfx/rom10_variation_modulation.hpp"
#include <cstdio>
using namespace trollfx::es5510::rom10;
int main() {
    Rom10VariationBuffers v{kVariationDefaults};
    if(v.active()!=0 || v.current()[3]!=10) return 1;
    if(!v.edit(3,77) || !v.select(1) || v.current()[3]!=24 || v.current()[8]!=99) return 2;
    if(!v.edit(14,12) || !v.select(2) || v.current()[11]!=50 || v.current()[4]!=62) return 3;
    if(!v.select(3) || v.current()[14]!=0 || v.current()[3]!=30) return 4;
    if(!v.select(0) || v.current()[3]!=77 || v.current()[14]!=25) return 5;
    if(!v.select(1) || v.current()[14]!=12) return 6;
    if(v.select(4) || v.edit(15,0)) return 7;
    if(!v.restore(kVariationDefaults,3) || v.current()[14]!=0) return 8;
    if(v.restore(kVariationDefaults,4)) return 9;
    std::puts("ROM-10 variation buffers PASS");
    return 0;
}

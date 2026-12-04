// SPDX-License-Identifier: GPL-3.0-only
#include "../src/rom37_negative_headroom.hpp"
#include <iostream>
int main(){
    using namespace trollfx::es5510::rom37_headroom;
    if(!verify())return 1;
    std::cout<<"PASS 32512 negative-center/width/shift combinations and positive-center invariance\n";
}

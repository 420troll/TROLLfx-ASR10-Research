#include "trollfx/portable_batch_factory.hpp"
#include <iostream>
using namespace trollfx::es5510;
int main(){
    if(portable_batch::create(0)||portable_batch::create(51))return 1;
    unsigned count=0,special=0;
    for(unsigned slot=1;slot<=50;++slot){
        auto a=portable_batch::create(static_cast<EffectSlot>(slot));
        if(!a||a->setParameter("__absent",0))return 2;
        auto b=portable_batch::create(static_cast<EffectSlot>(slot));
        if(!b||a.get()==b.get())return 3;
        if(portable_batch::path(slot)!=portable_batch::Path::Generic)++special;
        ++count;
        std::cout<<"ROM "<<slot<<" constructed\n";
    }
    if(count!=50||special!=3||fx_unit::mapping_count()!=670)return 4;
    std::cout<<"PASS: 50 controller constructors, 3 protected paths, 670 registry mappings\n";
    return 0;
}

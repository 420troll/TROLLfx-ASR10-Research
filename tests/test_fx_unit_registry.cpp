// SPDX-License-Identifier: GPL-3.0-only
#include "trollfx/fx_unit_registry.hpp"
#include <iostream>
using namespace trollfx::es5510::fx_unit;
int main(){
    if(find(0)||find(51)||mapping_count()!=670)return 1;
    std::size_t count=0,variations=0;
    for(unsigned slot=1;slot<=50;++slot){
        const auto* d=find(static_cast<trollfx::es5510::EffectSlot>(slot));
        if(!d||d->slot!=slot||!validate(*d)){
            std::cerr<<"Invalid definition ROM"<<slot<<'\n';return 2;
        }
        int value=0;
        if(d->find("__absent")||d->default_value(d->variation_count,0,value)||
           d->default_value(0,d->mapping_count,value))return 3;
        count+=d->mapping_count;variations+=d->variation_count;
    }
    std::cout<<"PASS 50 definitions "<<count<<" mappings "<<variations<<" variation/default sets\n";
}

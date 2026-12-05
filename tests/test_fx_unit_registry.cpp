// SPDX-License-Identifier: GPL-3.0-only
#include "trollfx/fx_unit_registry.hpp"
#include <iostream>
using namespace trollfx::es5510::fx_unit;
int main(){
    if(find(0)||find(51)||mapping_count()!=682)return 1;
    using namespace secondary_delay;
    for(unsigned slot:{4u,5u}){
        const auto* d=find(static_cast<trollfx::es5510::EffectSlot>(slot));
        if(!d||d->mapping_count!=8)return 4;
        for(unsigned v=0;v<4;++v){
            int value=0;
            if(!d->default_value(v,7,value)||value!=(v==1?150:60))return 5;
        }
        for(unsigned j=4;j<8;++j){
            const auto& m=d->mappings[j];
            for(int raw=0;raw<=(j<6?127:150);++raw){
                Write w[2]{};std::size_t n=0;
                if(!m.encoder(raw,w,2,n)||n!=(j==4?2u:1u))return 6;
                const unsigned reg=j==4?0x7a:j==5?0x07:j==6?0x0f:0x10;
                if(w[0].gpr!=reg||w[0].value24>0xffffffu)return 7;
                if(j>=6&&w[0].value24!=time_word(raw,slot==4?30:44,slot==4?0xea61:0xdf71))return 8;
                if(j==4&&(w[1].gpr!=0x7b||w[1].value24>0xffffffu))return 9;
            }
        }
    }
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

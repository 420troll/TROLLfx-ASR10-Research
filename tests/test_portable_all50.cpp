#include "trollfx/portable_batch_factory.hpp"
#include <iostream>
using namespace trollfx::es5510;
int main(){
    if(portable_batch::create(0)||portable_batch::create(51))return 1;
    // Test the actual production encoder across the recovered full domain.
    for(int v=-99;v<=99;++v){
        ParameterPoint::RegisterWrite w{};std::size_t n=0;
        if(!batch05::rom40::encode_regen(v,&w,1,n)||n!=1||w.gpr!=0x89||
           w.value24!=((static_cast<std::uint32_t>(v)*65536u)&0xffffffu))return 5;
    }
    for(std::size_t i=0;i<128;++i)
        if(verified_calculations::kSharedSine[i]!=rom10::kMixTableA[i])return 6;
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
    if(count!=50||special!=4||fx_unit::mapping_count()!=670)return 4;
    std::cout<<"PASS: 50 controller constructors, 4 protected paths, 670 registry mappings\n";
    return 0;
}

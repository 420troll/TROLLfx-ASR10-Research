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
    // Original ROM08 selector15 center 19/20 and width19, exact six writes.
    for(int center=19;center<=20;++center){
        ParameterPoint::RegisterWrite w[6]{};std::size_t n=0;
        const unsigned a=center==19?0x6400u:0x6800u;
        const unsigned ids[]={0x68,0x67,0x64,0x63,0x8d,0x8e};
        const unsigned vals[]={a,a,a+0x7f100u,a+0x7f100u,0x3232u,0x3232u};
        if(!rom08::center_with_width(center,19,w,6,n)||n!=6)return 7;
        for(unsigned i=0;i<6;++i)if(w[i].gpr!=ids[i]||w[i].value24!=vals[i])return 8;
        if(rom08::center_with_width(center,19,w,5,n)||n!=0)return 9;
    }
    for(int center=0;center<=99;++center)for(int width=0;width<=99;++width){
        ParameterPoint::RegisterWrite w[6]{};std::size_t n=0;
        if(!rom08::center_with_width(center,width,w,6,n)||n!=6)return 10;
        // Width is coupled to the center's legal raw range; it is clipped at
        // either edge before being packed as a repeated 8-bit coefficient.
        const unsigned center_raw=rom08::ceil_raw(center);
        const unsigned width_raw=rom08::ceil_raw(width);
        const unsigned requested=2u*width_raw;
        const unsigned lower=4u*center_raw;
        const unsigned upper=4u*(127u-center_raw);
        const unsigned clipped=requested<lower?(requested<upper?requested:upper):
                                                (lower<upper?lower:upper);
        const unsigned expected=clipped*0x101u;
        if(w[4].gpr!=0x8d||w[5].gpr!=0x8e||
           w[4].value24!=expected||w[5].value24!=w[4].value24)return 11;
    }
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
    if(count!=50||special!=4||fx_unit::mapping_count()!=682)return 4;
    std::cout<<"PASS: 50 controller constructors, 4 protected paths, 682 registry mappings\n";
    return 0;
}

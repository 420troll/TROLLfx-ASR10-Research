#include "trollfx/dual_delays_effect_controller.hpp"
#include <cmath>
#include <cstdlib>
using namespace trollfx::es5510;
namespace m=rom04_v07;
int main() {
    static_assert(m::delay(0)==0x100);
    static_assert(m::delay(350)==0x290500);
    static_assert(m::delay(700)==0x520900);
    static_assert(m::delay(2000)==0xea6100);
    static_assert(m::mix(25)==0x350000);
    static_assert(m::mix(26)==0x370000);
    static_assert(m::mix(99)==0x7fff00);
    static_assert(m::feedback(0)==0);
    static_assert(m::feedback(99)==0x808081);
    static_assert(m::registers[2]==0x06 && m::registers[3]==0x7c);
    for(int i=0;i<=2000;++i)
        if(m::delay(i)!=0x100u+static_cast<unsigned>(i)*0x1e00u) return 1;
    for(int i=1;i<=99;++i)
        if(m::mix(i)<m::mix(i-1) || m::feedback(i)>0xffffffu) return 2;
    DualDelaysEffectController c;
    if(!c.setParameter("delay_time_l",2000)||!c.setParameter("delay_time_r",0)
       ||c.setParameter("delay_time_l",2001)||c.setParameter("feedback",-1)
       ||c.setParameter("mix",100)||c.setParameter("unknown",1)) return 3;
    ValidatedEffectPackage invalid;
    if(c.prepare(invalid,44100.)) return 4;
    float l[3]={0.1f,-0.2f,0.3f},r[3]={-0.1f,0.2f,-0.3f},ol[3]{},orr[3]{};
    const float* in[]={l,r};float* out[]={ol,orr};
    c.process(in,out,3);
    for(int i=0;i<3;++i) if(ol[i]!=0.f||orr[i]!=0.f) return 5;
    if(!c.setParameter("bypass",1)) return 6;
    c.process(in,out,3);
    for(int i=0;i<3;++i) if(ol[i]!=l[i]||orr[i]!=r[i]) return 7;
    return 0;
}

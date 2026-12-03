#include "trollfx/original_cpu_background.hpp"
#include <iostream>
using namespace trollfx::es5510::cpu_background;
int main(){
    FeedbackCallback a,b;
    Write w{};
    if(a.tick(0,w)||a.adopt(0x123456,0))return 1;
    if(!a.adopt(0x400000,100)||!b.adopt(0x4b0000,100))return 2;
    a.set_target(0x430000);b.set_target(0x490000);
    for(unsigned f=0;f<1600;++f){
        const bool aw=a.tick(f,w);
        const bool expect=f==100||f==457||f==814;
        if(aw!=expect)return 3;
        if(aw&&(w.gpr!=0x86||w.value24!=(0x41u+(f-100)/357)*65536u))return 4;
        const bool bw=b.tick(f,w);
        if(bw!=(f==100||f==457))return 5;
        if(bw&&w.value24!=(0x4au-(f-100)/357)*65536u)return 6;
    }
    // Reverse a transition mid-ramp, preserve state, cross zero.
    a.reset();
    if(!a.adopt(0x010000,0))return 7;
    a.set_target(0xfe0000);
    if(!a.tick(0,w)||w.value24!=0)return 8;
    if(!a.tick(357,w)||w.value24!=0xff0000)return 9;
    a.set_target(0x010000);
    if(!a.tick(714,w)||w.value24!=0)return 10;
    if(!a.tick(1071,w)||w.value24!=0x010000)return 11;
    if(a.tick(1428,w))return 12;
    a.reset();if(a.tick(1785,w))return 13;
    // Exhaustively test the neutral-source signed state recurrence.
    for(int start=-128;start<=127;++start)for(int target=-128;target<=127;++target){
        Slew s{start};
        for(int step=0;step<256;++step){
            const bool changed=s.tick(target);
            const int distance=target-start;
            const int n=step+1;
            const int expected=distance>0?start+std::min(n,distance):
                                         start-std::min(n,-distance);
            if(s.current!=expected||s.feedback().value24!=word24(expected*65536LL)||
                changed!=(step<(distance<0?-distance:distance)))return 14;
        }
    }
    // Original recovered rotor arithmetic, no displayed-value mapping claim.
    if(!verify_rotor_vectors())return 15;
    Rotor r{0x0104};r.tick(0,0x32);if(r.state!=0x0104)return 16;
    r.tick(0x4000,0x32);if(r.state!=0x0172)return 17;
    r.tick(0,0x32);if(r.state!=0x0104)return 18;
    // Exhaustively invert the exact five-register tuple for every legal state.
    for(int state=0x0104;state<=0x6000;++state){
        const auto c=Rotor{state}.coefficients();
        std::array<std::uint32_t,5> words{};
        for(unsigned i=0;i<5;++i)words[i]=c[i].value24;
        std::int32_t recovered=-1;
        if(!RotorCallback::recover_state(words,recovered)||recovered!=state)return 19;
        words[4]^=1u;
        if(RotorCallback::recover_state(words,recovered))return 20;
    }
    RotorCallback rc;
    const auto initial=Rotor{0x0104}.coefficients();
    std::array<std::uint32_t,5> words{};
    for(unsigned i=0;i<5;++i)words[i]=initial[i].value24;
    if(!rc.adopt(words,0x4000,0x32,10))return 21;
    std::array<Write,5> out{};
    if(rc.tick(9,out)||!rc.tick(10,out)||rc.rotor.state!=0x0172)return 22;
    if(rc.tick(366,out)||!rc.tick(367,out)||rc.rotor.state!=0x01e0)return 23;
    rc.target_word=0;
    if(!rc.tick(724,out)||rc.rotor.state!=0x0172)return 24;
    if(!rc.tick(1081,out)||rc.rotor.state!=0x0104)return 25;
    if(!rc.tick(1438,out)||rc.rotor.state!=0x0104)return 26;
    for(unsigned i=0;i<5;++i)
        if(out[i].gpr!=initial[i].gpr||out[i].value24!=initial[i].value24)return 27;
    rc.reset();if(rc.tick(1795,out))return 28;
    std::cout<<"PASS: neutral feedback signed recurrence, timing, reset and instance isolation; rotor anchors\n";
}

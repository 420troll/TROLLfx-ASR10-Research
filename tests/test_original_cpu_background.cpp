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
    // ROM12: all four captured operand sets and both corrected VAR3 vectors.
    constexpr int targets[]{0x170000,0x120000,0x030000,0x0f0000};
    for(unsigned v=1;v<=4;++v)if(rom12_captured_target(v)!=targets[v-1])return 29;
    if(rom12_target(-10241,0x20,3)!=0 || rom12_target(0,0x40,6)!=0x060000)return 30;
    if(quarter_step(0x11fffd,0x030000)!=0x0e3ffd ||
       quarter_step(0x030111,0x030000)!=0x0300cc)return 31;
    Rom12Smoothing f{};
    constexpr int up[]{0x173ffd,0x176ffd,0x1793fd,0x17aefd,0x17c33d,0x17d26d};
    f.current=0x16fffd;
    for(auto expected:up)if(!f.update(0x180000,w)||w.gpr!=0x85||w.value24!=unsigned(expected))return 32;
    constexpr int down[]{0x17bfbc,0x178fcd,0x176bd9,0x1750e2,0x173ca9,0x172d7e};
    f.current=0x17ffa6;
    for(auto expected:down)if(!f.update(0x170000,w)||w.value24!=unsigned(expected))return 33;
    for(unsigned v=1;v<=4;++v){
        f.current=0;const auto target=rom12_captured_target(v);
        if(!f.update(target,w)||w.value24!=unsigned(target/4))return 34;
        for(int i=0;i<100;++i){const auto prev=f.current;f.update(target,w);
            if(f.current<prev||f.current>target)return 35;}
        if(target-f.current>3)return 36;
    }
    NominalClock fc;fc.reset(10);
    for(unsigned i=0;i<1200;++i)if(fc.due(i)!=(i>=10&&(i-10)%357==0))return 37;
    std::cout<<"PASS: neutral feedback signed recurrence, timing, reset and instance isolation; rotor anchors; ROM12 operands, reversals and timing\n";
}

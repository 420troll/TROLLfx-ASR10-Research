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
    std::cout<<"PASS: neutral feedback signed recurrence, timing, reset and instance isolation; rotor anchors\n";
}

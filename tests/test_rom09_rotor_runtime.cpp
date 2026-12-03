#include "trollfx/rom09_rotor_runtime.hpp"
#include <cassert>
using namespace trollfx::es5510::cpu_background;
int main(){
 for(int i=0;i<=0x7fff;++i){auto c=Rotor{i}.coefficients();std::array<std::uint32_t,5>w{};for(unsigned n=0;n<5;++n)w[n]=c[n].value24;int q=-1;assert(Rom09Runtime::recover(w,q)&&q==i);}
 Rom09Runtime r;auto c=Rotor{260}.coefficients();std::array<std::uint32_t,5>w{};for(unsigned n=0;n<5;++n)w[n]=c[n].value24;assert(r.adopt(w,0));std::array<Write,5> out{};
 assert(r.tick(0,96,3,50,false,out)&&r.rotor.state==772);
 assert(r.tick(357,96,2,50,false,out)&&r.rotor.state==662);
 assert(r.tick(714,96,2,50,false,out)&&r.rotor.state==552);
 assert(r.tick(1071,96,2,50,false,out)&&r.rotor.state==516);
 assert(r.tick(1428,96,2,50,true,out)&&r.rotor.state==626);
 assert(!r.tick(1429,96,2,50,true,out));
 assert(r.tick(1785,96,2,50,false,out)&&r.rotor.state==516);
}

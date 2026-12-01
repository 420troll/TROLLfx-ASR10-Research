// SPDX-License-Identifier: GPL-3.0-only
#include "trollfx/fx_unit_switch.hpp"
#include <cstdlib>
#include <iostream>
#include <thread>
using trollfx::es5510::fx_unit::SwitchMailbox;
void check(bool ok){if(!ok)std::abort();}
struct Tracked {
    unsigned id;
    std::thread::id owner;
    unsigned& destroyed;
    Tracked(unsigned i,unsigned& count):id(i),owner(std::this_thread::get_id()),destroyed(count){}
    ~Tracked(){check(std::this_thread::get_id()==owner);++destroyed;}
};
int main(){
    constexpr unsigned iterations=100000;
    unsigned destroyed=0;
    {
        SwitchMailbox<Tracked> box;
        check(box.can_stage()&&!box.ready()&&!box.collect());
        std::thread audio([&]{
            for(unsigned i=1;i<=iterations;++i){
                while(!box.ready())std::this_thread::yield();
                check(box.activate());
                check(box.active()&&box.active()->id==i);
            }
        });
        for(unsigned i=1;i<=iterations;++i){
            auto next=std::make_unique<Tracked>(i,destroyed);
            check(box.stage(std::move(next))&&!next);
            check(!box.can_stage());
            while(!box.collect())std::this_thread::yield();
            check(destroyed==i-1);
        }
        audio.join();
        check(box.can_stage()&&!box.ready());
    }
    check(destroyed==iterations);
    std::cout<<"PASS "<<iterations<<" ordered ownership handoffs; all destruction on control thread\n";
}

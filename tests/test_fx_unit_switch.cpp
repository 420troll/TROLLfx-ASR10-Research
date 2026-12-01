// SPDX-License-Identifier: GPL-3.0-only
#include "trollfx/fx_unit_switch.hpp"
#include <cassert>
#include <iostream>
#include <thread>
using trollfx::es5510::fx_unit::SwitchMailbox;
struct Tracked {
    unsigned id;
    std::thread::id owner;
    unsigned& destroyed;
    Tracked(unsigned i,unsigned& count):id(i),owner(std::this_thread::get_id()),destroyed(count){}
    ~Tracked(){assert(std::this_thread::get_id()==owner);++destroyed;}
};
int main(){
    constexpr unsigned iterations=100000;
    unsigned destroyed=0;
    {
        SwitchMailbox<Tracked> box;
        assert(box.can_stage()&&!box.ready()&&!box.collect());
        std::thread audio([&]{
            for(unsigned i=1;i<=iterations;++i){
                while(!box.ready())std::this_thread::yield();
                assert(box.activate());
                assert(box.active()&&box.active()->id==i);
            }
        });
        for(unsigned i=1;i<=iterations;++i){
            auto next=std::make_unique<Tracked>(i,destroyed);
            assert(box.stage(std::move(next))&&!next);
            assert(!box.can_stage());
            while(!box.collect())std::this_thread::yield();
            assert(destroyed==i-1);
        }
        audio.join();
        assert(box.can_stage()&&!box.ready());
    }
    assert(destroyed==iterations);
    std::cout<<"PASS "<<iterations<<" ordered ownership handoffs; all destruction on control thread\n";
}

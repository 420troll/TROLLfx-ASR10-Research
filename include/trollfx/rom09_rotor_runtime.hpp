// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "trollfx/original_cpu_background.hpp"
namespace trollfx::es5510::cpu_background {
// Host adapter: explicit Slow/Fast, no external modulation source.
// Low stack bytes 04/00 are captured anchors, not a proven universal law.
struct Rom09Runtime {
    Rotor rotor{};
    NominalClock clock{};
    bool active=false;
    static constexpr bool recover(const std::array<std::uint32_t,5>& words,int& state) noexcept {
        int lo=0,hi=0x7fff;
        while(lo<=hi){
            const int mid=lo+(hi-lo)/2;
            const auto c=Rotor{mid}.coefficients();
            if(c[1].value24<words[1])lo=mid+1;
            else if(c[1].value24>words[1])hi=mid-1;
            else {for(unsigned i=0;i<5;++i)if(c[i].value24!=words[i])return false;
                state=mid;return true;}
        }
        return false;
    }
    constexpr bool adopt(const std::array<std::uint32_t,5>& words,std::uint64_t frame) noexcept {
        int state=0;if(!recover(words,state))return false;
        rotor.state=state;clock.reset(frame);active=true;return true;
    }
    constexpr bool tick(std::uint64_t frame,unsigned fast,unsigned slow,unsigned inertia,bool fast_selected,
                        std::array<Write,5>& out) noexcept {
        if(!active||!clock.due(frame)||fast>127||slow>127||inertia>127)return false;
        const unsigned lo=std::min(fast,slow),hi=std::max(fast,slow);
        const auto lower=static_cast<std::uint16_t>((lo<<8)|(lo==hi?0:4));
        const auto upper=static_cast<std::uint16_t>(hi<<8);
        const bool increase=fast_selected ? fast>=slow : slow>fast;
        if(!rotor.tick_bounded(increase?0x4000:0,static_cast<std::uint8_t>(inertia),lower,upper))return false;
        out=rotor.coefficients();return true;
    }
};
}

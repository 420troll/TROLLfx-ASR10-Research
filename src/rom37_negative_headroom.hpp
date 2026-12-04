// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace trollfx::es5510::rom37_headroom {
// Compatibility candidate, NOT a recovered silicon behavior.
// Preserve the requested width register. Reduce only the effective multiplier
// on the negative-center modulation instruction, before it can hit the rail.
// One raw panel coefficient step (1/128 of full scale) of guard band.
constexpr std::int64_t kLow=-(std::int64_t(1)<<47);
constexpr std::int64_t kHigh=(std::int64_t(1)<<47)-1;
constexpr std::int64_t kMargin=std::int64_t(1)<<40;
constexpr std::int32_t width(std::int32_t requested, std::int32_t center,
    std::int64_t accumulator, unsigned shift) noexcept {
    if(center>=0 || requested<=0 || shift<1 || shift>2 ||
       accumulator<kLow || accumulator>kHigh)return requested;
    const auto available=accumulator-kLow-kMargin;
    const auto divisor=(std::int64_t(1)<<23)*(std::int64_t(1)<<shift);
    const auto safe=available>0?available/divisor:0;
    return safe<requested?static_cast<std::int32_t>(safe):requested;
}
constexpr bool verify() noexcept {
    for(int c=-127;c<0;++c)for(int w=0;w<=127;++w)for(unsigned shift=1;shift<=2;++shift){
        const auto a=std::int64_t(c)*(std::int64_t(1)<<40);
        const auto q=width(w*65536,c*65536,a,shift);
        if(q<0||q>w*65536)return false;
        const auto p=-(std::int64_t(1)<<23)*q*(std::int64_t(1)<<shift);
        if(a+p<kLow+kMargin)return false;
    }
    return width(127*65536,0,0,1)==127*65536 &&
           width(127*65536,-27*65536,-27*(std::int64_t(1)<<40),1)==100*65536 &&
           width(90*65536,-27*65536,-27*(std::int64_t(1)<<40),1)==90*65536;
}
// Exhaustive verify() runs in the standalone regression executable; avoid
// compiler-specific constexpr evaluation step limits in production builds.
static_assert(width(127*65536,-27*65536,-27*(std::int64_t(1)<<40),1)==100*65536);
static_assert(width(127*65536,0,0,1)==127*65536);
}

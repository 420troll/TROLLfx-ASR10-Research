// ROM-17 SMALL PLATE effect-specific register mapping.
// Each captured pair is an OS 3.53 one-step anchor. Values outside those
// anchors are bounded experimental extrapolations for hardware listening.
#pragma once
#include "trollfx/es5510_factory_registry.hpp"
#include "trollfx/small_plate_balance_table.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace trollfx::es5510::small_plate {
using Write = ParameterPoint::RegisterWrite;
struct Group { std::array<Write, 2> writes{}; std::size_t count=0; bool provisional=true; };
inline std::uint32_t u24(std::int64_t value) noexcept {
    return static_cast<std::uint32_t>(std::clamp<std::int64_t>(value,0,0xffffff));
}
inline int rounded(double v) noexcept { return static_cast<int>(std::lround(v)); }

// OS capture: 0.71 s -> 0x1b0000; 0.73 s -> 0x1c0000 (GPR 0x6e).
// The manual's 0.2..100 s range is bounded piecewise between those anchors.
inline Group decay_time_hundredths(int hundredths) noexcept {
    const double seconds=std::clamp(hundredths/100.0,0.2,100.0);
    double code=0.0;
    if(seconds<=0.71) code=(seconds-0.2)*(27.0/0.51);
    else if(seconds<=0.73) code=27.0+(seconds-0.71)*50.0;
    else code=28.0+(seconds-0.73)*(99.0/99.27);
    Group g; g.count=1; g.writes[0]={0x6e,u24(static_cast<std::int64_t>(rounded(code))<<16)};
    return g;
}

// Captured 0 -> 1 ms: GPR 0x37 +0x1e00, then GPR 0x22 +0x1e00.
inline Group predelay_ms(int value) noexcept {
    value=std::clamp(value,0,500); Group g; g.count=2;
    g.writes[0]={0x37,u24(0x607900ll+std::int64_t(value)*0x1e00)};
    g.writes[1]={0x22,u24(0xaf9400ll+std::int64_t(value)*0x1e00)};
    return g;
}

// Captured 0 -> 1: 0x6d 000000->010000; 0x6c 7fffff->7effff.
inline Group high_freq_damping(int value) noexcept {
    value=std::clamp(value,0,99); Group g; g.count=2;
    g.writes[0]={0x6d,u24(std::int64_t(value)<<16)};
    g.writes[1]={0x6c,u24(0x7fffffll-(std::int64_t(value)<<16))}; return g;
}

// Matched ROM-17 OS capture at the upper endpoint: 99->98 changes 0x73 and 0x74;
// the reverse 98->99 restores the exact values. Interior points extrapolate linearly.
inline Group high_freq_bandwidth(int value) noexcept {
    value=std::clamp(value,1,99); Group g; g.count=2;
    g.writes[0]={0x73,u24(std::int64_t(value+28)<<16)};
    g.writes[1]={0x74,u24((std::int64_t(99-value)<<16)|0xffff)}; return g;
}

// Captures: DIFFUS1 79->80 writes 0x75/0x76; DIFFUS2 87->88 writes 0x77/0x89.
inline Group diffusion1(int value) noexcept {
    value=std::clamp(value,0,99); Group g; g.count=2;
    g.writes[0]={0x75,u24(std::int64_t(value)<<16)};
    g.writes[1]={0x76,u24(std::int64_t(256-value)<<16)}; return g;
}
inline Group diffusion2(int value) noexcept {
    value=std::clamp(value,0,99); Group g; g.count=2;
    g.writes[0]={0x77,u24(std::int64_t(value)<<16)};
    g.writes[1]={0x89,u24(std::int64_t(256-value)<<16)}; return g;
}

// Capture: DECAY DEFINITION 51->52 changes 0x71/0x72 by +/-2.
inline Group decay_definition(int value) noexcept {
    value=std::clamp(value,0,99); const int raw=std::clamp(65+2*(value-51),0,255);
    Group g; g.count=2; g.writes[0]={0x71,u24(std::int64_t(raw)<<16)};
    g.writes[1]={0x72,u24(std::int64_t(256-raw)<<16)}; return g;
}

// Captures: each ER level's 0->+1 change writes its own GPR 0xa0..0xa3 by +0x010000.
inline Group early_reflection_level(unsigned index,int value) noexcept {
    value=std::clamp(value,-99,99); Group g;
    if(index>3) return g;
    g.count=1;
    g.writes[0]={static_cast<std::uint8_t>(0xa0+index),
                 static_cast<std::uint32_t>((static_cast<std::uint32_t>(value)<<16)&0xffffffu)};
    return g;
}

// Full ROM-17 OS 3.53 sweep: both GPRs are refreshed on every edit. The
// attenuated coefficient moves from A5 to A4 across zero; the tables preserve
// captured duplicate display states that differ with edit direction. Entries
// encode register bits 23..8 and come from the 396-transition private sweep.
inline Group lr_balance(int value, int previous_value) noexcept {
    value=std::clamp(value,-99,99);
    previous_value=std::clamp(previous_value,-99,99);
    const auto& table = value < previous_value ? detail::kBalanceDecreasing
                                                : detail::kBalanceIncreasing;
    const auto pair=table[static_cast<std::size_t>(value+99)];
    Group g; g.count=2; g.provisional=false;
    // Preserve OS write order: A5, then A4, including the unchanged full-gain side.
    g.writes[0]={0xa5,u24(std::int64_t(pair.a5)<<8)};
    g.writes[1]={0xa4,u24(std::int64_t(pair.a4)<<8)};
    return g;
}
} // namespace trollfx::es5510::small_plate

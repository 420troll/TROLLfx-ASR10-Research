// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "trollfx/es5510_factory_runtime.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace trollfx::es5510::rom02_v01 {
using Write = ParameterPoint::RegisterWrite;
struct Group { std::array<Write,6> writes{}; std::size_t count=0; bool provisional=false; };
constexpr std::uint32_t clamp24(std::int64_t x) noexcept {
    return x<0 ? 0u : x>0xffffff ? 0xffffffu : static_cast<std::uint32_t>(x);
}
constexpr std::uint32_t affine(int value,int anchor,std::uint32_t raw,std::int64_t slope) noexcept {
    return clamp24(static_cast<std::int64_t>(raw)+static_cast<std::int64_t>(value-anchor)*slope);
}

// ROM-02 pilot captured DECAY 39->40 and LFD +6->+7. GPR 0x6C packs
// LFD in its high byte and the DECAY OS raw code (display+11) in its low byte.
// The remaining coefficient slopes below are provisional local extrapolations.
inline Group decay_lfd(int decay_display,int lfd_display) noexcept {
    Group g; g.count=5; g.provisional=(decay_display<39||decay_display>40||lfd_display<6||lfd_display>7);
    const auto decay_raw=static_cast<std::uint32_t>(decay_display+11);
    const auto lfd_raw=static_cast<std::uint32_t>(static_cast<std::uint8_t>(lfd_display+2));
    g.writes[0]={0x6e,decay_raw<<16};
    g.writes[1]={0x6c,(lfd_raw<<16)|decay_raw};
    g.writes[2]={0x04,decay_raw<<16};
    g.writes[3]={0x05,affine(decay_display,39,0xce0000,-0x10000)};
    g.writes[4]={0x06,affine(decay_display,39,0x6c77ff,-0xca00)};
    return g;
}
inline Group diffusion(int value) noexcept {
    Group g; g.count=3; g.provisional=value<50||value>51;
    g.writes[0]={0x07,affine(value,50,0x400000,0x10000)};
    g.writes[1]={0x08,affine(value,50,0xc00000,-0x10000)};
    g.writes[2]={0x0a,affine(value,50,0x5fffff,-0x10200)};
    return g;
}
inline Group high_freq_damping(int value) noexcept {
    Group g; g.count=2; g.provisional=value<50||value>51;
    g.writes[0]={0x00,affine(value,50,0x400000,0x10000)};
    g.writes[1]={0x01,affine(value,50,0x3fffff,-0x10000)};
    return g;
}
inline Group high_freq_bandwidth(int value) noexcept {
    Group g; g.count=2; g.provisional=value<50||value>51;
    g.writes[0]={0x03,affine(value,50,0x400000,0x10000)};
    g.writes[1]={0x02,affine(value,50,0x3fffff,-0x10000)};
    return g;
}
inline Group detune_rate(int value) noexcept {
    Group g; g.count=1; g.provisional=value<20||value>21;
    g.writes[0]={0x6a,affine(value,20,0x0003d7,0xc5)};
    return g;
}
inline Group detune_amount(int value) noexcept {
    Group g; g.count=1; g.provisional=value<4||value>5;
    g.writes[0]={0x6d,affine(value,4,0x000300,0x80)};
    return g;
}
inline Group pre_delay(int value) noexcept {
    Group g; g.count=2; g.provisional=value<0||value>1;
    g.writes[0]={0x10,affine(value,0,0x470000,0x2c00)};
    g.writes[1]={0x13,affine(value,0,0x819a00,0x2c00)};
    return g;
}
} // namespace trollfx::es5510::rom02_v01

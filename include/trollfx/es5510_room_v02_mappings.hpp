// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "trollfx/es5510_factory_runtime.hpp"
#include "trollfx/es5510_room_v01_maps.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace trollfx::es5510::room_v02 {
using Write = ParameterPoint::RegisterWrite;
struct Group { std::array<Write,6> writes{}; std::size_t count=0; bool provisional=false; };
constexpr std::uint32_t clamp24(std::int64_t x) noexcept {
    return x<0 ? 0u : x>0xffffff ? 0xffffffu : static_cast<std::uint32_t>(x);
}
constexpr std::uint32_t affine(int value,int anchor,std::uint32_t raw_at_anchor,std::int64_t delta_per_step) noexcept {
    return clamp24(static_cast<std::int64_t>(raw_at_anchor)+static_cast<std::int64_t>(value-anchor)*delta_per_step);
}
inline Group decay(int display,bool increasing) noexcept {
    const auto& row=increasing ? room_v01_maps::kDecayUp[static_cast<std::size_t>(display)]
                               : room_v01_maps::kDecayDown[static_cast<std::size_t>(display)];
    constexpr std::array<std::uint8_t,4> regs{{0x6e,0x03,0x04,0x05}};
    Group g; g.count=regs.size();
    for(std::size_t i=0;i<regs.size();++i) g.writes[i]={regs[i],row[i]};
    return g;
}
// ROOM OS pilot anchor: +6 -> GPR 5B high byte 08; +7 -> 09. Provisional
// two's-complement byte extension across the manual's signed display domain.
inline Group low_freq_decay(int value) noexcept {
    const auto signed_code=static_cast<std::uint8_t>(value+2);
    Group g; g.count=1; g.provisional=true; g.writes[0]={0x5b,static_cast<std::uint32_t>(signed_code)<<16}; return g;
}
// ROOM OS display pilot captured 50->51. Other display values extend these
// adjacent measured coefficient slopes; full-domain factory arithmetic is not claimed.
inline Group diffusion(int value) noexcept {
    constexpr std::array<std::uint8_t,6> regs{{0x07,0x09,0x0a,0x0b,0x0c,0x12}};
    constexpr std::array<std::uint32_t,6> a{{0x400000,0xc00000,0x5fffff,0x330000,0xcd0000,0x6badff}};
    constexpr std::array<std::int64_t,6> d{{0x10000,-0x10000,-0x10200,0xcc00,-0xcc00,-0xa3d5}};
    Group g; g.count=regs.size(); g.provisional=value<50||value>51;
    for(std::size_t i=0;i<regs.size();++i) g.writes[i]={regs[i],affine(value,50,a[i],d[i])};
    return g;
}
// ROOM capture: display 9->10, ordered GPR 6C then 6D.
inline Group high_freq_damping(int value) noexcept {
    Group g; g.count=2; g.provisional=value<9||value>10;
    g.writes[0]={0x6c,affine(value,9,0x73ffff,-0x10000)};
    g.writes[1]={0x6d,affine(value,9,0x0c0000,0x10000)};
    return g;
}
// ROOM capture: display 84->85, ordered GPR 02 then 00.
inline Group high_freq_bandwidth(int value) noexcept {
    Group g; g.count=2; g.provisional=value<84||value>85;
    g.writes[0]={0x02,affine(value,84,0x6c0000,0x10000)};
    g.writes[1]={0x00,affine(value,84,0x13ffff,-0x10000)};
    return g;
}
// ROOM captures: 26->27 changes GPR 6A by +0xC4.
inline Group detune_rate(int value) noexcept {
    Group g; g.count=1; g.provisional=value<26||value>27;
    g.writes[0]={0x6a,affine(value,26,0x000873,0xc4)};
    return g;
}
// ROOM captures: 8->9 changes GPR 68 by +0x80.
inline Group detune_amount(int value) noexcept {
    Group g; g.count=1; g.provisional=value<8||value>9;
    g.writes[0]={0x68,affine(value,8,0x000580,0x80)};
    return g;
}
// ROOM capture: 1->2 changes GPRs 01 and 08 by +0x1E00 each.
inline Group pre_delay(int value) noexcept {
    Group g; g.count=2; g.provisional=value<1||value>2;
    g.writes[0]={0x01,affine(value,1,0x164300,0x1e00)};
    g.writes[1]={0x08,affine(value,1,0x50dd00,0x1e00)};
    return g;
}
} // namespace trollfx::es5510::room_v02

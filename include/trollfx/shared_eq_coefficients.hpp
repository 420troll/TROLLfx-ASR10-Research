// SPDX-License-Identifier: GPL-3.0-only
// Evidence e60cfd7; independently reproduced all 88 observations.
// Mid interpolation candidate max 1 LSB error before anchor override (0990e9e).
// Bass node rounding inferred; full Q table recovered in 73884c5.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
namespace trollfx::es5510::shared_eq {
constexpr double kRate=10000000.0/336.0;
constexpr double kPi=3.14159265358979323846;
constexpr double kScale=8388608.0;
struct Anchor {int hz;int value;};
inline constexpr std::array<Anchor,28> kMid{{{227,-8377748},{228,-8377700},{509,-8340082},{510,-8339938},{700,-8294809},{701,-8294571},{964,-8213329},{965,-8212996},{1000,-8201343},{1001,-8201010},{1111,-8156253},{1112,-8155827},{2000,-7650189},{2001,-7649491},{2400,-7332181},{2401,-7331311},{3707,-5946033},{3708,-5944783},{5191,-3834576},{5192,-3832991},{5294,-3671380},{5295,-3669796},{6000,-2511001},{6001,-2509310},{7089,-621678},{7090,-619913},{9058,2808229},{9059,2809893}}};
inline constexpr std::array<Anchor,9> kBass{{{100,8216070},{120,8181583},{121,8179858},{193,8055703},{194,8053978},{200,8043632},{201,8041908},{500,7547236},{501,7545598}}};
inline constexpr std::array<std::uint32_t,18> kQ{{0x040000u,0x100000u,0x400000u,0x700000u,0x720000u,0x740000u,0x760000u,0x780000u,0x7a0000u,0x7c0000u,0x7e0000u,0x7e5000u,0x7f0000u,0x7f4000u,0x7f8000u,0x7fc000u,0x7fe000u,0x7ff000u}};
inline constexpr std::uint32_t word(int n) noexcept {return std::uint32_t(n)&0xffffffu;}
inline constexpr std::uint32_t negate(std::uint32_t n) noexcept {return (0u-n)&0xffffffu;}
inline int mid_node(int f) noexcept {return int(std::lround(-kScale*std::cos(2*kPi*f/kRate)));}
inline double bass_node(int f) noexcept {const double t=std::tan(kPi*f/kRate);return kScale*(1-t)/(1+t);}
inline std::uint32_t mid(int f) noexcept {
    if(f<0)f=0;if(f>9999)f=9999;
    for(auto a:kMid)if(a.hz==f)return word(a.value);
    const int lo=f/256*256;
    // Candidate nodes from 0990e9e, not a direct firmware table dump.
    // Preserve all directly observed anchors above; candidate max error 1 LSB.
    constexpr std::array<int,41> nodes{{-8388608,-8376360,-8339651,-8278589,-8193352,-8084188,-7951417,-7795427,-7616672,-7415675,-7193023,-6949366,-6685415,-6401942,-6099774,-5779793,-5442934,-5090181,-4722563,-4341155,-3947069,-3541458,-3125504,-2700424,-2267458,-1827870,-1382945,-933981,-482289,-29190,423995,875942,1325331,1770849,2211197,2645087,3071253,3488450,3895461,4291096,4674200}};
    const unsigned i=unsigned(lo/256);
    const double a=nodes[i],b=nodes[i+1];
    int c=int(std::floor(a+(b-a)*(f-lo)/256.0+0.5));
    if(c< -8388607)c=-8388607;if(c>8388607)c=8388607;
    return word(c);
}
inline std::uint32_t bass(int f) noexcept {
    if(f<0)f=0;if(f>1000)f=1000;
    for(auto a:kBass)if(a.hz==f)return word(a.value);
    if(f<256)return word(int(std::ceil(8388508.0+(7947066.0-8388508.0)*f/256.0)));
    const int lo=f/256*256;
    const double a=bass_node(lo),b=bass_node(lo+256);
    return word(int(std::lround(a+(b-a)*(f-lo)/256.0)));
}
// Direct original Q table, display 1..18, raw index display-1.
inline constexpr bool q_observed(int q,std::uint32_t& out) noexcept {
    if(q<1||q>18)return false;
    out=kQ[static_cast<unsigned>(q-1)];return true;
}
} // namespace trollfx::es5510::shared_eq

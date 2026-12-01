// SPDX-License-Identifier: GPL-3.0-only
// Evidence e60cfd7; independently reproduced all 88 observations.
// Mid interpolation original nodes and integer truncation: 34/34 observations.
// Bass and treble tables recovered from original memory in 408a2b3; full Q table in 73884c5.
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
    // Direct signed 24-bit nodes and magnitude-truncating interpolation, 496c0dc.
    constexpr std::array<int,41> nodes{{-8388608,-8376360,-8339651,-8278589,-8193351,-8084188,-7951417,-7795426,-7616672,-7415675,-7193023,-6949366,-6685415,-6401942,-6099773,-5779793,-5442933,-5090181,-4722563,-4341154,-3947069,-3541457,-3125504,-2700423,-2267457,-1827870,-1382944,-933980,-482288,-29188,423996,875943,1325332,1770851,2211197,2645087,3071254,3488451,3895463,4291096,8388607}};
    const unsigned i=unsigned(lo/256);
    const int c=nodes[i]+int((std::int64_t(nodes[i+1])-nodes[i])*(f-lo)/256);
    return word(c);
}
inline std::uint32_t bass(int f) noexcept {
    if(f<0)f=0;if(f>1000)f=1000;
    constexpr std::array<int,5> nodes{{8388508,7947066,7527572,7127946,6746265}};
    const unsigned i=unsigned(f/256);
    return word(nodes[i]+int((std::int64_t(nodes[i+1])-nodes[i])*(f&255)/256));
}
inline std::uint32_t treble(int khz) noexcept {
    if(khz<1)khz=1;if(khz>15)khz=15;
    constexpr std::array<int,15> nodes{{6781333,5427665,4247687,3187874,2210102,1285436,390314,-496025,-1393540,-2323215,-3309098,-4380986,-5578445,-6957435,-8378074}};
    return word(nodes[unsigned(khz-1)]);
}
// Direct original Q table, display 1..18, raw index display-1.
inline constexpr bool q_observed(int q,std::uint32_t& out) noexcept {
    if(q<1||q>18)return false;
    out=kQ[static_cast<unsigned>(q-1)];return true;
}
} // namespace trollfx::es5510::shared_eq

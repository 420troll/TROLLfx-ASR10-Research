// SPDX-License-Identifier: GPL-3.0-only
// Evidence e60cfd7; independently reproduced all 88 observations.
// Mid interpolation candidate max 13 LSB error before anchor override.
// Bass node rounding inferred; Q values above 7 not recovered.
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
inline constexpr std::array<std::uint32_t,7> kQ{{262144,1048576,4194304,7340032,7471104,7602176,7733248}};
inline constexpr std::uint32_t word(int n) noexcept {return std::uint32_t(n)&0xffffffu;}
inline constexpr std::uint32_t negate(std::uint32_t n) noexcept {return (0u-n)&0xffffffu;}
inline int mid_node(int f) noexcept {return int(std::lround(-kScale*std::cos(2*kPi*f/kRate)));}
inline double bass_node(int f) noexcept {const double t=std::tan(kPi*f/kRate);return kScale*(1-t)/(1+t);}
inline std::uint32_t mid(int f) noexcept {
    if(f<0)f=0;if(f>9999)f=9999;
    for(auto a:kMid)if(a.hz==f)return word(a.value);
    const int lo=f/256*256;
    // Interpolate unrounded analytic nodes, matching the audited candidate.
    const double a=-kScale*std::cos(2*kPi*lo/kRate);
    const double b=-kScale*std::cos(2*kPi*(lo+256)/kRate);
    int c=int(std::lround(a+(b-a)*(f-lo)/256.0));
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
// Only proven Q anchors are exported. Do not silently extrapolate unknown Q 8..18.
inline constexpr bool q_observed(int q,std::uint32_t& out) noexcept {
    if(q<1||q>7)return false;
    out=kQ[static_cast<unsigned>(q-1)];return true;
}
} // namespace trollfx::es5510::shared_eq

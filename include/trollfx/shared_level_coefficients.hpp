// SPDX-License-Identifier: GPL-3.0-only
// Recovered OS 3.53 tables: db1498b and 338a7ee, checked against 7e584ef.
// Raw-to-display mapping is provisional; do not assume shared handler destinations.
#pragma once
#include <array>
#include <cstdint>
namespace trollfx::es5510::shared_level {
inline constexpr std::array<std::uint16_t,128> kNonlinear{{0,11,13,17,21,27,34,42,53,60,67,76,85,95,107,120,134,151,169,190,213,239,268,301,337,378,425,476,535,600,673,755,847,897,950,1007,1066,1130,1197,1268,1343,1422,1506,1596,1690,1790,1896,2009,2128,2254,2388,2529,2679,2838,3006,3184,3372,3572,3784,4008,4246,4497,4764,5046,5345,5501,5662,5827,5997,6172,6353,6538,6729,6925,7128,7336,7550,7771,7997,8231,8471,8719,8973,9235,9505,9782,10068,10362,10665,10976,11297,11627,11966,12315,12675,13045,13426,13818,14222,14637,15064,15504,15957,16423,16902,17396,17904,18427,18965,19519,20089,20675,21279,21900,22540,23198,23875,24572,25290,26029,26789,27571,28376,29204,30057,30935,31838,32767}};
inline constexpr std::array<std::uint16_t,48> kDbWords{{128,143,161,181,203,228,256,287,323,362,406,456,513,575,646,724,813,912,1026,1151,1292,1449,1626,1825,2053,2303,2584,2899,3253,3650,4106,4606,5168,5799,6507,7301,8212,9213,10337,11599,13014,14602,16424,18427,20675,23198,26029,29205}};
inline constexpr std::uint32_t nonlinear_raw(unsigned raw) noexcept {
    return std::uint32_t(kNonlinear[raw<=127?raw:127])<<8;
}
// Deterministic nearest candidate; no claim of original raw-state retention.
inline constexpr unsigned display_to_raw(unsigned display) noexcept {
    if(display>=99)return 127;
    unsigned best=0, distance=128;
    for(unsigned raw=0;raw<128;++raw){
        if((100*raw+36)/128!=display)continue;
        const unsigned target=display*127, candidate=raw*99;
        const unsigned d=target>candidate?target-candidate:candidate-target;
        if(d<distance){best=raw;distance=d;}
    }
    return best;
}
inline constexpr std::uint32_t nonlinear(unsigned display) noexcept {
    return nonlinear_raw(display_to_raw(display));
}
inline constexpr std::uint32_t threshold(int db) noexcept {
    if(db<=-96)return kDbWords[0];
    if(db>=0)return 0x7fffffu; // preview saturation; native endpoint unknown
    const unsigned n=unsigned(db+96);
    return std::uint32_t(kDbWords[n%48])<<(8*(n/48));
}
// Observed signed gain range -48..+13 dB; extrapolation is provisional.
// Bound to positive 24-bit range; callers must enforce control-specific legal domain.
inline constexpr std::uint32_t gain(int db) noexcept {
    if(db<=-48)return kDbWords[0];
    if(db>=48)return 0x7fffffu;
    const unsigned n=unsigned(db+48);
    return std::uint32_t(kDbWords[n%48])<<(8*(n/48));
}
static_assert(threshold(-96)==128 && threshold(-72)==2053 && threshold(-1)==7476480);
static_assert(gain(0)==32768 && gain(6)==65536);
static_assert(nonlinear_raw(0)==0 && nonlinear_raw(127)==0x7fff00);
} // namespace trollfx::es5510::shared_level

// ROM-10 V0.4 listening candidate. Derived from fa99a70 numeric evidence.
// Full-domain quantization/clamps and DDL steady-state mapping are PROVISIONAL.
// No factory instructions or new audio algorithm are substituted.
#pragma once
#include "trollfx/es5510_factory_registry.hpp"
#include <algorithm>
#include <cstdint>
#include <cstddef>
namespace trollfx::es5510::rom10 {
using Write = ParameterPoint::RegisterWrite;
// Nearest 7-bit code matches decay anchors 24->31 and 25->32.
inline constexpr int decay_raw(int display) noexcept { return (display*127+49)/99; }
// Away-from-zero quantization matches LF anchors +5->7 and +6->8.
// Bound the combined raw state to the nonnegative 7-bit decay domain.
inline constexpr int lf_raw(int display, int decay) noexcept {
    const int magnitude = ((display < 0 ? -display : display)*127+98)/99;
    return std::clamp(display < 0 ? -magnitude : magnitude, -decay, 127-decay);
}
inline bool encode_decay_pair(std::int32_t decay, std::int32_t lf,
        Write* out, std::size_t capacity, std::size_t& written) noexcept {
    written=0;
    if (!out || capacity<5 || decay<0 || decay>99 || lf<-99 || lf>99) return false;
    const int raw=decay_raw(decay), lfd=lf_raw(lf,raw);
    // HALL-family clamp is provisional for ROM-10; quadratic math matches
    // both captured ROM-10 anchors, and the five destinations are ROM-10-specific.
    const int c=std::clamp(raw,12,76);
    const std::uint32_t positive=static_cast<std::uint32_t>(c)<<16;
    const std::int32_t q=(0x3fffffff-c*c*65536)/128;
    out[0]={0x6e,static_cast<std::uint32_t>(raw)<<16};
    out[1]={0x6c,(static_cast<std::uint32_t>(lfd)&0xffu)<<16 | static_cast<std::uint32_t>(raw)};
    out[2]={0x71,positive};
    out[3]={0x72,(0u-positive)&0xffffffu};
    out[4]={0x73,static_cast<std::uint32_t>(q)};
    written=5;
    return true;
}
inline bool encode_lf_pair(std::int32_t lf,std::int32_t decay,
        Write* out,std::size_t capacity,std::size_t& written) noexcept {
    return encode_decay_pair(decay,lf,out,capacity,written);
}
// GPR 06 is the proven regeneration multiplier. The default converges to
// -0x200000; the first 25->26 step is consistent with a 1/8 ramp toward
// -0x210000. Direct steady-state writes are a bounded audition approximation;
// the firmware smoothing cadence/recurrence is not implemented in this build.
inline bool encode_ddl_feedback_target(std::int32_t value,Write* out,
        std::size_t capacity,std::size_t& written) noexcept {
    written=0;
    if (!out || capacity<1 || value<0 || value>99) return false;
    const auto raw=static_cast<std::uint32_t>((value*127+49)/99);
    out[0]={0x06,(0u-(raw<<16))&0xffffffu};
    written=1;
    return true;
}
}

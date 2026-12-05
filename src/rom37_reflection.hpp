// SPDX-License-Identifier: GPL-3.0-only
// Experimental ROM37 compatibility only, evidence e0f78659.
// Reflect the signed output excursion; never modify the accumulator.
#pragma once
#include <cstdint>
namespace trollfx::es5510::rom37_reflection {
constexpr std::int64_t lo=-8388608, hi=8388607;
constexpr std::int64_t signed_output(std::int64_t acc) noexcept {
    constexpr std::int64_t scale=16777216;
    return acc/scale-((acc<0 && acc%scale!=0)?1:0);
}
constexpr std::int32_t reflect(std::int64_t x) noexcept {
    // One reflection followed by a bound, matching published experiment.
    const auto y=x<lo?lo+(lo-x):x>hi?hi-(x-hi):x;
    return static_cast<std::int32_t>(y<lo?lo:y>hi?hi:y);
}
constexpr std::uint32_t encode(std::int64_t acc) noexcept {
    return static_cast<std::uint32_t>(reflect(signed_output(acc)))&0xffffffu;
}
static_assert(reflect(-8828402)==-7948814);
static_assert(reflect(-10033752)==-6743464);
static_assert(reflect(-10074690)==-6702526);
static_assert(reflect(-8388360)==-8388360);
static_assert(reflect(lo-1)==lo+1 && reflect(hi+1)==hi-1);
static_assert(signed_output(-1)==-1 && signed_output(-16777217)==-2);
static_assert(encode(-8828402LL*16777216)==(static_cast<std::uint32_t>(-7948814)&0xffffffu));
}

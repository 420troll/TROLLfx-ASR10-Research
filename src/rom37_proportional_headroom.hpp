// ROM37-only compatibility experiment; not established silicon behavior.
#pragma once
#include <cstdint>
namespace trollfx::rom37_headroom {
constexpr std::int64_t limit=0x7f0000; // one raw panel step below unity
// Scale the affine modulation result, not its saturated output.
// Quotient/remainder avoids overflow of a 48-bit result times a 24-bit factor.
constexpr std::int64_t normalize(std::int64_t result,std::int32_t center,
                                 std::int32_t width) noexcept {
    if(center>=0||width<0)return result;
    const auto extent=-std::int64_t(center)+width;
    if(extent<=limit)return result;
    return (result/extent)*limit + ((result%extent)*limit)/extent;
}
static_assert(normalize(-123,0x150000,0x7f0000)==-123);
static_assert(normalize(-123,-0x1b0000,0x400000)==-123);
static_assert(normalize(-0x800000000000LL,-0x1b0000,0x650000)>-0x800000000000LL);
}

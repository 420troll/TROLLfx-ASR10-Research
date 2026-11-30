// Provisional ROM-10 full-range mix mappings for listening tests.
// Exact OS 3.53 handler table arithmetic is not yet recovered. Captured
// adjacent anchors are preserved; unmeasured values use bounded linear
// interpolation over a monotonic full-range curve. Do not label exact.
#pragma once

#include "trollfx/es5510_factory_registry.hpp"

#include <array>
#include <cstdint>

namespace trollfx::es5510::rom10 {

enum class MixControl : std::uint8_t { Bus1ReverbAfterChorus, Bus2Reverb, Bus3Delay, Chorus };

struct MixCurve {
    std::uint8_t first_gpr;
    std::uint8_t second_gpr;
    std::uint32_t anchor_index;
    std::uint32_t table_at_0;
    std::uint32_t table_at_50;
    std::uint32_t table_at_52;
    std::uint32_t table_at_198;
    std::uint32_t table_at_202;
    std::uint32_t table_at_204;
    std::uint32_t table_at_254;
};

inline constexpr std::array<MixCurve, 4> kMixCurves{{
    {0x7c, 0x7d, 50, 0x000000, 0x350000, 0x370000, 0x7fff00, 0x7fff00, 0x7fff00, 0x7fff00},
    {0x7a, 0x7b, 50, 0x000000, 0x350000, 0x370000, 0x7fff00, 0x7fff00, 0x7fff00, 0x7fff00},
    {0x00, 0x05, 50, 0x000000, 0x315900, 0x32ce00, 0x757b00, 0x761a00, 0x761a00, 0x7fff00},
    {0x76, 0x77, 100, 0x000000, 0x5b1100, 0x5c2c00, 0x58d000, 0x59f200, 0x59f200, 0x7fff00}
}};

inline constexpr std::uint32_t interpolate(std::uint32_t x, std::uint32_t x0,
        std::uint32_t y0, std::uint32_t x1, std::uint32_t y1) noexcept {
    if (x1 == x0) return y1;
    const std::int64_t dy = static_cast<std::int64_t>(y1) - y0;
    const std::int64_t dx = static_cast<std::int64_t>(x) - x0;
    const std::int64_t span = static_cast<std::int64_t>(x1) - x0;
    const std::int64_t value = static_cast<std::int64_t>(y0) + (dy * dx + (dy >= 0 ? span / 2 : -span / 2)) / span;
    return static_cast<std::uint32_t>(value < 0 ? 0 : value > 0x7fff00 ? 0x7fff00 : value);
}

inline std::uint32_t table_value(const MixCurve& c, std::uint32_t index) noexcept {
    const std::array<std::uint32_t, 6> x{{0, c.anchor_index, c.anchor_index + 2,
        252 - c.anchor_index, 254 - c.anchor_index, 254}};
    const std::array<std::uint32_t, 6> y{{c.table_at_0, c.table_at_50, c.table_at_52,
        c.table_at_198, c.table_at_202, c.table_at_254}};
    for (std::size_t i = 1; i < x.size(); ++i)
        if (index <= x[i]) return interpolate(index, x[i - 1], y[i - 1], x[i], y[i]);
    return y.back();
}

inline std::uint32_t coefficient(const MixCurve& curve, bool second, std::int32_t value) noexcept {
    const auto v = static_cast<std::uint32_t>(value < 0 ? 0 : value > 99 ? 99 : value);
    return table_value(curve, second ? 254u - 2u * v : 2u * v);
}

inline bool encode(MixControl control, std::int32_t value,
                   ParameterPoint::RegisterWrite (&writes)[2]) noexcept {
    if (value < 0 || value > 99) return false;
    const auto& curve = kMixCurves[static_cast<std::size_t>(control)];
    writes[0] = {curve.first_gpr, coefficient(curve, false, value)};
    writes[1] = {curve.second_gpr, coefficient(curve, true, value)};
    return true;
}

} // namespace trollfx::es5510::rom10

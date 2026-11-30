// OS 3.53 ROM-10 DDL TIME L/R mapping recovered from selector 0x07 at FFF979CC.
#pragma once

#include "trollfx/es5510_factory_registry.hpp"

#include <array>
#include <cstdint>
#include <cstddef>

namespace trollfx::es5510::rom10 {

enum class DelayTimeChannel : std::uint8_t { Left, Right };

struct DelayTimeHandler {
    std::uint8_t destination_gpr;
    std::uint16_t addend;
};

// The handler reads milliseconds directly from (A6), multiplies by 30, adds
// the operation-stream word and one, then shifts left eight bits. ROM-10 has
// no lookup-table read here; both operation records use addend 0x4EDC.
inline constexpr std::array<DelayTimeHandler, 2> kDelayTimeHandlers{{
    {0x1a, 0x4edc},
    {0x1b, 0x4edc}
}};

inline constexpr std::uint32_t delay_time_value24(
        std::uint16_t milliseconds, std::uint16_t addend) noexcept {
    const std::uint32_t scaled = static_cast<std::uint32_t>(milliseconds) * 30u;
    const std::uint32_t word_result = scaled + addend + 1u;
    return (word_result << 8) & 0x00ffffffu;
}

inline bool encode(DelayTimeChannel channel, std::int32_t milliseconds,
                   ParameterPoint::RegisterWrite& write) noexcept {
    if (milliseconds < 0 || milliseconds > 1500) return false;
    const auto& handler = kDelayTimeHandlers[static_cast<std::size_t>(channel)];
    write = {handler.destination_gpr,
             delay_time_value24(static_cast<std::uint16_t>(milliseconds), handler.addend)};
    return true;
}

} // namespace trollfx::es5510::rom10

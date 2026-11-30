// OS 3.53 ROM-10 DDL feedback coefficient pair recovered from FFF97A0A.
#pragma once

#include "trollfx/es5510_factory_registry.hpp"

#include <array>
#include <cstdint>

namespace trollfx::es5510::rom10 {

// FFF97A0A's live operation record at A2 contains bytes 0x60, 0x00. They are
// consumed by the OS table-update helper, not direct DSP GPR write events.
inline constexpr std::array<std::uint8_t, 2> kDdlFeedbackOperationIndices{{0x60, 0x00}};

struct DdlFeedbackCoefficientUpdate {
    std::uint8_t operation_index = 0;
    std::uint32_t value24 = 0;
};

inline bool encode_ddl_feedback(
        std::int32_t raw,
        std::array<DdlFeedbackCoefficientUpdate, 2>& writes) noexcept {
    if (raw < 0 || raw > 99) return false;

    const std::uint32_t first = static_cast<std::uint32_t>(raw) << 16;
    const std::uint32_t complementary = 0x007fffffu - first;
    writes = {{{kDdlFeedbackOperationIndices[0], first},
               {kDdlFeedbackOperationIndices[1], complementary}}};
    return true;
}

} // namespace trollfx::es5510::rom10

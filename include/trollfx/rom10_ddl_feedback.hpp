// OS 3.53 ROM-10 DDL feedback coefficient pair recovered from FFF97A0A.
#pragma once

#include "trollfx/es5510_factory_registry.hpp"

#include <array>
#include <cstdint>

namespace trollfx::es5510::rom10 {

// The operation stream supplies the two destination GPRs. Keep them in the
// order consumed by the handler; their identities are not inferred here.
inline bool encode_ddl_feedback(
        std::int32_t raw,
        std::uint8_t first_gpr,
        std::uint8_t complementary_gpr,
        std::array<ParameterPoint::RegisterWrite, 2>& writes) noexcept {
    if (raw < 0 || raw > 99) return false;

    const std::uint32_t first = static_cast<std::uint32_t>(raw) << 16;
    const std::uint32_t complementary = 0x007fffffu - first;
    writes = {{{first_gpr, first}, {complementary_gpr, complementary}}};
    return true;
}

} // namespace trollfx::es5510::rom10

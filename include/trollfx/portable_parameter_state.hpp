// Portable, framework-independent host parameter state serialization.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace trollfx::es5510 {

struct PortableParameterValue {
    std::string id;       // Stable effect-definition parameter ID.
    double value = 0.0;   // Plain value in the units declared by the definition.
};

struct PortableEffectState {
    std::uint8_t factory_slot = 0;
    std::uint8_t variation = 0;
    std::string program_sha256;
    std::vector<PortableParameterValue> parameters;
};

// Deterministic little-endian format: magic[8], version:u16, slot:u8,
// variation:u8, program SHA-256[32], count:u16, then repeated ID length:u8,
// ID bytes and an IEEE-754 binary64 value. Calls belong on a host/control
// thread; these routines allocate and never participate in audio processing.
inline bool serialize_portable_effect_state(const PortableEffectState& state,
                                             std::vector<std::uint8_t>& output) {
    if (!std::numeric_limits<double>::is_iec559 || state.factory_slot < 1 ||
        state.factory_slot > 50 || state.parameters.size() > 128 ||
        state.program_sha256.size() != 64) return false;
    auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    std::vector<std::uint8_t> bytes{'T','F','X','S','T','A','T','E', 1,0,
        state.factory_slot, state.variation};
    bytes.reserve(46 + state.parameters.size() * 16);
    for (std::size_t i = 0; i < 64; i += 2) {
        const int hi = hex(state.program_sha256[i]), lo = hex(state.program_sha256[i + 1]);
        if (hi < 0 || lo < 0) return false;
        bytes.push_back(static_cast<std::uint8_t>((hi << 4) | lo));
    }
    const auto count = static_cast<std::uint16_t>(state.parameters.size());
    bytes.push_back(static_cast<std::uint8_t>(count));
    bytes.push_back(static_cast<std::uint8_t>(count >> 8));
    for (std::size_t i = 0; i < state.parameters.size(); ++i) {
        const auto& parameter = state.parameters[i];
        if (parameter.id.empty() || parameter.id.size() > 63 || !std::isfinite(parameter.value)) return false;
        for (char c : parameter.id)
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
        for (std::size_t j = 0; j < i; ++j)
            if (state.parameters[j].id == parameter.id) return false;
        bytes.push_back(static_cast<std::uint8_t>(parameter.id.size()));
        bytes.insert(bytes.end(), parameter.id.begin(), parameter.id.end());
        std::uint64_t bits = 0;
        std::memcpy(&bits, &parameter.value, sizeof bits);
        for (unsigned shift = 0; shift < 64; shift += 8)
            bytes.push_back(static_cast<std::uint8_t>(bits >> shift));
    }
    output = std::move(bytes);
    return true;
}

inline bool deserialize_portable_effect_state(const std::uint8_t* bytes, std::size_t size,
                                               PortableEffectState& output) {
    if (!bytes || size < 46 || !std::numeric_limits<double>::is_iec559) return false;
    static constexpr std::uint8_t magic[8] = {'T','F','X','S','T','A','T','E'};
    if (std::memcmp(bytes, magic, sizeof magic) != 0 || bytes[8] != 1 || bytes[9] != 0 ||
        bytes[10] < 1 || bytes[10] > 50) return false;
    auto hexchar = [](std::uint8_t nibble) -> char { return "0123456789abcdef"[nibble & 15]; };
    PortableEffectState parsed;
    parsed.factory_slot = bytes[10];
    parsed.variation = bytes[11];
    parsed.program_sha256.reserve(64);
    for (std::size_t i = 12; i < 44; ++i) {
        parsed.program_sha256.push_back(hexchar(bytes[i] >> 4));
        parsed.program_sha256.push_back(hexchar(bytes[i]));
    }
    const std::size_t count = std::size_t(bytes[44]) | (std::size_t(bytes[45]) << 8);
    if (count > 128) return false;
    parsed.parameters.reserve(count);
    std::size_t offset = 46;
    for (std::size_t i = 0; i < count; ++i) {
        if (offset >= size) return false;
        const std::size_t id_length = bytes[offset++];
        if (!id_length || id_length > 63 || size - offset < id_length + 8) return false;
        PortableParameterValue parameter;
        parameter.id.assign(reinterpret_cast<const char*>(bytes + offset), id_length);
        offset += id_length;
        for (char c : parameter.id)
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
        for (const auto& existing : parsed.parameters)
            if (existing.id == parameter.id) return false;
        std::uint64_t bits = 0;
        for (unsigned shift = 0; shift < 64; shift += 8)
            bits |= std::uint64_t(bytes[offset++]) << shift;
        std::memcpy(&parameter.value, &bits, sizeof bits);
        if (!std::isfinite(parameter.value)) return false;
        parsed.parameters.push_back(std::move(parameter));
    }
    if (offset != size) return false;
    output = std::move(parsed);
    return true;
}

} // namespace trollfx::es5510

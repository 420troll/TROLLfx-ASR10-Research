// Compact production adapters for the recovered ROM-10 coefficient handlers.
#pragma once

#include "trollfx/factory_program_controller.hpp"
#include "trollfx/es5510_hall_v02_maps.hpp"
#include "trollfx/rom10_chorus_feedback.hpp"
#include "trollfx/rom10_delay_time.hpp"
#include "trollfx/rom10_mix_coefficients.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace trollfx::es5510::rom10 {

using MappedEncoder = FactoryMappedParameter::Encoder;

template <MixControl Control>
inline bool encode_mix_parameter(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    written = 0;
    if (!out || capacity < 2) return false;
    ParameterPoint::RegisterWrite pair[2]{};
    if (!encode(Control, value, pair)) return false;
    out[0] = pair[0];
    out[1] = pair[1];
    written = 2;
    return true;
}

inline bool encode_bus1_reverb_after_chorus(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    return encode_mix_parameter<MixControl::Bus1ReverbAfterChorus>(value, out, capacity, written);
}
inline bool encode_bus2_reverb_mix(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    return encode_mix_parameter<MixControl::Bus2Reverb>(value, out, capacity, written);
}
inline bool encode_bus3_ddl_mix(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    return encode_mix_parameter<MixControl::Bus3Delay>(value, out, capacity, written);
}
inline bool encode_chorus_mix(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    return encode_mix_parameter<MixControl::Chorus>(value, out, capacity, written);
}

inline bool encode_chorus_feedback_transition(std::int32_t value, std::int32_t previous,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    return encode_chorus_feedback(value, previous, out, capacity, written);
}

inline bool encode_hi_freq_damping(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    written = 0;
    if (value < 0 || value > 99 || !out || capacity < 2) return false;
    const auto first = static_cast<std::uint32_t>(value) << 16;
    out[0] = {0x01, first};
    out[1] = {0x02, 0x007fffffu - first};
    written = 2;
    return true;
}

inline bool encode_chorus_rate(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    written = 0;
    if (value < 0 || value > 99 || !out || capacity < 1) return false;
    const auto product = static_cast<std::uint32_t>(value + 8) * 0x07f7u;
    out[0] = {0x90, product >> 5};
    written = 1;
    return true;
}

inline bool encode_reverb_detune_amount(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    written = 0;
    if (value < 0 || value > 99 || !out || capacity < 1) return false;
    out[0] = {0x6d, static_cast<std::uint32_t>(value + 4) * 0x80u};
    written = 1;
    return true;
}

inline bool encode_chorus_amount(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    written = 0;
    if (value < 0 || value > 99 || !out || capacity < 1) return false;
    out[0] = {0x8d, static_cast<std::uint32_t>(value + 8) * 0x80u};
    written = 1;
    return true;
}

inline bool encode_reverb_detune_rate(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    written = 0;
    if (value < 0 || value > 99 || !out || capacity < 1) return false;
    out[0] = {0x6a, hall_v02_maps::kDetuneRateUp[static_cast<std::size_t>(value)]};
    written = 1;
    return true;
}

template <DelayTimeChannel Channel>
inline bool encode_delay_time_parameter(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    written = 0;
    if (!out || capacity < 1) return false;
    ParameterPoint::RegisterWrite write{};
    if (!encode(Channel, value, write)) return false;
    out[0] = write;
    written = 1;
    return true;
}

inline bool encode_ddl_time_l(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    return encode_delay_time_parameter<DelayTimeChannel::Left>(value, out, capacity, written);
}
inline bool encode_ddl_time_r(std::int32_t value,
        ParameterPoint::RegisterWrite* out, std::size_t capacity,
        std::size_t& written) noexcept {
    return encode_delay_time_parameter<DelayTimeChannel::Right>(value, out, capacity, written);
}

} // namespace trollfx::es5510::rom10

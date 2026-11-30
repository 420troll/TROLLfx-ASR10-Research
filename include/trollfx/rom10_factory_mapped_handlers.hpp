// Compact production adapters for the recovered ROM-10 coefficient handlers.
#pragma once

#include "trollfx/factory_program_controller.hpp"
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

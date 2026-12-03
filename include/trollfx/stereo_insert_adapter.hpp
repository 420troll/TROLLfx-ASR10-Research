// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace trollfx::es5510 {

// Allocation-free stereo host/DSP adapter shared by standalone effect targets.
// The fixed latency ring aligns the dry branch with the factory-rate wet path;
// it intentionally preserves the existing linear-resampler/tail behavior.
template <class Runtime, std::size_t Chunk = 256, std::size_t Delay = 64>
inline void process_stereo_insert(Runtime& runtime, bool ready, double host_rate_hz,
                                  std::uint32_t latency_frames, float wet,
                                  const float* const* inputs, float* const* outputs,
                                  std::size_t frames,
                                  std::array<std::array<float, Delay>, 2>& dry_delay,
                                  std::size_t& dry_position) noexcept {
    if (!outputs || !outputs[0] || !outputs[1]) return;
    for (std::size_t base = 0; base < frames; base += Chunk) {
        const auto count = std::min(Chunk, frames - base);
        std::array<float, Chunk * 2> input{};
        std::array<float, Chunk * 2> effected{};
        for (std::size_t i = 0; i < count; ++i) {
            const float l = inputs && inputs[0] ? inputs[0][base + i] : 0.0f;
            const float r = inputs && inputs[1] ? inputs[1][base + i] : 0.0f;
            input[2 * i] = std::isfinite(l) ? l : 0.0f;
            input[2 * i + 1] = std::isfinite(r) ? r : 0.0f;
        }
        const bool rendered = ready && runtime.processStereo(input.data(), effected.data(), count,
                                                               host_rate_hz);
        for (std::size_t i = 0; i < count; ++i) {
            const auto read = (dry_position + Delay - latency_frames) % Delay;
            const float dl = latency_frames ? dry_delay[0][read] : input[2 * i];
            const float dr = latency_frames ? dry_delay[1][read] : input[2 * i + 1];
            dry_delay[0][dry_position] = input[2 * i];
            dry_delay[1][dry_position] = input[2 * i + 1];
            dry_position = (dry_position + 1) % Delay;
            const float ol = rendered ? dl * (1.0f - wet) + effected[2 * i] * wet : 0.0f;
            const float orr = rendered ? dr * (1.0f - wet) + effected[2 * i + 1] * wet : 0.0f;
            outputs[0][base + i] = std::isfinite(ol) ? ol : 0.0f;
            outputs[1][base + i] = std::isfinite(orr) ? orr : 0.0f;
        }
    }
}

template <class Runtime, std::size_t Chunk = 256, std::size_t Delay = 64>
inline void process_stereo_insert_buses(Runtime& runtime, bool ready, double host_rate_hz,
        std::uint32_t latency_frames, float wet, const float* const* inputs,
        float* const* outputs, std::size_t frames,
        const std::uint8_t* serial_ports, std::size_t bus_count,
        const float* send_levels, const bool* solos,
        std::array<std::array<float, Delay>, 2>& dry_delay,
        std::size_t& dry_position, bool factory_sum_only = false) noexcept {
    if (!outputs || !outputs[0] || !outputs[1] || !serial_ports || !send_levels ||
        !solos || bus_count == 0 || bus_count > 4) return;
    bool any_solo = false;
    for (std::size_t b = 0; b < bus_count; ++b) any_solo = any_solo || solos[b];
    for (std::size_t base = 0; base < frames; base += Chunk) {
        const auto count = std::min(Chunk, frames - base);
        std::array<float, Chunk * 8> bus_input{};
        std::array<float, Chunk * 2> effected{};
        std::array<float, Chunk * 2> dry_input{};
        for (std::size_t i = 0; i < count; ++i) {
            const float l0 = inputs && inputs[0] ? inputs[0][base + i] : 0.0f;
            const float r0 = inputs && inputs[1] ? inputs[1][base + i] : 0.0f;
            const float l = std::isfinite(l0) ? l0 : 0.0f;
            const float r = std::isfinite(r0) ? r0 : 0.0f;
            dry_input[2 * i] = l;
            dry_input[2 * i + 1] = r;
            for (std::size_t b = 0; b < bus_count; ++b) {
                const float gain = (any_solo && !solos[b]) ? 0.0f
                    : std::clamp(send_levels[b], 0.0f, 1.0f);
                bus_input[i * bus_count * 2 + b * 2] = l * gain;
                bus_input[i * bus_count * 2 + b * 2 + 1] = r * gain;
            }
        }
        const bool rendered = ready && runtime.processStereoBuses(
            bus_input.data(), serial_ports, bus_count, effected.data(), count, host_rate_hz);
        if (factory_sum_only) {
            // Factory DSP output already includes its native dry/processed sum.
            // No extra host dry path, crossfade, or normalization.
            for (std::size_t i = 0; i < count; ++i) {
                const float l = rendered ? effected[2 * i] : 0.0f;
                const float r = rendered ? effected[2 * i + 1] : 0.0f;
                outputs[0][base + i] = std::isfinite(l) ? l : 0.0f;
                outputs[1][base + i] = std::isfinite(r) ? r : 0.0f;
            }
            continue;
        }
        for (std::size_t i = 0; i < count; ++i) {
            const auto read = (dry_position + Delay - latency_frames) % Delay;
            const float dl = latency_frames ? dry_delay[0][read] : dry_input[2 * i];
            const float dr = latency_frames ? dry_delay[1][read] : dry_input[2 * i + 1];
            dry_delay[0][dry_position] = dry_input[2 * i];
            dry_delay[1][dry_position] = dry_input[2 * i + 1];
            dry_position = (dry_position + 1) % Delay;
            const float ol = rendered ? dl * (1.0f - wet) + effected[2 * i] * wet : 0.0f;
            const float orr = rendered ? dr * (1.0f - wet) + effected[2 * i + 1] * wet : 0.0f;
            outputs[0][base + i] = std::isfinite(ol) ? ol : 0.0f;
            outputs[1][base + i] = std::isfinite(orr) ? orr : 0.0f;
        }
    }
}

} // namespace trollfx::es5510

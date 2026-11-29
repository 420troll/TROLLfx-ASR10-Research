// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ASR1044ReverbPackageProvider.h"
#include "trollfx/es5510_factory_runtime.hpp"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
class ASR1044ReverbBackend final {
public:
    bool prepare(double host_rate_hz) noexcept;
    void set_mix(float wet_percent) noexcept;
    bool set_register_group(const trollfx::es5510::ParameterPoint::RegisterWrite* writes,
                            std::size_t count) noexcept;
    trollfx::es5510::RuntimeStatus runtime_status() const noexcept;
    void process(const float* const* inputs, float* const* outputs, std::size_t frames) noexcept;
private:
    static constexpr std::size_t kChunk = 256;
    const ASR1044ReverbPackageProvider* provider_ = &ASR1044ReverbPackageProvider::instance();
    trollfx::es5510::FactoryRuntime runtime_;
    std::atomic<bool> ready_{false};
    std::atomic<float> wet_{0.35f};
    double host_rate_hz_ = 48000.0;
    std::uint32_t latency_frames_ = 2;
    std::array<std::array<float,64>,2> dry_delay_{};
    std::size_t dry_position_ = 0;
};

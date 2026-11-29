// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "ASR10HallPackageProvider.h"
#include "trollfx/es5510_factory_runtime.hpp"
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

class ASR10HallBackend final {
public:
    enum class Status : std::uint8_t { Uninitialized, Ready, Failed };

    explicit ASR10HallBackend(const ASR10HallPackageProvider* provider) noexcept
        : provider_(provider) {}

    bool prepare(double host_rate_hz) noexcept;
    void set_mix(float wet_percent) noexcept;
    bool set_register_group(const trollfx::es5510::ParameterPoint::RegisterWrite* writes,
                            std::size_t count) noexcept;
    bool set_decay_display(int display) noexcept;
    bool restore_decay_raw(std::uint8_t raw) noexcept;
    trollfx::es5510::RuntimeStatus runtime_status() const noexcept;
    Status status() const noexcept { return status_.load(std::memory_order_acquire); }

    void process(const float* const* inputs, float* const* outputs,
                 std::size_t frames) noexcept;

private:
    static constexpr std::size_t kChunk = 256;
    const ASR10HallPackageProvider* provider_;
    trollfx::es5510::FactoryRuntime runtime_;
    std::atomic<Status> status_{Status::Uninitialized};
    std::atomic<float> wet_{0.35f};
    double host_rate_hz_ = 48000.0;
    std::uint32_t latency_frames_ = 2;
    std::array<std::array<float, 64>, 2> dry_delay_{};
    std::size_t dry_position_ = 0;
};

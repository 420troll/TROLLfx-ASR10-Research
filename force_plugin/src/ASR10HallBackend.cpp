// SPDX-License-Identifier: GPL-3.0-only
#include "ASR10HallBackend.h"
#include <algorithm>
#include <cmath>

bool ASR10HallBackend::prepare(double host_rate_hz) noexcept {
    if (!provider_ || !std::isfinite(host_rate_hz) || host_rate_hz < 8000.0 || host_rate_hz > 192000.0) {
        status_.store(Status::Failed, std::memory_order_release);
        return false;
    }
    const auto* package = provider_->hall_package();
    if (!package || !runtime_.loadEffect(*package, trollfx::es5510::RateMode::Experimental48000)) {
        status_.store(Status::Failed, std::memory_order_release);
        return false;
    }
    host_rate_hz_ = host_rate_hz;
    latency_frames_ = static_cast<std::uint32_t>(std::ceil(host_rate_hz_ / 48000.0) + 1.0);
    if (latency_frames_ >= dry_delay_[0].size()) {
        status_.store(Status::Failed, std::memory_order_release);
        return false;
    }
    for (auto& channel : dry_delay_) channel.fill(0.0f);
    dry_position_ = 0;
    status_.store(Status::Ready, std::memory_order_release);
    return true;
}

void ASR10HallBackend::set_mix(float wet_percent) noexcept {
    wet_.store(std::clamp(std::isfinite(wet_percent) ? wet_percent / 100.0f : 0.0f,
                         0.0f, 1.0f), std::memory_order_relaxed);
}

bool ASR10HallBackend::set_register_group(
        const trollfx::es5510::ParameterPoint::RegisterWrite* writes,
        std::size_t count) noexcept {
    if (status() != Status::Ready || !writes || count == 0) return false;
    const auto frame = runtime_.getStatus().processed_dsp_frames;
    return runtime_.setRegisterGroup(writes, count, frame);
}

bool ASR10HallBackend::set_decay_display(int display) noexcept {
    if (status() != Status::Ready) return false;
    const auto current = runtime_.getStatus();
    if (!current.hall_decay_step_available || current.parameter_writes_pending != 0) return false;
    return runtime_.setHallDecayDisplayValue(display, current.processed_dsp_frames);
}

bool ASR10HallBackend::restore_decay_raw(std::uint8_t raw) noexcept {
    if (status() != Status::Ready || raw > 127) return false;
    const auto current = runtime_.getStatus();
    if (!current.hall_decay_step_available || current.parameter_writes_pending != 0) return false;
    return runtime_.setHallDecayRawCode(raw, current.processed_dsp_frames);
}

trollfx::es5510::RuntimeStatus ASR10HallBackend::runtime_status() const noexcept {
    return runtime_.getStatus();
}

void ASR10HallBackend::process(const float* const* inputs, float* const* outputs,
                               std::size_t frames) noexcept {
    if (!outputs || !outputs[0] || !outputs[1]) return;
    const bool ready = status() == Status::Ready;
    const float mix = wet_.load(std::memory_order_relaxed);
    for (std::size_t base = 0; base < frames; base += kChunk) {
        const auto count = std::min(kChunk, frames - base);
        std::array<float, kChunk * 2> input{};
        std::array<float, kChunk * 2> effected{};
        for (std::size_t i = 0; i < count; ++i) {
            const float left = inputs && inputs[0] ? inputs[0][base + i] : 0.0f;
            const float right = inputs && inputs[1] ? inputs[1][base + i] : 0.0f;
            input[2 * i] = std::isfinite(left) ? left : 0.0f;
            input[2 * i + 1] = std::isfinite(right) ? right : 0.0f;
        }
        const bool rendered = ready && runtime_.processStereo(input.data(), effected.data(), count,
                                                               host_rate_hz_);
        for (std::size_t i = 0; i < count; ++i) {
            const auto read = (dry_position_ + dry_delay_[0].size() - latency_frames_) % dry_delay_[0].size();
            const float dry_left = latency_frames_ ? dry_delay_[0][read] : input[2 * i];
            const float dry_right = latency_frames_ ? dry_delay_[1][read] : input[2 * i + 1];
            dry_delay_[0][dry_position_] = input[2 * i];
            dry_delay_[1][dry_position_] = input[2 * i + 1];
            dry_position_ = (dry_position_ + 1) % dry_delay_[0].size();
            const float wet_left = rendered ? effected[2 * i] : 0.0f;
            const float wet_right = rendered ? effected[2 * i + 1] : 0.0f;
            const float out_left = rendered ? dry_left * (1.0f - mix) + wet_left * mix : 0.0f;
            const float out_right = rendered ? dry_right * (1.0f - mix) + wet_right * mix : 0.0f;
            outputs[0][base + i] = std::isfinite(out_left) ? out_left : 0.0f;
            outputs[1][base + i] = std::isfinite(out_right) ? out_right : 0.0f;
        }
    }
}

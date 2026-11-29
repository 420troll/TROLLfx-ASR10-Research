// SPDX-License-Identifier: GPL-3.0-only
#include "ASR1044ReverbBackend.h"
#include <algorithm>
#include <cmath>
bool ASR1044ReverbBackend::prepare(double host_rate_hz) noexcept {
    if (!std::isfinite(host_rate_hz) || host_rate_hz < 8000.0 || host_rate_hz > 192000.0) return false;
    const auto* package = provider_->reverb_package();
    if (!package || !runtime_.loadEffect(*package, trollfx::es5510::RateMode::FactoryReference)) return false;
    host_rate_hz_ = host_rate_hz;
    latency_frames_ = static_cast<std::uint32_t>(std::ceil(host_rate_hz_ / package->descriptor.factory_reference_rate_hz) + 1.0);
    if (latency_frames_ >= dry_delay_[0].size()) return false;
    for (auto& ch : dry_delay_) ch.fill(0.0f);
    dry_position_ = 0;
    ready_.store(true, std::memory_order_release);
    return true;
}
void ASR1044ReverbBackend::set_mix(float percent) noexcept {
    wet_.store(std::clamp(std::isfinite(percent) ? percent / 100.0f : 0.0f, 0.0f, 1.0f), std::memory_order_relaxed);
}
bool ASR1044ReverbBackend::set_register_group(const trollfx::es5510::ParameterPoint::RegisterWrite* writes, std::size_t count) noexcept {
    if (!ready_.load(std::memory_order_acquire) || !writes || !count) return false;
    return runtime_.setRegisterGroup(writes, count, runtime_.getStatus().processed_dsp_frames);
}
trollfx::es5510::RuntimeStatus ASR1044ReverbBackend::runtime_status() const noexcept { return runtime_.getStatus(); }
void ASR1044ReverbBackend::process(const float* const* inputs, float* const* outputs, std::size_t frames) noexcept {
    if (!outputs || !outputs[0] || !outputs[1]) return;
    const bool ready = ready_.load(std::memory_order_acquire);
    const float mix = wet_.load(std::memory_order_relaxed);
    for (std::size_t base = 0; base < frames; base += kChunk) {
        const auto count = std::min(kChunk, frames - base);
        std::array<float,kChunk*2> input{};
        std::array<float,kChunk*2> effected{};
        for (std::size_t i=0; i<count; ++i) {
            const float l = inputs && inputs[0] ? inputs[0][base+i] : 0.0f;
            const float r = inputs && inputs[1] ? inputs[1][base+i] : 0.0f;
            input[2*i] = std::isfinite(l) ? l : 0.0f;
            input[2*i+1] = std::isfinite(r) ? r : 0.0f;
        }
        const bool rendered = ready && runtime_.processStereo(input.data(), effected.data(), count, host_rate_hz_);
        for (std::size_t i=0; i<count; ++i) {
            const auto read = (dry_position_ + dry_delay_[0].size() - latency_frames_) % dry_delay_[0].size();
            const float dl = latency_frames_ ? dry_delay_[0][read] : input[2*i];
            const float dr = latency_frames_ ? dry_delay_[1][read] : input[2*i+1];
            dry_delay_[0][dry_position_] = input[2*i]; dry_delay_[1][dry_position_] = input[2*i+1];
            dry_position_ = (dry_position_+1)%dry_delay_[0].size();
            const float ol = rendered ? dl*(1.0f-mix)+effected[2*i]*mix : 0.0f;
            const float orr = rendered ? dr*(1.0f-mix)+effected[2*i+1]*mix : 0.0f;
            outputs[0][base+i] = std::isfinite(ol) ? ol : 0.0f;
            outputs[1][base+i] = std::isfinite(orr) ? orr : 0.0f;
        }
    }
}

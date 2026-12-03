// SPDX-License-Identifier: GPL-3.0-only
#include "ASR1044ReverbBackend.h"
#include "trollfx/stereo_insert_adapter.hpp"
#include "trollfx/fx_unit_routing.hpp"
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
    return runtime_.setRegisterGroup(writes, count, runtime_.getRealtimeStatus().processed_dsp_frames);
}
trollfx::es5510::RuntimeRealtimeStatus ASR1044ReverbBackend::runtime_status() const noexcept { return runtime_.getRealtimeStatus(); }
void ASR1044ReverbBackend::process(const float* const* inputs, float* const* outputs, std::size_t frames) noexcept {
    constexpr float gains[]{1.0f,1.0f,1.0f};
    constexpr bool solos[]{false,false,false};
    const auto& ports=trollfx::es5510::fx_unit::kThreeBusPorts;
    trollfx::es5510::process_stereo_insert_buses(runtime_, ready_.load(std::memory_order_acquire),
        host_rate_hz_, latency_frames_, wet_.load(std::memory_order_relaxed), inputs, outputs,
        frames, ports.data(), ports.size(), gains, solos, dry_delay_, dry_position_);
}

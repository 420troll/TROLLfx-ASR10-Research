// SPDX-License-Identifier: GPL-3.0-only
#include "SmallPlateBackend.h"
#include "trollfx/stereo_insert_adapter.hpp"
#include <algorithm>
#include <cmath>

namespace {
const FactoryEffectIdentity kSmallPlateIdentity{
    17, "SMALL PLATE", "784a67346a1c850ee6d5e78d0168a0230149fc19b41dda81ff7ab4b69f3ec72b",
    89, 88, 29761.895, 1, {0x48, 2, 1, true}
};
}
SmallPlateBackend::SmallPlateBackend() : provider_(kSmallPlateIdentity) {}
bool SmallPlateBackend::prepare(double host_rate_hz) noexcept {
    if (!std::isfinite(host_rate_hz) || host_rate_hz < 8000.0 || host_rate_hz > 192000.0) return false;
    const auto* package = provider_.package();
    if (!package || !runtime_.loadEffect(*package, trollfx::es5510::RateMode::FactoryReference)) return false;
    host_rate_hz_ = host_rate_hz;
    latency_frames_ = static_cast<std::uint32_t>(std::ceil(host_rate_hz_ / package->descriptor.factory_reference_rate_hz) + 1.0);
    if (latency_frames_ >= dry_delay_[0].size()) return false;
    for (auto& channel : dry_delay_) channel.fill(0.0f);
    dry_position_ = 0;
    ready_.store(true, std::memory_order_release);
    return true;
}
void SmallPlateBackend::set_mix(float percent) noexcept {
    wet_.store(std::clamp(std::isfinite(percent) ? percent / 100.0f : 0.0f, 0.0f, 1.0f), std::memory_order_relaxed);
}
bool SmallPlateBackend::set_register_group(
        const trollfx::es5510::ParameterPoint::RegisterWrite* writes, std::size_t count) noexcept {
    if (!ready_.load(std::memory_order_acquire) || !writes || !count) return false;
    return runtime_.setRegisterGroup(writes, count, runtime_.getRealtimeStatus().processed_dsp_frames);
}
trollfx::es5510::RuntimeRealtimeStatus SmallPlateBackend::runtime_status() const noexcept { return runtime_.getRealtimeStatus(); }
void SmallPlateBackend::process(const float* const* inputs, float* const* outputs, std::size_t frames) noexcept {
    trollfx::es5510::process_stereo_insert(runtime_, ready_.load(std::memory_order_acquire),
        host_rate_hz_, latency_frames_, wet_.load(std::memory_order_relaxed), inputs, outputs,
        frames, dry_delay_, dry_position_);
}

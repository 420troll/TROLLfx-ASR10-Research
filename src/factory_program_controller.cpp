#include "trollfx/factory_program_controller.hpp"

#include "trollfx/stereo_insert_adapter.hpp"

#include <algorithm>
#include <cmath>

namespace trollfx::es5510 {

struct FactoryProgramController::Impl {
    FactoryRuntime runtime;
    std::atomic<bool> ready{false};
    std::atomic<float> wet{0.35f};
    double host_rate_hz = 48000.0;
    std::uint32_t latency_frames = 2;
    std::array<std::array<float, 64>, 2> dry_delay{};
    std::size_t dry_position = 0;
};

FactoryProgramController::FactoryProgramController() : impl_(new Impl) {}
FactoryProgramController::~FactoryProgramController() = default;
FactoryProgramController::FactoryProgramController(FactoryProgramController&&) noexcept = default;
FactoryProgramController& FactoryProgramController::operator=(FactoryProgramController&&) noexcept = default;

bool FactoryProgramController::prepare(const ValidatedEffectPackage& package, double host_rate_hz) {
    auto& s = *impl_;
    if (!std::isfinite(host_rate_hz) || host_rate_hz < 8000.0 || host_rate_hz > 192000.0 ||
        !s.runtime.loadEffect(package, RateMode::FactoryReference)) {
        s.ready.store(false, std::memory_order_release);
        return false;
    }
    s.host_rate_hz = host_rate_hz;
    s.latency_frames = static_cast<std::uint32_t>(
        std::ceil(host_rate_hz / package.descriptor.factory_reference_rate_hz) + 1.0);
    if (s.latency_frames >= s.dry_delay[0].size()) {
        s.ready.store(false, std::memory_order_release);
        return false;
    }
    for (auto& channel : s.dry_delay) channel.fill(0.0f);
    s.dry_position = 0;
    s.ready.store(true, std::memory_order_release);
    return true;
}

bool FactoryProgramController::prepare(
    const ValidatedEffectPackage& package,
    std::shared_ptr<const es5510_capture::State> checkpoint, double host_rate_hz) {
    auto& s = *impl_;
    if (!std::isfinite(host_rate_hz) || host_rate_hz < 8000.0 || host_rate_hz > 192000.0 ||
        !s.runtime.loadEffect(package, std::move(checkpoint), RateMode::FactoryReference)) {
        s.ready.store(false, std::memory_order_release);
        return false;
    }
    s.host_rate_hz = host_rate_hz;
    s.latency_frames = static_cast<std::uint32_t>(
        std::ceil(host_rate_hz / package.descriptor.factory_reference_rate_hz) + 1.0);
    if (s.latency_frames >= s.dry_delay[0].size()) {
        s.ready.store(false, std::memory_order_release);
        return false;
    }
    for (auto& channel : s.dry_delay) channel.fill(0.0f);
    s.dry_position = 0;
    s.ready.store(true, std::memory_order_release);
    return true;
}

bool FactoryProgramController::setParameter(std::string_view, std::int32_t) noexcept {
    return false;
}

void FactoryProgramController::setMix(float wet_percent) noexcept {
    const float wet = std::isfinite(wet_percent)
        ? std::clamp(wet_percent / 100.0f, 0.0f, 1.0f) : 0.0f;
    impl_->wet.store(wet, std::memory_order_relaxed);
}

bool FactoryProgramController::reset() noexcept {
    auto& s = *impl_;
    if (!s.ready.load(std::memory_order_acquire) || !s.runtime.reset()) return false;
    for (auto& channel : s.dry_delay) channel.fill(0.0f);
    s.dry_position = 0;
    return true;
}

void FactoryProgramController::process(const float* const* inputs, float* const* outputs,
                                       std::size_t frames) noexcept {
    auto& s = *impl_;
    process_stereo_insert(s.runtime, s.ready.load(std::memory_order_acquire),
        s.host_rate_hz, s.latency_frames, s.wet.load(std::memory_order_relaxed),
        inputs, outputs, frames, s.dry_delay, s.dry_position);
}

RuntimeRealtimeStatus FactoryProgramController::getRealtimeStatus() const noexcept {
    return impl_->runtime.getRealtimeStatus();
}

} // namespace trollfx::es5510

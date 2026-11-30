#include "trollfx/room_effect_controller.hpp"

#include "trollfx/es5510_room_v02_mappings.hpp"
#include "trollfx/stereo_insert_adapter.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <string_view>

namespace trollfx::es5510 {
namespace {
constexpr std::size_t kRoomDspParameterCount = 8;
constexpr std::array<std::int32_t, kRoomDspParameterCount> kRoomDefaults{{64, 6, 50, 9, 84, 26, 8, 1}};

room_v02::Group make_group(std::size_t index, std::int32_t value, bool increasing) noexcept {
    using namespace room_v02;
    switch (static_cast<RoomParameter>(index)) {
    case RoomParameter::DecayTime: return decay(value, increasing);
    case RoomParameter::LowFrequencyDecay: return low_freq_decay(value);
    case RoomParameter::Diffusion: return diffusion(value);
    case RoomParameter::HighFrequencyDamping: return high_freq_damping(value);
    case RoomParameter::HighFrequencyBandwidth: return high_freq_bandwidth(value);
    case RoomParameter::DetuneRate: return detune_rate(value);
    case RoomParameter::DetuneAmount: return detune_amount(value);
    case RoomParameter::PreDelay: return pre_delay(value);
    }
    return {};
}

bool valid_value(RoomParameter parameter, std::int32_t value) noexcept {
    switch (parameter) {
    case RoomParameter::DecayTime:
    case RoomParameter::Diffusion:
    case RoomParameter::HighFrequencyDamping:
    case RoomParameter::HighFrequencyBandwidth:
    case RoomParameter::DetuneRate:
    case RoomParameter::DetuneAmount:
        return value >= 0 && value <= 99;
    case RoomParameter::LowFrequencyDecay:
        return value >= -99 && value <= 99;
    case RoomParameter::PreDelay:
        return value >= 0 && value <= 500;
    }
    return false;
}
} // namespace

struct RoomEffectController::Impl {
    FactoryRuntime runtime;
    std::array<std::atomic<std::int32_t>, kRoomDspParameterCount> targets{};
    std::array<std::atomic<bool>, kRoomDspParameterCount> changed{};
    std::array<std::int32_t, kRoomDspParameterCount> applied = kRoomDefaults;
    std::atomic<bool> ready{false};
    bool pending = false;
    std::size_t active_parameter = 0;
    std::int32_t pending_value = 0;
    std::uint64_t pending_generation = 0;
    std::atomic<float> wet{0.35f};
    double host_rate_hz = 48000.0;
    std::uint32_t latency_frames = 2;
    std::array<std::array<float, 64>, 2> dry_delay{};
    std::size_t dry_position = 0;

    Impl() {
        for (std::size_t i = 0; i < kRoomDspParameterCount; ++i) {
            targets[i].store(kRoomDefaults[i], std::memory_order_relaxed);
            changed[i].store(false, std::memory_order_relaxed);
        }
    }

    void reset_control_state() noexcept {
        pending = false;
        pending_generation = 0;
        active_parameter = 0;
        applied = kRoomDefaults;
        for (std::size_t i = 0; i < kRoomDspParameterCount; ++i)
            changed[i].store(targets[i].load(std::memory_order_relaxed) != kRoomDefaults[i],
                             std::memory_order_relaxed);
    }

    void service_parameter_writes() noexcept {
        const auto status = runtime.getRealtimeStatus();
        if (pending && status.parameter_write_applied_generation >= pending_generation) {
            applied[active_parameter] = pending_value;
            pending = false;
            active_parameter = 0;
        }
        if (pending || status.parameter_writes_pending != 0) return;
        for (std::size_t i = 0; i < kRoomDspParameterCount; ++i) {
            const std::int32_t target = targets[i].load(std::memory_order_relaxed);
            const bool notified = changed[i].exchange(false, std::memory_order_acq_rel);
            if (target == applied[i]) continue;
            if (!notified && target == applied[i]) continue;
            const auto group = make_group(i, target, target > applied[i]);
            const auto frame = runtime.getRealtimeStatus().processed_dsp_frames;
            if (group.count && runtime.setRegisterGroup(group.writes.data(), group.count, frame)) {
                pending = true;
                active_parameter = i;
                pending_value = target;
                pending_generation = runtime.getRealtimeStatus().parameter_write_generation;
                break;
            }
            changed[i].store(true, std::memory_order_release);
        }
    }
};

RoomEffectController::RoomEffectController() : impl_(new Impl) {}
RoomEffectController::~RoomEffectController() = default;
RoomEffectController::RoomEffectController(RoomEffectController&&) noexcept = default;
RoomEffectController& RoomEffectController::operator=(RoomEffectController&&) noexcept = default;

bool RoomEffectController::prepare(const ValidatedEffectPackage& package, double host_rate_hz) {
    auto& s = *impl_;
    if (!std::isfinite(host_rate_hz) || host_rate_hz < 8000.0 || host_rate_hz > 192000.0 ||
        !s.runtime.loadEffect(package, RateMode::FactoryReference)) {
        s.ready.store(false, std::memory_order_release);
        return false;
    }
    s.host_rate_hz = host_rate_hz;
    s.latency_frames = static_cast<std::uint32_t>(std::ceil(host_rate_hz / package.descriptor.factory_reference_rate_hz) + 1.0);
    if (s.latency_frames >= s.dry_delay[0].size()) { s.ready.store(false, std::memory_order_release); return false; }
    for (auto& channel : s.dry_delay) channel.fill(0.0f);
    s.dry_position = 0;
    s.reset_control_state();
    s.ready.store(true, std::memory_order_release);
    return true;
}

bool RoomEffectController::prepare(const ValidatedEffectPackage& package,
                                   std::shared_ptr<const es5510_capture::State> checkpoint,
                                   double host_rate_hz) {
    auto& s = *impl_;
    if (!std::isfinite(host_rate_hz) || host_rate_hz < 8000.0 || host_rate_hz > 192000.0 ||
        !s.runtime.loadEffect(package, std::move(checkpoint), RateMode::FactoryReference)) {
        s.ready.store(false, std::memory_order_release);
        return false;
    }
    s.host_rate_hz = host_rate_hz;
    s.latency_frames = static_cast<std::uint32_t>(std::ceil(host_rate_hz / package.descriptor.factory_reference_rate_hz) + 1.0);
    if (s.latency_frames >= s.dry_delay[0].size()) { s.ready.store(false, std::memory_order_release); return false; }
    for (auto& channel : s.dry_delay) channel.fill(0.0f);
    s.dry_position = 0;
    s.reset_control_state();
    s.ready.store(true, std::memory_order_release);
    return true;
}

bool RoomEffectController::setParameter(RoomParameter parameter, std::int32_t display_value) noexcept {
    const auto index = static_cast<std::size_t>(parameter);
    if (index >= kRoomDspParameterCount || !valid_value(parameter, display_value)) return false;
    impl_->targets[index].store(display_value, std::memory_order_relaxed);
    impl_->changed[index].store(true, std::memory_order_release);
    return true;
}

bool RoomEffectController::setParameter(std::string_view id, std::int32_t value) noexcept {
    if (id == "decay_time") return setParameter(RoomParameter::DecayTime, value);
    if (id == "low_freq_decay") return setParameter(RoomParameter::LowFrequencyDecay, value);
    if (id == "diffusion") return setParameter(RoomParameter::Diffusion, value);
    if (id == "hi_freq_damping") return setParameter(RoomParameter::HighFrequencyDamping, value);
    if (id == "hi_freq_bandwidth") return setParameter(RoomParameter::HighFrequencyBandwidth, value);
    if (id == "detune_rate") return setParameter(RoomParameter::DetuneRate, value);
    if (id == "detune_amount") return setParameter(RoomParameter::DetuneAmount, value);
    if (id == "pre_delay") return setParameter(RoomParameter::PreDelay, value);
    if (id == "mix" && value >= 0 && value <= 100) {
        setMix(static_cast<float>(value));
        return true;
    }
    return false;
}

void RoomEffectController::setMix(float wet_percent) noexcept {
    const float wet = std::isfinite(wet_percent) ? std::clamp(wet_percent / 100.0f, 0.0f, 1.0f) : 0.0f;
    impl_->wet.store(wet, std::memory_order_relaxed);
}

bool RoomEffectController::reset() noexcept {
    auto& s = *impl_;
    if (!s.ready.load(std::memory_order_acquire) || !s.runtime.reset()) return false;
    for (auto& channel : s.dry_delay) channel.fill(0.0f);
    s.dry_position = 0;
    s.reset_control_state();
    return true;
}

void RoomEffectController::process(const float* const* inputs, float* const* outputs,
                                   std::size_t frames) noexcept {
    auto& s = *impl_;
    const bool ready = s.ready.load(std::memory_order_acquire);
    if (ready) s.service_parameter_writes();
    process_stereo_insert(s.runtime, ready, s.host_rate_hz, s.latency_frames,
        s.wet.load(std::memory_order_relaxed), inputs, outputs, frames, s.dry_delay, s.dry_position);
}

RuntimeRealtimeStatus RoomEffectController::getRealtimeStatus() const noexcept {
    return impl_->runtime.getRealtimeStatus();
}

} // namespace trollfx::es5510

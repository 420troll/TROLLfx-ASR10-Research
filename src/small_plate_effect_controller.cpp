#include "trollfx/small_plate_effect_controller.hpp"

#include "trollfx/es5510_small_plate_mappings.hpp"
#include "trollfx/stereo_insert_adapter.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <string_view>

namespace trollfx::es5510 {
namespace {
constexpr std::size_t kSmallPlateDspParameterCount = 12;
constexpr std::array<std::int32_t, kSmallPlateDspParameterCount> kSmallPlateDefaults{{
    71, 0, 0, 99, 79, 87, 51, 0, 0, 0, 0, -5
}};

small_plate::Group make_group(std::size_t index, std::int32_t value,
                              std::int32_t previous_value) noexcept {
    using namespace small_plate;
    switch (static_cast<SmallPlateParameter>(index)) {
    case SmallPlateParameter::DecayTime: return decay_time_hundredths(value);
    case SmallPlateParameter::PreDelay: return predelay_ms(value);
    case SmallPlateParameter::HighFrequencyDamping: return high_freq_damping(value);
    case SmallPlateParameter::HighFrequencyBandwidth: return high_freq_bandwidth(value);
    case SmallPlateParameter::Diffusion1: return diffusion1(value);
    case SmallPlateParameter::Diffusion2: return diffusion2(value);
    case SmallPlateParameter::DecayDefinition: return decay_definition(value);
    case SmallPlateParameter::EarlyReflection1: return early_reflection_level(0, value);
    case SmallPlateParameter::EarlyReflection2: return early_reflection_level(1, value);
    case SmallPlateParameter::EarlyReflection3: return early_reflection_level(2, value);
    case SmallPlateParameter::EarlyReflection4: return early_reflection_level(3, value);
    case SmallPlateParameter::Balance: return lr_balance(value, previous_value);
    }
    return {};
}

bool valid_value(SmallPlateParameter parameter, std::int32_t value) noexcept {
    switch (parameter) {
    case SmallPlateParameter::DecayTime: return value >= 20 && value <= 10000;
    case SmallPlateParameter::PreDelay: return value >= 0 && value <= 500;
    case SmallPlateParameter::HighFrequencyDamping:
    case SmallPlateParameter::Diffusion1:
    case SmallPlateParameter::Diffusion2:
    case SmallPlateParameter::DecayDefinition: return value >= 0 && value <= 99;
    case SmallPlateParameter::HighFrequencyBandwidth: return value >= 1 && value <= 99;
    case SmallPlateParameter::EarlyReflection1:
    case SmallPlateParameter::EarlyReflection2:
    case SmallPlateParameter::EarlyReflection3:
    case SmallPlateParameter::EarlyReflection4:
    case SmallPlateParameter::Balance: return value >= -99 && value <= 99;
    }
    return false;
}
} // namespace

struct SmallPlateEffectController::Impl {
    FactoryRuntime runtime;
    std::array<std::atomic<std::int32_t>, kSmallPlateDspParameterCount> targets{};
    std::array<std::atomic<bool>, kSmallPlateDspParameterCount> changed{};
    std::array<std::int32_t, kSmallPlateDspParameterCount> applied = kSmallPlateDefaults;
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
        for (std::size_t i = 0; i < kSmallPlateDspParameterCount; ++i) {
            targets[i].store(kSmallPlateDefaults[i], std::memory_order_relaxed);
            changed[i].store(false, std::memory_order_relaxed);
        }
    }

    void reset_control_state() noexcept {
        pending = false;
        pending_generation = 0;
        active_parameter = 0;
        applied = kSmallPlateDefaults;
        for (std::size_t i = 0; i < kSmallPlateDspParameterCount; ++i)
            changed[i].store(targets[i].load(std::memory_order_relaxed) != kSmallPlateDefaults[i],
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
        for (std::size_t i = 0; i < kSmallPlateDspParameterCount; ++i) {
            const std::int32_t target = targets[i].load(std::memory_order_relaxed);
            changed[i].exchange(false, std::memory_order_acq_rel);
            if (target == applied[i]) continue;
            const auto group = make_group(i, target, applied[i]);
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

SmallPlateEffectController::SmallPlateEffectController() : impl_(new Impl) {}
SmallPlateEffectController::~SmallPlateEffectController() = default;
SmallPlateEffectController::SmallPlateEffectController(SmallPlateEffectController&&) noexcept = default;
SmallPlateEffectController& SmallPlateEffectController::operator=(SmallPlateEffectController&&) noexcept = default;

bool SmallPlateEffectController::prepare(const ValidatedEffectPackage& package, double host_rate_hz) {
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

bool SmallPlateEffectController::prepare(const ValidatedEffectPackage& package,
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

bool SmallPlateEffectController::setParameter(SmallPlateParameter parameter,
                                              std::int32_t mapping_value) noexcept {
    const auto index = static_cast<std::size_t>(parameter);
    if (index >= kSmallPlateDspParameterCount || !valid_value(parameter, mapping_value)) return false;
    impl_->targets[index].store(mapping_value, std::memory_order_relaxed);
    impl_->changed[index].store(true, std::memory_order_release);
    return true;
}

bool SmallPlateEffectController::setParameter(std::string_view id, std::int32_t value) noexcept {
    if (id == "decay_time") return setParameter(SmallPlateParameter::DecayTime, value);
    if (id == "predelay_time") return setParameter(SmallPlateParameter::PreDelay, value);
    if (id == "hf_damping") return setParameter(SmallPlateParameter::HighFrequencyDamping, value);
    if (id == "hf_bandwidth") return setParameter(SmallPlateParameter::HighFrequencyBandwidth, value);
    if (id == "diffusion_1") return setParameter(SmallPlateParameter::Diffusion1, value);
    if (id == "diffusion_2") return setParameter(SmallPlateParameter::Diffusion2, value);
    if (id == "decay_definition") return setParameter(SmallPlateParameter::DecayDefinition, value);
    if (id == "er_level_1") return setParameter(SmallPlateParameter::EarlyReflection1, value);
    if (id == "er_level_2") return setParameter(SmallPlateParameter::EarlyReflection2, value);
    if (id == "er_level_3") return setParameter(SmallPlateParameter::EarlyReflection3, value);
    if (id == "er_level_4") return setParameter(SmallPlateParameter::EarlyReflection4, value);
    if (id == "lr_balance") return setParameter(SmallPlateParameter::Balance, value);
    if (id == "mix" && value >= 0 && value <= 100) {
        setMix(static_cast<float>(value));
        return true;
    }
    return false;
}

void SmallPlateEffectController::setMix(float wet_percent) noexcept {
    const float wet = std::isfinite(wet_percent) ? std::clamp(wet_percent / 100.0f, 0.0f, 1.0f) : 0.0f;
    impl_->wet.store(wet, std::memory_order_relaxed);
}

bool SmallPlateEffectController::reset() noexcept {
    auto& s = *impl_;
    if (!s.ready.load(std::memory_order_acquire) || !s.runtime.reset()) return false;
    for (auto& channel : s.dry_delay) channel.fill(0.0f);
    s.dry_position = 0;
    s.reset_control_state();
    return true;
}

void SmallPlateEffectController::process(const float* const* inputs, float* const* outputs,
                                         std::size_t frames) noexcept {
    auto& s = *impl_;
    const bool ready = s.ready.load(std::memory_order_acquire);
    if (ready) s.service_parameter_writes();
    process_stereo_insert(s.runtime, ready, s.host_rate_hz, s.latency_frames,
        s.wet.load(std::memory_order_relaxed), inputs, outputs, frames, s.dry_delay, s.dry_position);
}

RuntimeRealtimeStatus SmallPlateEffectController::getRealtimeStatus() const noexcept {
    return impl_->runtime.getRealtimeStatus();
}

} // namespace trollfx::es5510

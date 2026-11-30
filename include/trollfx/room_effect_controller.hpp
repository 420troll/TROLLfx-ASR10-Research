// Host-independent ROM-03 ROOM reverb controller.
#pragma once

#include "trollfx/effect_controller.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace trollfx::es5510 {

enum class RoomParameter : std::uint8_t {
    DecayTime, LowFrequencyDecay, Diffusion, HighFrequencyDamping,
    HighFrequencyBandwidth, DetuneRate, DetuneAmount, PreDelay
};

// Owns one independent ROOM DSP instance, its bounded write scheduler and the
// unchanged ROM-03 mapping functions. Framework wrappers only forward stable
// parameter values and stereo buffers; Mix is the host-side insert control.
class RoomEffectController final : public EffectController {
public:
    RoomEffectController();
    ~RoomEffectController();
    RoomEffectController(RoomEffectController&&) noexcept;
    RoomEffectController& operator=(RoomEffectController&&) noexcept;
    RoomEffectController(const RoomEffectController&) = delete;
    RoomEffectController& operator=(const RoomEffectController&) = delete;

    bool prepare(const ValidatedEffectPackage& package, double host_rate_hz) override;
    bool prepare(const ValidatedEffectPackage& package,
                 std::shared_ptr<const es5510_capture::State> checkpoint,
                 double host_rate_hz) override;
    bool setParameter(std::string_view stable_id, std::int32_t value) noexcept override;
    bool setParameter(RoomParameter parameter, std::int32_t display_value) noexcept;
    void setMix(float wet_percent) noexcept override;
    bool reset() noexcept override;
    void process(const float* const* inputs, float* const* outputs, std::size_t frames) noexcept override;
    RuntimeRealtimeStatus getRealtimeStatus() const noexcept override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace trollfx::es5510

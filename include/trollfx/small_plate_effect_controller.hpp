// Host-independent ROM-17 SMALL PLATE controller.
#pragma once

#include "trollfx/effect_controller.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace trollfx::es5510 {

enum class SmallPlateParameter : std::uint8_t {
    DecayTime, PreDelay, HighFrequencyDamping, HighFrequencyBandwidth,
    Diffusion1, Diffusion2, DecayDefinition, EarlyReflection1,
    EarlyReflection2, EarlyReflection3, EarlyReflection4, Balance
};

// Owns one independent ROM-17 DSP instance, its ordered write scheduler and
// the existing SMALL PLATE mappings. Framework wrappers translate their host
// parameter values into these stable IDs and forward stereo buffers.
class SmallPlateEffectController final : public EffectController {
public:
    SmallPlateEffectController();
    ~SmallPlateEffectController();
    SmallPlateEffectController(SmallPlateEffectController&&) noexcept;
    SmallPlateEffectController& operator=(SmallPlateEffectController&&) noexcept;
    SmallPlateEffectController(const SmallPlateEffectController&) = delete;
    SmallPlateEffectController& operator=(const SmallPlateEffectController&) = delete;

    bool prepare(const ValidatedEffectPackage& package, double host_rate_hz) override;
    bool prepare(const ValidatedEffectPackage& package,
                 std::shared_ptr<const es5510_capture::State> checkpoint,
                 double host_rate_hz) override;
    bool setParameter(std::string_view stable_id, std::int32_t value) noexcept override;
    bool setParameter(SmallPlateParameter parameter, std::int32_t mapping_value) noexcept;
    void setMix(float wet_percent) noexcept override;
    bool reset() noexcept override;
    void process(const float* const* inputs, float* const* outputs, std::size_t frames) noexcept override;
    RuntimeRealtimeStatus getRealtimeStatus() const noexcept override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace trollfx::es5510

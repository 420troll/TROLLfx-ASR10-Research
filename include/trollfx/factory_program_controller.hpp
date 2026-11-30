// Generic, mapping-free controller for any validated factory program.
#pragma once

#include "trollfx/effect_controller.hpp"

#include <array>
#include <atomic>

namespace trollfx::es5510 {

// Plays a validated factory algorithm at its captured settings with a stereo
// insert Mix control. It intentionally rejects all DSP parameter IDs until a
// reviewed mapping is supplied by an effect-specific controller.
class FactoryProgramController final : public EffectController {
public:
    FactoryProgramController();
    ~FactoryProgramController() override;
    FactoryProgramController(FactoryProgramController&&) noexcept;
    FactoryProgramController& operator=(FactoryProgramController&&) noexcept;
    FactoryProgramController(const FactoryProgramController&) = delete;
    FactoryProgramController& operator=(const FactoryProgramController&) = delete;

    bool prepare(const ValidatedEffectPackage& package, double host_rate_hz) override;
    bool prepare(const ValidatedEffectPackage& package,
                 std::shared_ptr<const es5510_capture::State> checkpoint,
                 double host_rate_hz) override;
    bool setParameter(std::string_view stable_id, std::int32_t value) noexcept override;
    void setMix(float wet_percent) noexcept override;
    bool reset() noexcept override;
    void process(const float* const* inputs, float* const* outputs,
                 std::size_t frames) noexcept override;
    RuntimeRealtimeStatus getRealtimeStatus() const noexcept override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace trollfx::es5510

// Framework-neutral lifecycle shared by standalone ASR-10 effect controllers.
#pragma once

#include "trollfx/es5510_factory_runtime.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>

namespace trollfx::es5510 {

// Parameter IDs are the stable `id` strings from the authoritative effect
// definition. Implementations compare string_view values without allocation.
// A host should retain its own typed parameter objects and pass these IDs only
// at the controller boundary.
class EffectController {
public:
    virtual ~EffectController() = default;
    virtual bool prepare(const ValidatedEffectPackage& package, double host_rate_hz) = 0;
    virtual bool prepare(const ValidatedEffectPackage& package,
                        std::shared_ptr<const es5510_capture::State> checkpoint,
                        double host_rate_hz) = 0;
    virtual bool setParameter(std::string_view stable_id, std::int32_t value) noexcept = 0;
    virtual void setMix(float wet_percent) noexcept = 0;
    virtual bool reset() noexcept = 0;
    virtual void process(const float* const* inputs, float* const* outputs,
                         std::size_t frames) noexcept = 0;
    virtual RuntimeRealtimeStatus getRealtimeStatus() const noexcept = 0;
};

} // namespace trollfx::es5510

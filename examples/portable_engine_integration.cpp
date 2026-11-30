// Minimal framework-neutral host integration. The platform-specific package
// provider validates its assets and supplies an immutable parsed checkpoint.
#include "trollfx/room_effect_controller.hpp"
#include "trollfx/small_plate_effect_controller.hpp"
#include "trollfx/factory_program_controller.hpp"
#include "trollfx/portable_parameter_state.hpp"
#include "es5510_capture.h"

namespace trollfx::es5510::example {

bool render_room_block(const ValidatedEffectPackage& package,
                      std::shared_ptr<const es5510_capture::State> checkpoint,
                      std::int32_t decay_time,
                      float mix_percent,
                      const float* const* inputs,
                      float* const* outputs,
                      std::size_t frames,
                      double host_rate_hz) {
    RoomEffectController room;
    EffectController& controller = room;
    if (!controller.prepare(package, std::move(checkpoint), host_rate_hz)) return false;
    if (!controller.setParameter("decay_time", decay_time)) return false;
    controller.setMix(mix_percent);
    controller.process(inputs, outputs, frames);
    return controller.reset();
}

bool render_small_plate_block(const ValidatedEffectPackage& package,
                              std::shared_ptr<const es5510_capture::State> checkpoint,
                              std::int32_t decay_hundredths_of_seconds,
                              float mix_percent,
                              const float* const* inputs,
                              float* const* outputs,
                              std::size_t frames,
                              double host_rate_hz) {
    SmallPlateEffectController plate;
    EffectController& controller = plate;
    if (!controller.prepare(package, std::move(checkpoint), host_rate_hz)) return false;
    if (!controller.setParameter("decay_time", decay_hundredths_of_seconds)) return false;
    controller.setMix(mix_percent);
    controller.process(inputs, outputs, frames);
    return controller.reset();
}

bool render_factory_program_only(const ValidatedEffectPackage& package,
                                 std::shared_ptr<const es5510_capture::State> checkpoint,
                                 float mix_percent,
                                 const float* const* inputs,
                                 float* const* outputs,
                                 std::size_t frames,
                                 double host_rate_hz) {
    FactoryProgramController controller;
    EffectController& common_api = controller;
    if (!common_api.prepare(package, std::move(checkpoint), host_rate_hz)) return false;
    common_api.setMix(mix_percent);
    common_api.process(inputs, outputs, frames);
    return common_api.reset();
}

bool serialize_host_parameters(std::uint8_t factory_slot, std::uint8_t variation,
                               const std::string& program_sha256,
                               const PortableParameterValue* parameters,
                               std::size_t parameter_count,
                               std::vector<std::uint8_t>& bytes) {
    if (parameter_count && !parameters) return false;
    PortableEffectState state;
    state.factory_slot = factory_slot;
    state.variation = variation;
    state.program_sha256 = program_sha256;
    if (parameter_count) state.parameters.assign(parameters, parameters + parameter_count);
    return serialize_portable_effect_state(state, bytes);
}

} // namespace trollfx::es5510::example

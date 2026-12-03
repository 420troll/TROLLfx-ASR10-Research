// Generic, mapping-free controller for any validated factory program.
#pragma once

#include "trollfx/effect_controller.hpp"

#include <array>
#include <atomic>
#include <cstdint>
#include <string_view>

namespace trollfx::es5510 {

// Build-time generated, immutable mapping data. Tables preserve the exact
// ordered host-write group captured from the original OS. An absent mapping
// remains unavailable; the runtime never interprets JSON or firmware code.
struct FactoryMappedPoint {
    std::int32_t value = 0;
    std::string_view label{};
    const ParameterPoint::RegisterWrite* writes = nullptr;
    std::size_t write_count = 0;
};

struct FactoryMappedParameter {
    std::string_view id{};
    std::string_view label{};
    std::string_view units{};
    std::int32_t minimum = 0;
    std::int32_t maximum = 0;
    std::int32_t default_value = 0;
    const FactoryMappedPoint* points = nullptr;
    std::size_t point_count = 0;
    // Optional compact arithmetic handler. It fills a caller-owned buffer and
    // returns a nonzero write count, without allocation on the audio thread.
    using Encoder = bool (*)(std::int32_t, ParameterPoint::RegisterWrite*,
                             std::size_t, std::size_t&) noexcept;
    Encoder encoder = nullptr;
    // Some original controls map the same displayed value differently based
    // on edit direction. The previous applied value supplies that direction.
    using TransitionEncoder = bool (*)(std::int32_t, std::int32_t,
                                       ParameterPoint::RegisterWrite*,
                                       std::size_t, std::size_t&) noexcept;
    TransitionEncoder transition_encoder = nullptr;
    // Optional paired control: encode this value with the currently applied
    // peer value in a single ordered group. Both controls use the same encoder
    // family and may be edited independently.
    using CoupledEncoder = bool (*)(std::int32_t, std::int32_t,
                                   ParameterPoint::RegisterWrite*, std::size_t,
                                   std::size_t&) noexcept;
    CoupledEncoder coupled_encoder = nullptr;
    std::string_view coupled_peer_id{};
    // Opt-in: legacy encoder signatures receive raw rather than display values.
    // Both members of a coupled pair must use the same domain.
    bool original_raw_domain = false;
    // Raw factory seed; INT32_MIN means no independently established seed.
    std::int32_t factory_raw = INT32_MIN;
    // ROM09 CPU operands, not direct DSP GPR encoders: 1 fast, 2 slow, 3 inertia, 4 switch.
    std::uint8_t rotor_operand = 0;

};

// Plays a validated factory algorithm with host stereo Mix. The default
// constructor is Mix-only; the mapped constructor accepts immutable
// build-time-generated parameter tables and applies their ordered groups.
class FactoryProgramController final : public EffectController {
public:
    FactoryProgramController();
    FactoryProgramController(const FactoryMappedParameter* mappings,
                             std::size_t mapping_count);
    FactoryProgramController(const FactoryMappedParameter* mappings,
                             std::size_t mapping_count,
                             const std::uint8_t* input_bus_serial_ports,
                             std::size_t input_bus_count);
    ~FactoryProgramController() override;
    FactoryProgramController(FactoryProgramController&&) noexcept;
    FactoryProgramController& operator=(FactoryProgramController&&) noexcept;
    FactoryProgramController(const FactoryProgramController&) = delete;
    FactoryProgramController& operator=(const FactoryProgramController&) = delete;

    // Call before prepare, off the audio thread. Diagnostic constructors remain unchanged.
    void enableProductionRouting() noexcept;
    bool prepare(const ValidatedEffectPackage& package, double host_rate_hz) override;
    bool prepare(const ValidatedEffectPackage& package,
                 std::shared_ptr<const es5510_capture::State> checkpoint,
                 double host_rate_hz) override;
    // Collection-only compatibility path for the hardware-approved HALL rate and raw state.
    bool prepareHallCompatibility(const ValidatedEffectPackage& package,double host_rate_hz);
    bool setParameter(std::string_view stable_id, std::int32_t value) noexcept override;
    // Call only during host initialization/setup, before audio processing.
    // Force a direct encoder to be applied even if its target equals the factory default.
    bool refreshInitialParameter(std::string_view id) noexcept;
    // Optional raw-state access for preset/state adapters. Atomic requested raw
    // state is authoritative; actual writes remain serialized by the audio thread.
    bool setRawParameter(std::string_view id, std::int32_t raw) noexcept;
    bool getRawParameter(std::string_view id, std::int32_t& raw) const noexcept;
    bool setInputBusLevel(std::size_t bus, std::int32_t percent) noexcept;
    // Logical BUS1/2/3 (zero-based), not package-array position. Explicit production control.
    bool setProductionSend(std::size_t bus, std::int32_t percent) noexcept;
    bool setInputBusSolo(std::size_t bus, bool enabled) noexcept;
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

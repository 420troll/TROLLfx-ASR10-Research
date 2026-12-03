// TROLLfx ES5510 Experimental Runtime V0.1 public integration contract.
// Copyright (c) 2026. See repository LICENSE.
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include "trollfx/es5510_factory_registry.hpp"

namespace es5510_capture { struct State; }

#ifndef TROLLFX_ENABLE_HALL_DECAY_COMPAT
#define TROLLFX_ENABLE_HALL_DECAY_COMPAT 1
#endif

namespace trollfx::es5510 {

enum class RateMode : std::uint8_t { Experimental48000, FactoryReference };
enum class StatusCode : std::uint8_t {
    Empty, Ready, InvalidArgument, PackageRejected, CaptureRejected,
    UnsupportedRate, EventQueueFull, EventInPast, InternalError
};
enum class EffectId : std::uint8_t { Rom01Hall = 1, Rom02Reverb44k = 2 };
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
enum class HallDecayEditorStateProvenance : std::uint8_t {
    Unknown, ValidatedOsStartupRegisterGroup, OriginalOsEquivalentStep,
    OriginalOsRegisterGroupSelection
};
#endif

// Describes an already-evidenced RUN-boundary package. The referenced capture
// contains the authentic 160-word image slots, 192 GPRs, 22 SPRs, runtime
// latches, memory configuration, and full DRAM image. The native capture
// loader resets omitted pipeline slots; callers must only set the reset flag
// after validating the package's HALT/pipeline-reset evidence.
struct EffectPackage {
    EffectId effect = EffectId::Rom01Hall;
    std::string checkpoint_path;      // local/private ES5510C capture; never ship it in the plugin
    std::uint32_t active_program_words = 0;
    double factory_processing_rate_hz = 0.0;
    bool pipeline_reset_acknowledged = false;
    bool package_provenance_validated = false;
    bool serial_route_validated = false;
    // Zero means unknown; only set to 1 when package evidence establishes
    // that the HALL checkpoint belongs to Variation 1.
    std::uint8_t factory_variation = 0;
};

struct RuntimeStatus {
    StatusCode code = StatusCode::Empty;
    EffectId effect = EffectId::Rom01Hall;
    std::uint8_t factory_variation = 0;
    RateMode rate_mode = RateMode::Experimental48000;
    double processing_rate_hz = 0.0;
    double host_rate_hz = 0.0;
    std::uint64_t processed_dsp_frames = 0;
    std::uint64_t scheduled_writes_applied = 0;
    bool initialization_schedule_complete = true;
    std::uint64_t initialization_complete_frame = 0;
    std::uint16_t firmware_writes_pending = 0;
    std::uint16_t parameter_writes_pending = 0;
    bool last_parameter_write_applied = false;
    std::uint64_t parameter_write_generation = 0;
    std::uint64_t parameter_write_applied_generation = 0;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    std::uint64_t hall_decay_write_generation = 0;
    std::uint64_t hall_decay_write_applied_generation = 0;
#endif
    std::uint32_t active_program_words = 0;
    std::uint32_t algorithmic_latency_host_frames = 0;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    bool hall_decay_step_available = false;
    std::uint8_t hall_decay_raw_code = 0;
    std::int16_t hall_decay_display_value = -1;
    HallDecayEditorStateProvenance hall_decay_state_provenance = HallDecayEditorStateProvenance::Unknown;
#endif
    const char* message = "not loaded"; // static storage; valid until next API call
};

// Compact callback-safe status. Unlike RuntimeStatus it contains no owning
// strings, so reading it cannot allocate while a host process callback runs.
struct RuntimeRealtimeStatus {
    StatusCode code = StatusCode::Empty;
    std::uint64_t processed_dsp_frames = 0;
    std::uint64_t parameter_write_generation = 0;
    std::uint64_t parameter_write_applied_generation = 0;
    std::uint32_t parameter_writes_pending = 0;
    std::uint32_t firmware_writes_pending = 0;
    bool initialization_schedule_complete = false;
    bool last_parameter_write_applied = false;
};

// Not thread-safe: load/reset/rate/event control calls must occur between
// processStereo calls on the owning audio thread in V0.1. Event scheduling is
// bounded/fixed-capacity. processStereo performs no allocation and retains DSP,
// resampler phase, and delay memory continuously across arbitrary block sizes.
class FactoryRuntime final {
public:
    FactoryRuntime();
    ~FactoryRuntime();
    FactoryRuntime(FactoryRuntime&&) noexcept;
    FactoryRuntime& operator=(FactoryRuntime&&) noexcept;
    FactoryRuntime(const FactoryRuntime&) = delete;
    FactoryRuntime& operator=(const FactoryRuntime&) = delete;

    // Loads only a validated private RUN checkpoint package. Program bytes alone
    // are insufficient: this call requires complete live state and reset evidence.
    bool loadEffect(const EffectPackage& package, RateMode mode = RateMode::Experimental48000);
    // Generic path: descriptor fields must originate from a locally validated package.
    bool loadEffect(const ValidatedEffectPackage& package, RateMode mode = RateMode::Experimental48000);
    // Portable host path: provide an already validated immutable checkpoint in
    // memory. This avoids requiring the runtime library to locate package files.
    bool loadEffect(const ValidatedEffectPackage& package,
                    std::shared_ptr<const es5510_capture::State> checkpoint,
                    RateMode mode = RateMode::Experimental48000);
    bool reset();
    bool setProcessingRate(RateMode mode);

    // Writes a 24-bit ES5510 register (GPR indices 0x00..0xBF). Applies before
    // the DSP frame whose zero-based absolute index is scheduled_frame. Calls
    // must be made between audio blocks; events before the next unprocessed frame fail.
    bool setRegister(std::uint8_t index, std::uint32_t value, std::uint64_t scheduled_frame);
    // Atomically queue one evidence-derived ordered register group. The group
    // shares the bounded parameter-write queue/generation tracking.
    // Audio-thread only; explicit ROM09 host switch, not original external source selection.
    bool setRotorOperands(unsigned fast,unsigned slow,unsigned inertia,bool fast_selected) noexcept;
    bool setRegisterGroup(const ParameterPoint::RegisterWrite* writes, std::size_t count,
                          std::uint64_t scheduled_frame, bool feedback_target = false);
    // Directional OS-style step. Does not accept an LCD scalar because LCD
    // values can correspond to two different raw states.
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    bool stepHallDecayTime(int direction, std::uint64_t scheduled_frame);
    // Select a displayed value by repeatedly following the original OS step
    // path from the current raw state. Duplicate LCD values retain the current
    // raw identity when the target value is unchanged.
    bool setHallDecayDisplayValue(int display_value, std::uint64_t scheduled_frame);
    // Exact original raw-state restore. The caller must provide one of the
    // 128 OS raw states; this never interpolates register coefficients.
    bool setHallDecayRawCode(std::uint8_t raw_code, std::uint64_t scheduled_frame);
#endif

    // Interleaved stereo float PCM, [-1,+1] nominal. Input/output serial lanes
    // are selected by the validated effect descriptor. Host sample rate is
    // explicit; rate conversion is outside ES5510::run_frame().
    bool processStereo(const float* input_interleaved, float* output_interleaved,
                       std::size_t frames, double host_rate_hz);
    // Interleaved stereo inputs for up to four independent ES5510 serial ports,
    // consumed by one DSP instance and one run_frame() per factory frame.
    bool processStereoBuses(const float* input_interleaved_buses,
                            const std::uint8_t* serial_input_ports,
                            std::size_t bus_count, float* output_interleaved,
                            std::size_t frames, double host_rate_hz);

    RuntimeStatus getStatus() const noexcept;
    RuntimeRealtimeStatus getRealtimeStatus() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace trollfx::es5510

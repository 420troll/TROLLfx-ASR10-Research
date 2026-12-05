#include "trollfx/rom09_rotor_runtime.hpp"
#include "trollfx/original_cpu_background.hpp"
#include "trollfx/es5510_factory_runtime.hpp"
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
#include "trollfx/es5510_hall_decay_control.hpp"
#endif

#ifndef TROLLFX_HALL_DECAY_NATIVE_GATE
#define TROLLFX_HALL_DECAY_NATIVE_GATE 0
#endif
#include "es5510.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <mutex>
#include <unordered_map>
#include <utility>
#if defined(TROLLFX_SIMULATOR_TRACE)
#include <atomic>
#endif

namespace trollfx::es5510 {
namespace {
constexpr std::size_t kEventCapacity = EffectRegistry::kMaxFirmwareEvents;
constexpr std::size_t kResampleHistory = 32;
constexpr std::uint8_t kDefaultInputPort = 2;
constexpr std::uint8_t kDefaultOutputPort = 1;

using SharedCheckpoint = es5510_capture::State;
std::mutex g_checkpoint_cache_mutex;
std::unordered_map<std::string, std::weak_ptr<const SharedCheckpoint>> g_checkpoint_cache;

std::shared_ptr<const SharedCheckpoint> find_checkpoint(const std::string& key) {
    std::lock_guard<std::mutex> lock(g_checkpoint_cache_mutex);
    const auto found = g_checkpoint_cache.find(key);
    return found == g_checkpoint_cache.end() ? nullptr : found->second.lock();
}

std::shared_ptr<const SharedCheckpoint> publish_checkpoint(
    const std::string& key, std::shared_ptr<const SharedCheckpoint> candidate) {
    std::lock_guard<std::mutex> lock(g_checkpoint_cache_mutex);
    auto& slot = g_checkpoint_cache[key];
    if (auto existing = slot.lock()) return existing;
    slot = candidate;
    return candidate;
}

std::uint32_t expected_words(EffectId id) {
    switch (id) {
    case EffectId::Rom01Hall: return 89;
    case EffectId::Rom02Reverb44k: return 60;
    }
    return 0;
}

#if defined(TROLLFX_SIMULATOR_TRACE)
// Optional, fixed-size audit ring for the desktop simulator only. Records are
// written at the point where an event is applied to the ES5510 host GPR port.
constexpr std::size_t kSimulatorTraceCapacity = 4096;
struct SimulatorTraceCell {
    std::atomic<std::uint64_t> sequence{0};
    std::atomic<std::uint64_t> dsp_frame{0};
    std::atomic<std::uint32_t> slot{0};
    std::atomic<std::uint32_t> gpr{0};
    std::atomic<std::uint32_t> value24{0};
};
std::array<SimulatorTraceCell, kSimulatorTraceCapacity> g_simulator_trace{};
std::atomic<std::uint64_t> g_simulator_trace_latest{0};

void simulator_trace_write(std::uint32_t slot, std::uint64_t frame,
                           std::uint8_t gpr, std::uint32_t value24) noexcept {
    const auto seq = g_simulator_trace_latest.fetch_add(1, std::memory_order_relaxed) + 1;
    auto& cell = g_simulator_trace[(seq - 1) % kSimulatorTraceCapacity];
    cell.dsp_frame.store(frame, std::memory_order_relaxed);
    cell.slot.store(slot, std::memory_order_relaxed);
    cell.gpr.store(gpr, std::memory_order_relaxed);
    cell.value24.store(value24, std::memory_order_relaxed);
    cell.sequence.store(seq, std::memory_order_release);
}
#else
inline void simulator_trace_write(std::uint32_t, std::uint64_t,
                                  std::uint8_t, std::uint32_t) noexcept {}
#endif

double expected_factory_rate(EffectId id) {
    switch (id) {
    case EffectId::Rom01Hall: return 29761.89453125;
    case EffectId::Rom02Reverb44k: return 44100.0;
    }
    return 0.0;
}

std::int16_t to_serial(float x) noexcept {
    if (!std::isfinite(x)) return 0;
    if (x <= -1.0f) return -32768;
    if (x >= 1.0f) return 32767;
    const double scaled = static_cast<double>(x) * 32768.0;
    const long rounded = scaled >= 0.0 ? static_cast<long>(std::floor(scaled + 0.5))
                                        : static_cast<long>(std::ceil(scaled - 0.5));
    return static_cast<std::int16_t>(std::clamp<long>(rounded, -32768, 32767));
}

float from_serial(std::int16_t x) noexcept { return static_cast<float>(x) / 32768.0f; }

void host_write_gpr(ES5510& dsp, std::uint8_t index, std::uint32_t value) noexcept {
    value &= 0x00ffffffu;
    dsp.host_w(0, static_cast<std::uint8_t>(value >> 16));
    dsp.host_w(1, static_cast<std::uint8_t>(value >> 8));
    dsp.host_w(2, static_cast<std::uint8_t>(value));
    dsp.host_w(0xa0, index);
}
} // namespace

struct FactoryRuntime::Impl {
    cpu_background::Rom09Runtime rotor_callback{};
    bool rotor_enabled=false, rotor_adoption_attempted=false;
    unsigned rotor_fast=96,rotor_slow=1,rotor_inertia=50;
    bool rotor_fast_selected=false;
    cpu_background::FeedbackCallback feedback_callback{};
    cpu_background::Rom12Smoothing rom12_smoothing{};
    cpu_background::NominalClock rom12_clock{};
    bool rom12_active=false, rom12_pending=false;
    std::uint32_t rom12_target_word=0;
    bool supports_rom12_smoothing() const noexcept {
        return generic && descriptor.slot==12 && descriptor.factory_variation==1 &&
            mode==RateMode::FactoryReference && std::abs(dsp_rate-29761.895)<0.01;
    }
    bool feedback_adoption_attempted=false;
    bool feedback_target_pending=false;
    std::uint32_t feedback_pending_word=0;
    bool supports_feedback_callback() const noexcept {
        return generic && (descriptor.slot==7||descriptor.slot==8) &&
            descriptor.factory_variation==1 && mode==RateMode::FactoryReference &&
            std::abs(dsp_rate-29761.895)<0.01;
    }
    struct Event {
        std::uint64_t frame = 0;
        std::uint64_t order = 0;
        std::uint8_t index = 0;
        std::uint32_t value = 0;
        bool firmware_write = false;
        bool parameter_write = false;
        bool feedback_target = false;
        bool parameter_group_end = false;
        std::uint64_t parameter_generation = 0;
        bool parameter_generation_complete = false;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
        std::uint64_t hall_decay_generation = 0;
        bool hall_decay_generation_complete = false;
#endif
    };
    struct Point { double time = 0.0; float left = 0.0f; float right = 0.0f; };

    ES5510 dsp;
    // Immutable checkpoint state may be shared by instances of the same
    // validated package. The DSP/DRAM itself remains instance-local.
    std::shared_ptr<const es5510_capture::State> factory_checkpoint;
    EffectPackage package;
    EffectDescriptor descriptor;
    bool generic = false;
    RuntimeStatus status;
    RateMode mode = RateMode::Experimental48000;
    double dsp_rate = 48000.0;
    double host_rate = 48000.0;
    double phase = 0.0;
    double host_frame_time = 0.0;
    std::array<Event, kEventCapacity> events{};
    std::size_t event_count = 0;
    std::uint64_t event_order = 0;
    std::uint64_t dsp_frames = 0;
    std::uint64_t applied_writes = 0;
    std::uint64_t next_parameter_write_generation = 0;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    std::uint64_t next_hall_decay_write_generation = 0;
#endif
    std::uint64_t initialization_complete_frame = 0;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    std::uint64_t next_hall_decay_event_frame = 0;
#endif
    std::uint16_t pending_firmware_writes = 0;
    std::uint16_t pending_parameter_writes = 0;
    bool last_parameter_write_applied = false;
    std::array<Point, kResampleHistory> history{};
    std::size_t history_count = 0;
    std::size_t history_next = 0;
    std::array<std::int16_t, 8> previous_bus_inputs{};
    std::size_t previous_bus_count = 0;
    std::array<std::uint8_t, 4> previous_bus_ports{};
    bool loaded = false;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    bool hall_decay_step_state_valid = false;
    bool hall_decay_startup_resolution_pending = false;
    std::uint8_t hall_decay_raw = 0;
#endif
    const char* message = "not loaded";

    std::uint8_t input_left() const noexcept { return static_cast<std::uint8_t>(descriptor.routing.input_port * 2); }
    std::uint8_t input_right() const noexcept { return static_cast<std::uint8_t>(descriptor.routing.input_port * 2 + 1); }
    std::uint8_t output_left() const noexcept { return static_cast<std::uint8_t>(descriptor.routing.output_port * 2); }
    std::uint8_t output_right() const noexcept { return static_cast<std::uint8_t>(descriptor.routing.output_port * 2 + 1); }

#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    void clear_hall_decay_editor_state() noexcept {
        hall_decay_step_state_valid = false;
        hall_decay_raw = 0;
        status.hall_decay_step_available = false;
        status.hall_decay_raw_code = 0;
        status.hall_decay_display_value = -1;
        status.hall_decay_state_provenance = HallDecayEditorStateProvenance::Unknown;
    }

    void resolve_hall_decay_state_from_os_group() noexcept {
        if (!generic || descriptor.slot != 1 || descriptor.factory_variation != 1) {
            clear_hall_decay_editor_state();
            return;
        }
        for (unsigned candidate = 0; candidate <= 127; ++candidate) {
            const auto writes = os353::hall_decay_registers(static_cast<std::uint8_t>(candidate));
            bool exact = true;
            for (const auto& write : writes)
                exact = exact && dsp.register_value(write.gpr) == write.value24;
            if (!exact) continue;
            hall_decay_step_state_valid = true;
            hall_decay_raw = static_cast<std::uint8_t>(candidate);
            status.hall_decay_step_available = true;
            status.hall_decay_raw_code = hall_decay_raw;
            status.hall_decay_display_value = os353::hall_decay_display_for_raw(hall_decay_raw);
            status.hall_decay_state_provenance = HallDecayEditorStateProvenance::ValidatedOsStartupRegisterGroup;
            return;
        }
        clear_hall_decay_editor_state();
    }
#endif

    void set_error(StatusCode code, const char* text) noexcept {
        status.code = code;
        message = text;
        status.message = text;
        status.message = message;
    }

    void clear_stream_state() noexcept {
        rotor_callback={};rotor_enabled=false;rotor_adoption_attempted=false;
        rom12_active=false;rom12_pending=false;
        feedback_callback.reset();
        feedback_adoption_attempted=false;
        feedback_target_pending=false;
        feedback_pending_word=0;
        phase = 0.0;
        host_frame_time = 0.0;
        event_count = 0;
        event_order = 0;
        dsp_frames = 0;
        applied_writes = 0;
        history_count = history_next = 0;
        previous_bus_inputs.fill(0);
        previous_bus_count = 0;
        previous_bus_ports.fill(0);
        const Point initial{0.0, from_serial(dsp.ser_r(output_left())), from_serial(dsp.ser_r(output_right()))};
        history[0] = initial;
        history_count = 1;
        history_next = 1;
        status.processed_dsp_frames = 0;
        status.scheduled_writes_applied = 0;
        status.parameter_write_generation = 0;
        status.parameter_write_applied_generation = 0;
        next_parameter_write_generation = 0;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
        status.hall_decay_write_generation = 0;
        status.hall_decay_write_applied_generation = 0;
        next_hall_decay_write_generation = 0;
#endif
        pending_firmware_writes = 0;
        pending_parameter_writes = 0;
        initialization_complete_frame = 0;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
        next_hall_decay_event_frame = 0;
#endif
        last_parameter_write_applied = false;
        sync_initialization_status();
    }

    void sync_initialization_status() noexcept {
        status.initialization_schedule_complete = pending_firmware_writes == 0;
        status.initialization_complete_frame = initialization_complete_frame;
        status.firmware_writes_pending = pending_firmware_writes;
        status.parameter_writes_pending = pending_parameter_writes;
        status.last_parameter_write_applied = last_parameter_write_applied;
    }

    std::uint64_t begin_parameter_write_generation() noexcept {
        ++next_parameter_write_generation;
        if (next_parameter_write_generation == 0) ++next_parameter_write_generation;
        status.parameter_write_generation = next_parameter_write_generation;
        return next_parameter_write_generation;
    }

#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    std::uint64_t begin_hall_decay_write_generation() noexcept {
        ++next_hall_decay_write_generation;
        if (next_hall_decay_write_generation == 0) ++next_hall_decay_write_generation;
        status.hall_decay_write_generation = next_hall_decay_write_generation;
        return next_hall_decay_write_generation;
    }
#endif

    void install_firmware_schedule() noexcept {
        if (!generic) return;
        event_count = 0; event_order = 0; pending_firmware_writes = 0;
        initialization_complete_frame = 0;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
        next_hall_decay_event_frame = 0;
        bool has_6e = false, has_5b = false, has_03 = false, has_04 = false, has_05 = false;
#endif
        for (const auto& e : descriptor.firmware_event_schedule) {
            Event event{e.relative_dsp_frame, event_order++, e.gpr, e.value24};
            event.firmware_write = true;
            std::size_t pos=event_count;
            while(pos && (events[pos-1].frame>event.frame ||
                  (events[pos-1].frame==event.frame && events[pos-1].order>event.order))) {
                events[pos]=events[pos-1]; --pos;
            }
            events[pos]=event; ++event_count;
            ++pending_firmware_writes;
            initialization_complete_frame = std::max(initialization_complete_frame,
                                                       e.relative_dsp_frame + 1);
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
            has_6e = has_6e || e.gpr == 0x6e;
            has_5b = has_5b || e.gpr == 0x5b;
            has_03 = has_03 || e.gpr == 0x03;
            has_04 = has_04 || e.gpr == 0x04;
            has_05 = has_05 || e.gpr == 0x05;
#endif
        }
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
        hall_decay_startup_resolution_pending = descriptor.slot == 1 && descriptor.factory_variation == 1 &&
            has_6e && has_5b && has_03 && has_04 && has_05;
#endif
        sync_initialization_status();
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
        if (has_6e) clear_hall_decay_editor_state();
#endif
    }

    bool open_checkpoint() {
        std::string cache_key;
        if (generic) {
            cache_key = package.checkpoint_path + "|" + descriptor.run_checkpoint_sha256 + "|" +
                std::to_string(package.active_program_words) + "|" +
                std::to_string(package.factory_variation);
            if (!factory_checkpoint) factory_checkpoint = find_checkpoint(cache_key);
        } else factory_checkpoint.reset();
        if (!factory_checkpoint) {
            FILE* file = std::fopen(package.checkpoint_path.c_str(), "rb");
            if (!file) { set_error(StatusCode::CaptureRejected, "cannot open private checkpoint"); return false; }
            es5510_capture::State parsed;
            const bool ok = es5510_capture::read(file, parsed);
            std::fclose(file);
            if (!ok) { set_error(StatusCode::CaptureRejected, "invalid or incomplete ES5510 checkpoint"); return false; }
            auto candidate = std::make_shared<es5510_capture::State>(std::move(parsed));
            factory_checkpoint = generic ? publish_checkpoint(cache_key, std::move(candidate))
                                         : std::move(candidate);
        }
        if (!dsp.load_capture_after_pipeline_reset(*factory_checkpoint)) {
            set_error(StatusCode::CaptureRejected, "checkpoint state could not be applied to the prepared DSP");
            return false;
        }
        if (dsp.active_program_words() != package.active_program_words) {
            set_error(StatusCode::PackageRejected, "checkpoint active program length does not match package");
            return false;
        }
        if (generic && dsp.serial_ctl() != descriptor.routing.host_serial_mode) {
            set_error(StatusCode::PackageRejected, "checkpoint serial mode does not match package routing");
            return false;
        }
        return true;
    }

    void add_point(double time, std::int16_t l, std::int16_t r) noexcept {
        history[history_next] = {time, from_serial(l), from_serial(r)};
        history_next = (history_next + 1) % history.size();
        if (history_count < history.size()) ++history_count;
    }

    Point point_from_oldest(std::size_t logical) const noexcept {
        const std::size_t oldest = (history_next + history.size() - history_count) % history.size();
        return history[(oldest + logical) % history.size()];
    }

    void render_at(double t, float& l, float& r) const noexcept {
        Point before = point_from_oldest(0);
        if (t <= before.time) { l = before.left; r = before.right; return; }
        for (std::size_t i = 1; i < history_count; ++i) {
            const Point after = point_from_oldest(i);
            if (t <= after.time) {
                const double span = after.time - before.time;
                const float mix = span > 0.0 ? static_cast<float>((t - before.time) / span) : 0.0f;
                l = before.left + (after.left - before.left) * mix;
                r = before.right + (after.right - before.right) * mix;
                return;
            }
            before = after;
        }
        l = before.left;
        r = before.right;
    }

    void execute_dsp_frame(const std::array<std::int16_t, 8>& bus_inputs,
                           const std::uint8_t* serial_ports, std::size_t bus_count,
                           double time) noexcept {
        while (event_count && events[0].frame == dsp_frames) {
            const Event event = events[0];
            // Preserve captured firmware events exactly. Only live mapped
            // feedback edits become callback targets; diagnostics and other
            // registers retain the original event path.
            const bool feedback_edit=event.feedback_target && !event.firmware_write &&
                supports_feedback_callback() && event.index==0x86 &&
                (event.value&0xffffu)==0;
            const bool cutoff_edit=event.parameter_write && !event.firmware_write &&
                supports_rom12_smoothing() && event.index==0x85 && event.value<=0x7fffffu;
            if(cutoff_edit){
                rom12_target_word=event.value;rom12_pending=true;
                // Original editor writes the coefficient immediately, while the
                // CPU callback retains its previous independent state.
                // Before adoption do not contaminate the startup state snapshot.
                if(rom12_active){
                    simulator_trace_write(descriptor.slot,dsp_frames,event.index,event.value);
                    host_write_gpr(dsp,event.index,event.value);
                }
            } else if(feedback_edit && (!feedback_adoption_attempted||feedback_callback.active)){
                feedback_pending_word=event.value;
                feedback_target_pending=true;
            } else {
                simulator_trace_write(descriptor.slot, dsp_frames, event.index, event.value);
                host_write_gpr(dsp, event.index, event.value);
                if(event.index==0x86 && !event.firmware_write && feedback_callback.active){
                    feedback_callback.reset();
                    feedback_adoption_attempted=false;
                    feedback_target_pending=false;
                }
            }
            if (event.firmware_write && pending_firmware_writes) --pending_firmware_writes;
            if (event.parameter_write && pending_parameter_writes) --pending_parameter_writes;
            if (event.parameter_group_end && pending_parameter_writes == 0)
                last_parameter_write_applied = true;
            if (event.parameter_generation_complete)
                status.parameter_write_applied_generation = event.parameter_generation;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
            if (event.hall_decay_generation_complete)
                status.hall_decay_write_applied_generation = event.hall_decay_generation;
#endif
            for (std::size_t i = 1; i < event_count; ++i) events[i - 1] = events[i];
            --event_count;
            ++applied_writes;
        }
        sync_initialization_status();
        if(supports_feedback_callback() && pending_firmware_writes==0 &&
           dsp_frames>=initialization_complete_frame){
            if(!feedback_adoption_attempted){
                feedback_adoption_attempted=true;
                feedback_callback.adopt(dsp.register_value(0x86),dsp_frames);
            }
            if(feedback_target_pending){
                feedback_target_pending=false;
                if(feedback_callback.active)
                    feedback_callback.set_target(feedback_pending_word);
                else {
                    simulator_trace_write(descriptor.slot,dsp_frames,0x86,feedback_pending_word);
                    host_write_gpr(dsp,0x86,feedback_pending_word);
                }
            }
            cpu_background::Write write{};
            if(feedback_callback.tick(dsp_frames,write)){
                simulator_trace_write(descriptor.slot,dsp_frames,write.gpr,write.value24);
                host_write_gpr(dsp,write.gpr,write.value24);
            }
        }
        if(supports_rom12_smoothing() && pending_firmware_writes==0 &&
           dsp_frames>=initialization_complete_frame){
            if(!rom12_active){
                const auto initial=dsp.register_value(0x85);
                if(initial<=0x7fffffu){
                    rom12_smoothing.current=static_cast<std::int32_t>(initial);
                    if(!rom12_pending)rom12_target_word=initial;
                    rom12_clock.reset(dsp_frames);rom12_active=true;
                }else if(rom12_pending){
                    host_write_gpr(dsp,0x85,rom12_target_word);rom12_pending=false;
                }
            }
            if(rom12_active && rom12_clock.due(dsp_frames)){
                cpu_background::Write w{};
                if(rom12_smoothing.update(static_cast<std::int32_t>(rom12_target_word),w)){
                    simulator_trace_write(descriptor.slot,dsp_frames,w.gpr,w.value24);
                    host_write_gpr(dsp,w.gpr,w.value24);
                }
                rom12_pending=false;
            }
        }
        if(rotor_enabled && generic && descriptor.slot==9 && descriptor.factory_variation==1 &&
           mode==RateMode::FactoryReference && std::abs(dsp_rate-29761.895)<0.01 &&
           pending_firmware_writes==0 && dsp_frames>=initialization_complete_frame){
            if(!rotor_adoption_attempted){
                rotor_adoption_attempted=true;
                const std::array<std::uint32_t,5> words{{dsp.register_value(0x6c),dsp.register_value(0x6a),dsp.register_value(0x69),dsp.register_value(0x03),dsp.register_value(0x96)}};
                rotor_callback.adopt(words,dsp_frames);
            }
            std::array<cpu_background::Write,5> writes{};
            if(rotor_callback.tick(dsp_frames,rotor_fast,rotor_slow,rotor_inertia,rotor_fast_selected,writes))
                for(const auto& w:writes){simulator_trace_write(descriptor.slot,dsp_frames,w.gpr,w.value24);host_write_gpr(dsp,w.gpr,w.value24);}
        }
        // Generic factory programs: emulate silent, disconnected input buses.
        // Preserve the approved Hall/legacy path and every configured output.
        if (generic && descriptor.slot != 1) {
            unsigned active = 0;
            for (std::size_t bus = 0; bus < bus_count; ++bus)
                active |= 1u << serial_ports[bus];
            const unsigned protected_ports = ((dsp.serial_ctl() >> 2) & 0x0fu)
                | (1u << descriptor.routing.output_port);
            for (unsigned port = 0; port < 4; ++port) {
                if ((active | protected_ports) & (1u << port)) continue;
                dsp.ser_w(static_cast<int>(port * 2), 0);
                dsp.ser_w(static_cast<int>(port * 2 + 1), 0);
            }
        }
        for (std::size_t bus = 0; bus < bus_count; ++bus) {
            dsp.ser_w(static_cast<int>(serial_ports[bus] * 2), bus_inputs[2 * bus]);
            dsp.ser_w(static_cast<int>(serial_ports[bus] * 2 + 1), bus_inputs[2 * bus + 1]);
        }
        dsp.rom37_modulation_guard = generic && descriptor.slot == 37;
        dsp.run_frame();
        add_point(time, dsp.ser_r(output_left()), dsp.ser_r(output_right()));
        ++dsp_frames;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
        if (hall_decay_startup_resolution_pending && pending_firmware_writes == 0 &&
            dsp_frames >= initialization_complete_frame) {
            hall_decay_startup_resolution_pending = false;
            const bool decay_write_still_pending = std::any_of(events.begin(), events.begin() + event_count,
                [](const Event& event) {
                    return !event.firmware_write &&
                        (event.index == 0x6e || event.index == 0x5b || event.index == 0x03 ||
                         event.index == 0x04 || event.index == 0x05);
                });
            // Unrelated verified controls may already be queued for the first
            // safe frame. They do not own or invalidate the HALL decay tuple;
            // only a still-pending write to one of its five GPRs blocks the
            // exact startup-state match.
            if (!decay_write_still_pending)
                resolve_hall_decay_state_from_os_group();
            else clear_hall_decay_editor_state();
        }
#endif
    }
};

FactoryRuntime::FactoryRuntime() : impl_(new Impl) {}
FactoryRuntime::~FactoryRuntime() = default;
FactoryRuntime::FactoryRuntime(FactoryRuntime&&) noexcept = default;
FactoryRuntime& FactoryRuntime::operator=(FactoryRuntime&&) noexcept = default;

bool FactoryRuntime::loadEffect(const EffectPackage& p, RateMode mode) {
    auto& s = *impl_;
    const auto words = expected_words(p.effect);
    const auto factory_rate = expected_factory_rate(p.effect);
    if (!words || p.active_program_words != words || !std::isfinite(p.factory_processing_rate_hz) ||
        std::fabs(p.factory_processing_rate_hz - factory_rate) > 0.01) {
        s.set_error(StatusCode::PackageRejected, "effect identity, program length, or reference rate is invalid");
        return false;
    }
    if (p.checkpoint_path.empty() || !p.pipeline_reset_acknowledged ||
        !p.package_provenance_validated || !p.serial_route_validated) {
        s.set_error(StatusCode::PackageRejected, "private package lacks RUN, pipeline-reset, provenance, or routing validation");
        return false;
    }
    s.package = p;
    s.generic = false;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    s.hall_decay_startup_resolution_pending = false;
#endif
    s.descriptor = {};
    s.descriptor.slot = static_cast<EffectSlot>(p.effect);
    s.descriptor.factory_name = p.effect == EffectId::Rom01Hall ? "ROM-01 HALL REVERB" : "ROM-02 44KHZ REVERB";
    s.descriptor.factory_variation = p.factory_variation;
    s.descriptor.active_program_words = p.active_program_words;
    s.descriptor.factory_reference_rate_hz = p.factory_processing_rate_hz;
    s.descriptor.routing.input_port = kDefaultInputPort;
    s.descriptor.routing.output_port = kDefaultOutputPort;
    s.loaded = false;
    if (!s.open_checkpoint()) return false;
    s.loaded = true;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    s.clear_hall_decay_editor_state();
#endif
    s.mode = mode;
    s.dsp_rate = mode == RateMode::Experimental48000 ? 48000.0 : p.factory_processing_rate_hz;
    s.clear_stream_state();
    s.status.effect = p.effect;
    s.status.factory_variation = p.factory_variation;
    s.status.active_program_words = p.active_program_words;
    s.status.rate_mode = mode;
    s.status.processing_rate_hz = s.dsp_rate;
    s.status.algorithmic_latency_host_frames = static_cast<std::uint32_t>(std::ceil(48000.0 / s.dsp_rate) + 1.0);
    s.status.code = StatusCode::Ready;
    s.message = s.status.message = "ready";
    return true;
}

bool FactoryRuntime::loadEffect(const ValidatedEffectPackage& p, RateMode mode) {
    return loadEffect(p, {}, mode);
}

bool FactoryRuntime::loadEffect(const ValidatedEffectPackage& p,
                                std::shared_ptr<const es5510_capture::State> checkpoint,
                                RateMode mode) {
    auto& s = *impl_;
    const auto& d = p.descriptor;
    if (!p.validation_receipt_valid || !p.initialization_state_valid || !p.program_identity_valid ||
        !p.pipeline_reset_valid || !p.routing_valid || d.slot < 1 || d.slot > 50 ||
        d.factory_name.empty() || d.active_program_words == 0 || d.active_program_words > 160 ||
        d.end_word + 1 != d.active_program_words || (!checkpoint && d.run_checkpoint_path.empty()) ||
        d.run_checkpoint_sha256.size() != 64 ||
        !std::isfinite(d.factory_reference_rate_hz) || d.factory_reference_rate_hz < 8000.0 ||
        d.factory_reference_rate_hz > 192000.0 || d.routing.input_port > 3 || d.routing.output_port > 3 ||
        !d.routing.stereo || d.firmware_event_schedule.size() > kEventCapacity) {
        s.set_error(StatusCode::PackageRejected, "validated effect descriptor is incomplete or out of bounds"); return false;
    }
    s.package = {};
    s.package.checkpoint_path = d.run_checkpoint_path;
    s.package.active_program_words = d.active_program_words;
    s.package.factory_processing_rate_hz = d.factory_reference_rate_hz;
    s.package.factory_variation = d.factory_variation;
    s.descriptor = d;
    s.generic = true;
    s.factory_checkpoint = std::move(checkpoint);
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    s.hall_decay_startup_resolution_pending = false;
#endif
    s.loaded = false;
    if (!s.open_checkpoint()) return false;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    s.clear_hall_decay_editor_state();
#endif
    // Install the descriptor's deterministic firmware post-RUN writes at frame zero.
    s.event_count = 0; s.event_order = 0; s.dsp_frames = 0;
    for (const auto& e : d.firmware_event_schedule) {
        if (e.gpr >= 0xc0 || e.value24 > 0xffffffu || (s.event_count && e.relative_dsp_frame < s.events[s.event_count-1].frame)) {
            s.set_error(StatusCode::PackageRejected, "firmware event schedule is invalid"); return false;
        }
        s.events[s.event_count++] = {e.relative_dsp_frame, s.event_order++, e.gpr, e.value24};
    }
    s.loaded = true; s.mode = mode;
    s.dsp_rate = mode == RateMode::Experimental48000 ? 48000.0 : d.factory_reference_rate_hz;
    s.clear_stream_state();
    s.status.effect = static_cast<EffectId>(d.slot); s.status.active_program_words = d.active_program_words;
    s.status.factory_variation = d.factory_variation;
    s.status.rate_mode = mode; s.status.processing_rate_hz = s.dsp_rate;
    s.status.algorithmic_latency_host_frames = static_cast<std::uint32_t>(std::ceil(48000.0 / s.dsp_rate) + 1.0);
    s.status.code = StatusCode::Ready; s.message = s.status.message = "ready";
    // clear_stream_state resets the frame timeline; restore validated firmware writes.
    s.install_firmware_schedule();
    return true;
}

bool FactoryRuntime::reset() {
    auto& s = *impl_;
    if (!s.loaded) { s.set_error(StatusCode::Empty, "no effect is loaded"); return false; }
    // This path is called by the SDK on the audio thread after state loading.
    // The checkpoint and its DRAM image were parsed during prepare(); restore
    // only copies into already-sized storage and performs no file or heap work.
    if (!s.factory_checkpoint || s.factory_checkpoint->dram.size() != ES5510::DRAM_SIZE ||
        !s.dsp.load_capture_after_pipeline_reset(*s.factory_checkpoint)) {
        s.loaded = false;
        // reset() may be called by the host on the audio thread. Do not format
        // or assign a std::string here, even on the exceptional path.
        s.status.code = StatusCode::InternalError;
        return false;
    }
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    s.clear_hall_decay_editor_state();
#endif
    s.clear_stream_state();
    s.install_firmware_schedule();
    s.status.code = StatusCode::Ready;
    return true;
}

bool FactoryRuntime::setProcessingRate(RateMode mode) {
    auto& s = *impl_;
    if (!s.loaded) { s.set_error(StatusCode::Empty, "no effect is loaded"); return false; }
    if(s.mode!=mode){
        s.rotor_callback={};s.rotor_adoption_attempted=false;
        s.rom12_active=false;s.rom12_pending=false;
        s.feedback_callback.reset();
        s.feedback_adoption_attempted=false;
        s.feedback_target_pending=false;
    }
    s.mode = mode;
    s.dsp_rate = mode == RateMode::Experimental48000 ? 48000.0 : s.package.factory_processing_rate_hz;
    s.phase = 0.0;
    s.status.rate_mode = mode;
    s.status.processing_rate_hz = s.dsp_rate;
    s.status.algorithmic_latency_host_frames = static_cast<std::uint32_t>(std::ceil(s.host_rate / s.dsp_rate) + 1.0);
    s.status.code = StatusCode::Ready;
    s.message = s.status.message = "processing rate changed; DSP state retained";
    return true;
}

bool FactoryRuntime::setRegister(std::uint8_t index, std::uint32_t value, std::uint64_t frame) {
    auto& s = *impl_;
    if (!s.loaded) { s.set_error(StatusCode::Empty, "no effect is loaded"); return false; }
    if (index >= 0xc0) { s.set_error(StatusCode::InvalidArgument, "only GPR indices 0x00..0xBF are schedulable"); return false; }
    if (value > 0x00ffffffu) { s.set_error(StatusCode::InvalidArgument, "GPR value exceeds the 24-bit register width"); return false; }
    if (frame < s.dsp_frames) { s.set_error(StatusCode::EventInPast, "register event is in the past"); return false; }
    if (s.event_count >= s.events.size()) { s.set_error(StatusCode::EventQueueFull, "fixed register event queue is full"); return false; }
    Impl::Event event{frame, s.event_order++, index, value};
    std::size_t pos = s.event_count;
    while (pos && (s.events[pos - 1].frame > event.frame ||
                   (s.events[pos - 1].frame == event.frame && s.events[pos - 1].order > event.order))) {
        s.events[pos] = s.events[pos - 1];
        --pos;
    }
    s.events[pos] = event;
    ++s.event_count;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    if (index == 0x6e) {
        s.clear_hall_decay_editor_state();
    }
#endif
    s.status.code = StatusCode::Ready;
    s.message = s.status.message = "register event scheduled";
    return true;
}

bool FactoryRuntime::setRotorOperands(unsigned fast,unsigned slow,unsigned inertia,bool fast_selected) noexcept {
    auto& s=*impl_;
    if(!s.loaded||!s.generic||s.descriptor.slot!=9||fast>127||slow>127||inertia>127)return false;
    s.rotor_fast=fast;s.rotor_slow=slow;s.rotor_inertia=inertia;s.rotor_fast_selected=fast_selected;s.rotor_enabled=true;return true;
}

bool FactoryRuntime::setRegisterGroup(const ParameterPoint::RegisterWrite* writes,
        std::size_t count, std::uint64_t frame, bool feedback_target) {
    auto& s = *impl_;
    if (!s.loaded || !writes || count == 0) {
        s.status.code = StatusCode::InvalidArgument;
        return false;
    }
    if (frame < s.dsp_frames) {
        s.status.code = StatusCode::EventInPast;
        return false;
    }
    const auto status_capacity=static_cast<std::size_t>(
        std::numeric_limits<std::uint16_t>::max() - s.pending_parameter_writes);
    if (count > s.events.size() - s.event_count || count > status_capacity) {
        s.status.code = StatusCode::EventQueueFull;
        return false;
    }
    for (std::size_t i = 0; i < count; ++i) {
        if (writes[i].gpr >= 0xc0 || writes[i].value24 > 0x00ffffffu) {
            s.status.code = StatusCode::InvalidArgument;
            return false;
        }
    }
    const auto apply_frame = s.pending_firmware_writes
        ? std::max(frame, s.initialization_complete_frame) : frame;
    const auto generation = s.begin_parameter_write_generation();
    s.last_parameter_write_applied = false;
    s.pending_parameter_writes = static_cast<std::uint16_t>(s.pending_parameter_writes + count);
    for (std::size_t i = 0; i < count; ++i) {
        Impl::Event event{apply_frame, s.event_order++, writes[i].gpr, writes[i].value24};
        event.parameter_write = true;
        event.feedback_target = feedback_target && count==1 && writes[i].gpr==0x86;
        event.parameter_group_end = i + 1 == count;
        event.parameter_generation = generation;
        event.parameter_generation_complete = i + 1 == count;
        std::size_t pos = s.event_count;
        while (pos && (s.events[pos - 1].frame > event.frame ||
               (s.events[pos - 1].frame == event.frame && s.events[pos - 1].order > event.order))) {
            s.events[pos] = s.events[pos - 1];
            --pos;
        }
        s.events[pos] = event;
        ++s.event_count;
    }
    s.status.code = StatusCode::Ready;
    return true;
}

#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
bool FactoryRuntime::stepHallDecayTime(int direction, std::uint64_t frame) {
    auto& s = *impl_;
    using namespace os353;
    if (!s.loaded) { s.set_error(StatusCode::Empty, "no effect is loaded"); return false; }
    if (s.descriptor.slot != 1 || s.descriptor.factory_variation != 1) {
        s.set_error(StatusCode::InvalidArgument, "HALL decay stepping requires factory slot 1, Variation 1 state");
        return false;
    }
    if (!s.hall_decay_step_state_valid) {
        s.set_error(StatusCode::InvalidArgument, "HALL decay raw state is unknown; reload the validated checkpoint");
        return false;
    }
    if (direction != -1 && direction != 1) {
        s.set_error(StatusCode::InvalidArgument, "HALL decay direction must be -1 or +1");
        return false;
    }
    if (frame < s.dsp_frames) { s.set_error(StatusCode::EventInPast, "HALL decay event is in the past"); return false; }
    const auto next_raw = hall_decay_raw_step(s.hall_decay_raw, direction);
    const auto writes = hall_decay_registers(next_raw);
    if (writes.size() > s.events.size() - s.event_count) {
        s.set_error(StatusCode::EventQueueFull, "fixed register event queue cannot fit the complete HALL decay write group");
        return false;
    }
    if (s.pending_parameter_writes > std::numeric_limits<std::uint16_t>::max() - writes.size()) {
        s.set_error(StatusCode::EventQueueFull, "pending parameter write count exceeds bounded status range");
        return false;
    }
    const std::uint64_t apply_frame = std::max(
        s.pending_firmware_writes ? std::max(frame, s.initialization_complete_frame) : frame,
        s.next_hall_decay_event_frame);
    const auto generation = s.begin_parameter_write_generation();
    const auto hall_generation = s.begin_hall_decay_write_generation();
    s.last_parameter_write_applied = false;
    s.pending_parameter_writes = static_cast<std::uint16_t>(s.pending_parameter_writes + writes.size());
    for (std::size_t i = 0; i < writes.size(); ++i) {
        const auto& write = writes[i];
        Impl::Event event{apply_frame, s.event_order++, write.gpr, write.value24};
        event.parameter_write = true;
        event.parameter_group_end = i + 1 == writes.size();
        event.parameter_generation = generation;
        event.parameter_generation_complete = i + 1 == writes.size();
        event.hall_decay_generation = hall_generation;
        event.hall_decay_generation_complete = i + 1 == writes.size();
        std::size_t pos = s.event_count;
        while (pos && (s.events[pos - 1].frame > event.frame ||
               (s.events[pos - 1].frame == event.frame && s.events[pos - 1].order > event.order))) {
            s.events[pos] = s.events[pos - 1];
            --pos;
        }
        s.events[pos] = event;
        ++s.event_count;
    }
    s.next_hall_decay_event_frame = apply_frame + 1;
    s.hall_decay_raw = next_raw;
    s.status.hall_decay_step_available = true;
    s.status.hall_decay_raw_code = next_raw;
    s.status.hall_decay_display_value = hall_decay_display_for_raw(next_raw);
    s.status.hall_decay_state_provenance = HallDecayEditorStateProvenance::OriginalOsEquivalentStep;
    s.sync_initialization_status();
    s.status.code = StatusCode::Ready;
    s.message = s.status.message = apply_frame > frame
        ? "OS-equivalent HALL decay step accepted and deferred until initialization completes"
        : "OS-equivalent HALL decay step accepted; DSP register writes are pending";
    return true;
}

bool FactoryRuntime::setHallDecayRawCode(std::uint8_t raw_code, std::uint64_t frame) {
    auto& s = *impl_;
    using namespace os353;
    if (!s.loaded) { s.set_error(StatusCode::Empty, "no effect is loaded"); return false; }
    if (s.descriptor.slot != 1 || s.descriptor.factory_variation != 1) {
        s.set_error(StatusCode::InvalidArgument, "HALL raw-code selection requires factory slot 1, Variation 1 state");
        return false;
    }
    if (raw_code > 127) { s.set_error(StatusCode::InvalidArgument, "HALL raw code must be within 0..127"); return false; }
    if (!s.hall_decay_step_state_valid) {
        s.set_error(StatusCode::InvalidArgument, "HALL raw state is unknown; reload the validated checkpoint");
        return false;
    }
    if (frame < s.dsp_frames) { s.set_error(StatusCode::EventInPast, "HALL raw-code event is in the past"); return false; }
    const auto writes = hall_decay_registers(raw_code);
    if (writes.size() > s.events.size() - s.event_count ||
        s.pending_parameter_writes > std::numeric_limits<std::uint16_t>::max() - writes.size()) {
        s.set_error(StatusCode::EventQueueFull, "fixed register queue cannot fit the atomic HALL raw-code group");
        return false;
    }
    const auto apply_frame = std::max(
        s.pending_firmware_writes ? std::max(frame, s.initialization_complete_frame) : frame,
        s.next_hall_decay_event_frame);
    const auto generation = s.begin_parameter_write_generation();
    const auto hall_generation = s.begin_hall_decay_write_generation();
    s.last_parameter_write_applied = false;
    s.pending_parameter_writes = static_cast<std::uint16_t>(s.pending_parameter_writes + writes.size());
    for (std::size_t i = 0; i < writes.size(); ++i) {
        const auto& write = writes[i];
        Impl::Event event{apply_frame, s.event_order++, write.gpr, write.value24};
        event.parameter_write = true;
        event.parameter_group_end = i + 1 == writes.size();
        event.parameter_generation = generation;
        event.parameter_generation_complete = i + 1 == writes.size();
        event.hall_decay_generation = hall_generation;
        event.hall_decay_generation_complete = i + 1 == writes.size();
        std::size_t pos = s.event_count;
        while (pos && (s.events[pos - 1].frame > event.frame ||
               (s.events[pos - 1].frame == event.frame && s.events[pos - 1].order > event.order))) {
            s.events[pos] = s.events[pos - 1];
            --pos;
        }
        s.events[pos] = event;
        ++s.event_count;
    }
    s.next_hall_decay_event_frame = apply_frame + 1;
    s.hall_decay_raw = raw_code;
    s.status.hall_decay_step_available = true;
    s.status.hall_decay_raw_code = raw_code;
    s.status.hall_decay_display_value = hall_decay_display_for_raw(raw_code);
    s.status.hall_decay_state_provenance = HallDecayEditorStateProvenance::OriginalOsRegisterGroupSelection;
    s.sync_initialization_status();
    s.status.code = StatusCode::Ready;
    s.message = s.status.message = "exact OS HALL raw-code group accepted; five DSP register writes are pending";
    return true;
}

bool FactoryRuntime::setHallDecayDisplayValue(int display_value, std::uint64_t frame) {
    auto& s = *impl_;
    using namespace os353;
    if (!s.loaded) { s.set_error(StatusCode::Empty, "no effect is loaded"); return false; }
    if (s.descriptor.slot != 1 || s.descriptor.factory_variation != 1) {
        s.set_error(StatusCode::InvalidArgument, "HALL decay editing requires factory slot 1, Variation 1 state");
        return false;
    }
    if (display_value < 0 || display_value > 99) {
        s.set_error(StatusCode::InvalidArgument, "HALL decay display value must be within 0..99");
        return false;
    }
    if (!s.hall_decay_step_state_valid) {
        s.set_error(StatusCode::InvalidArgument, "HALL decay raw state is unknown; reload the validated checkpoint");
        return false;
    }
    if (frame < s.dsp_frames) { s.set_error(StatusCode::EventInPast, "HALL decay event is in the past"); return false; }

    std::array<std::uint8_t, 128> raw_path{};
    std::size_t path_count = 0;
    std::uint8_t raw = s.hall_decay_raw;
    const int current_display = hall_decay_display_for_raw(raw);
    if (current_display == display_value) {
        // In particular, preserve raw 51 versus raw 52 at displayed value 40.
        s.status.code = StatusCode::Ready;
        s.message = s.status.message = "HALL display value already selected; original raw-state identity retained";
        return true;
    }
    const int direction = display_value > current_display ? 1 : -1;
    while (hall_decay_display_for_raw(raw) != display_value && path_count < raw_path.size()) {
        const std::uint8_t next = hall_decay_raw_step(raw, direction);
        if (next == raw) break;
        raw_path[path_count++] = next;
        raw = next;
    }
    if (hall_decay_display_for_raw(raw) != display_value) {
        s.set_error(StatusCode::InvalidArgument, "original OS step path cannot reach the requested HALL display value");
        return false;
    }
    constexpr std::size_t kWritesPerRawState = 5;
    const std::size_t required = path_count * kWritesPerRawState;
    if (required > s.events.size() - s.event_count ||
        required > static_cast<std::size_t>(std::numeric_limits<std::uint16_t>::max() -
                                            s.pending_parameter_writes)) {
        s.set_error(StatusCode::EventQueueFull, "fixed event queue cannot fit the complete original HALL step path");
        return false;
    }
    const std::uint64_t first_frame = std::max(
        s.pending_firmware_writes ? std::max(frame, s.initialization_complete_frame) : frame,
        s.next_hall_decay_event_frame);
    const auto generation = s.begin_parameter_write_generation();
    const auto hall_generation = s.begin_hall_decay_write_generation();
    // All groups are precomputed and capacity-checked before the fixed queue is
    // changed. Each original raw transition is applied as one five-GPR group
    // on a distinct consecutive DSP frame, matching the OS's directional path.
    s.last_parameter_write_applied = false;
    s.pending_parameter_writes = static_cast<std::uint16_t>(s.pending_parameter_writes + required);
    for (std::size_t step = 0; step < path_count; ++step) {
        const auto writes = hall_decay_registers(raw_path[step]);
        const std::uint64_t apply_frame = first_frame + step;
        for (std::size_t i = 0; i < writes.size(); ++i) {
            const auto& write = writes[i];
            Impl::Event event{apply_frame, s.event_order++, write.gpr, write.value24};
            event.parameter_write = true;
            event.parameter_group_end = i + 1 == writes.size();
            event.parameter_generation = generation;
            event.parameter_generation_complete = step + 1 == path_count && i + 1 == writes.size();
            event.hall_decay_generation = hall_generation;
            event.hall_decay_generation_complete = step + 1 == path_count && i + 1 == writes.size();
            std::size_t pos = s.event_count;
            while (pos && (s.events[pos - 1].frame > event.frame ||
                   (s.events[pos - 1].frame == event.frame && s.events[pos - 1].order > event.order))) {
                s.events[pos] = s.events[pos - 1];
                --pos;
            }
            s.events[pos] = event;
            ++s.event_count;
        }
    }
    s.next_hall_decay_event_frame = first_frame + path_count;
    s.hall_decay_raw = raw;
    s.status.hall_decay_step_available = true;
    s.status.hall_decay_raw_code = raw;
    s.status.hall_decay_display_value = hall_decay_display_for_raw(raw);
    s.status.hall_decay_state_provenance = HallDecayEditorStateProvenance::OriginalOsRegisterGroupSelection;
    s.sync_initialization_status();
    s.status.code = StatusCode::Ready;
    s.message = s.status.message = "HALL display target accepted via original OS directional raw-state steps; register groups pending";
    return true;
}
#endif

bool FactoryRuntime::processStereo(const float* input, float* output, std::size_t frames, double host_rate) {
    const std::uint8_t port = impl_->descriptor.routing.input_port;
    return processStereoBuses(input, &port, 1, output, frames, host_rate);
}

bool FactoryRuntime::processStereoBuses(const float* input, const std::uint8_t* serial_ports,
                                       std::size_t bus_count, float* output,
                                       std::size_t frames, double host_rate) {
    auto& s = *impl_;
    if (!s.loaded) { s.status.code = StatusCode::Empty; return false; }
    if (!serial_ports || ((!input || !output) && frames) || bus_count == 0 || bus_count > 4) {
        s.status.code = StatusCode::InvalidArgument; return false;
    }
    for (std::size_t bus = 0; bus < bus_count; ++bus) {
        if (serial_ports[bus] > 3) { s.status.code = StatusCode::InvalidArgument; return false; }
        if (s.generic && s.descriptor.slot != 1 &&
            (serial_ports[bus] == s.descriptor.routing.output_port ||
             (s.dsp.serial_ctl() & (1u << (serial_ports[bus] + 2))))) {
            s.status.code = StatusCode::InvalidArgument; return false;
        }
        for (std::size_t prior = 0; prior < bus; ++prior)
            if (serial_ports[prior] == serial_ports[bus]) {
                s.status.code = StatusCode::InvalidArgument; return false;
            }
    }
    if (!std::isfinite(host_rate) || host_rate < 8000.0 || host_rate > 192000.0) {
        s.status.code = StatusCode::InvalidArgument; return false;
    }
    if (std::fabs(host_rate - s.host_rate) > 0.0001) {
        s.host_rate = host_rate;
        s.phase = 0.0;
    }
    s.status.host_rate_hz = host_rate;
    const double ratio = s.dsp_rate / host_rate;
    const double output_latency = std::ceil(host_rate / s.dsp_rate) + 1.0;
    s.status.algorithmic_latency_host_frames = static_cast<std::uint32_t>(output_latency);
    for (std::size_t i = 0; i < frames; ++i) {
        const double now = s.host_frame_time + 1.0;
        std::array<std::int16_t, 8> current{};
        std::array<std::int16_t, 8> previous{};
        for (std::size_t lane = 0; lane < bus_count * 2; ++lane) {
            current[lane] = to_serial(input[i * bus_count * 2 + lane]);
            // Match history by physical port, not by its position in the caller's list.
            previous[lane] = current[lane];
            for (std::size_t old = 0; old < s.previous_bus_count; ++old) {
                if (s.previous_bus_ports[old] == serial_ports[lane / 2]) {
                    previous[lane] = s.previous_bus_inputs[old * 2 + lane % 2];
                    break;
                }
            }
        }
        double accumulated = s.phase + ratio;
        std::uint32_t crossing_index = 0;
        while (accumulated >= 1.0) {
            const double crossing = (1.0 - s.phase + crossing_index) / ratio;
            const double f = std::clamp(crossing, 0.0, 1.0);
            std::array<std::int16_t, 8> interpolated{};
            for (std::size_t lane = 0; lane < bus_count * 2; ++lane)
                interpolated[lane] = static_cast<std::int16_t>(std::clamp<long>(
                    std::lround(previous[lane] + (current[lane] - previous[lane]) * f), -32768, 32767));
            s.execute_dsp_frame(interpolated, serial_ports, bus_count, now - 1.0 + f);
            accumulated -= 1.0;
            ++crossing_index;
        }
        s.phase = accumulated;
        for (std::size_t lane = 0; lane < bus_count * 2; ++lane)
            s.previous_bus_inputs[lane] = current[lane];
        s.previous_bus_count = bus_count;
        for (std::size_t bus = 0; bus < bus_count; ++bus)
            s.previous_bus_ports[bus] = serial_ports[bus];
        s.host_frame_time = now;
        float left = 0.0f, right = 0.0f;
        s.render_at(now - output_latency, left, right);
        output[2 * i] = left;
        output[2 * i + 1] = right;
    }
    s.status.processed_dsp_frames = s.dsp_frames;
    s.status.scheduled_writes_applied = s.applied_writes;
    s.status.code = StatusCode::Ready;
    return true;
}

RuntimeRealtimeStatus FactoryRuntime::getRealtimeStatus() const noexcept {
    const auto& status = impl_->status;
    return {status.code, status.processed_dsp_frames, status.parameter_write_generation,
            status.parameter_write_applied_generation, status.parameter_writes_pending,
            status.firmware_writes_pending, status.initialization_schedule_complete,
            status.last_parameter_write_applied};
}

RuntimeStatus FactoryRuntime::getStatus() const noexcept {
    RuntimeStatus result = impl_->status;
    result.message = impl_->message;
    return result;
}

} // namespace trollfx::es5510

#if defined(TROLLFX_SIMULATOR_TRACE)
struct TROLLfxSimTraceWrite {
    std::uint64_t sequence;
    std::uint64_t dsp_frame;
    std::uint32_t slot;
    std::uint32_t gpr;
    std::uint32_t value24;
};

extern "C" __attribute__((visibility("default")))
std::uint64_t TROLLfx_SimTraceLatest() noexcept {
    return trollfx::es5510::g_simulator_trace_latest.load(std::memory_order_acquire);
}

extern "C" __attribute__((visibility("default")))
std::size_t TROLLfx_SimTraceCopy(std::uint64_t after, TROLLfxSimTraceWrite* out,
                                 std::size_t capacity) noexcept {
    if (!out || !capacity) return 0;
    using namespace trollfx::es5510;
    const auto latest = g_simulator_trace_latest.load(std::memory_order_acquire);
    const auto earliest = latest > kSimulatorTraceCapacity ? latest - kSimulatorTraceCapacity + 1 : 1;
    const auto first = std::max(after + 1, earliest);
    std::size_t copied = 0;
    for (auto seq = first; seq <= latest && copied < capacity; ++seq) {
        auto& cell = g_simulator_trace[(seq - 1) % kSimulatorTraceCapacity];
        if (cell.sequence.load(std::memory_order_acquire) != seq) continue;
        TROLLfxSimTraceWrite row{seq, cell.dsp_frame.load(std::memory_order_relaxed),
            cell.slot.load(std::memory_order_relaxed), cell.gpr.load(std::memory_order_relaxed),
            cell.value24.load(std::memory_order_relaxed)};
        if (cell.sequence.load(std::memory_order_acquire) == seq) out[copied++] = row;
    }
    return copied;
}

extern "C" __attribute__((visibility("default")))
void TROLLfx_SimTraceReset() noexcept {
    for (auto& cell : trollfx::es5510::g_simulator_trace)
        cell.sequence.store(0, std::memory_order_relaxed);
    trollfx::es5510::g_simulator_trace_latest.store(0, std::memory_order_release);
}
#endif

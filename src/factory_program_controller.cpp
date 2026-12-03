#include "trollfx/factory_program_controller.hpp"
#include "trollfx/fx_unit_routing.hpp"
#include "trollfx/original_parameter_conversion.hpp"

#include "trollfx/stereo_insert_adapter.hpp"
#include "trollfx/es5510_hall_v02_maps.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace trollfx::es5510 {
namespace {
constexpr std::size_t kMaximumMappedWrites = EffectRegistry::kMaxFirmwareEvents;
// Eight-voice chorus and dual-section guitar filters need eight ordered writes.
constexpr std::size_t kMaximumEncodedWrites = 8;
static_assert(kMaximumEncodedWrites <= kMaximumMappedWrites);
}

struct FactoryProgramController::Impl {
    FactoryRuntime runtime;
    std::atomic<bool> ready{false};
    std::atomic<float> wet{0.35f};
    double host_rate_hz = 48000.0;
    std::uint32_t latency_frames = 2;
    std::array<std::array<float, 64>, 2> dry_delay{};
    std::size_t dry_position = 0;
    const FactoryMappedParameter* mappings = nullptr;
    std::size_t mapping_count = 0;
    std::array<std::uint8_t, 4> input_bus_ports{};
    std::size_t input_bus_count = 0;
    bool production_routing = false;
    bool configure_production_route(const ValidatedEffectPackage& package) noexcept {
        if(!production_routing) return true;
        const auto& d=package.descriptor;
        const auto route=fx_unit::production_input_ports(d.slot,d.routing.input_port,d.routing.output_port,d.routing.host_serial_mode);
        if(!route.count) return false;
        input_bus_count=route.count;
        std::copy_n(route.ports.begin(),route.count,input_bus_ports.begin());
        for(auto& level:input_bus_levels) level.store(100,std::memory_order_relaxed);
        for(auto& solo:input_bus_solos) solo.store(false,std::memory_order_relaxed);
        return true;
    }
    std::array<std::atomic<std::int32_t>, 4> input_bus_levels{};
    std::array<std::atomic<bool>, 4> input_bus_solos{};
    struct ParameterState {
        std::atomic<std::int32_t> target{0};
        std::int32_t applied = 0;
    };
    // Allocated once at construction; no per-block allocation or fixed parameter cap.
    std::unique_ptr<ParameterState[]> parameters;
    std::size_t next_parameter = 0;
    bool write_pending = false;
    std::size_t pending_parameter = 0;
    std::int32_t pending_value = 0;
    std::uint64_t pending_generation = 0;
    bool hall_compatibility = false;
    bool hall_lfd_reapply = false;
    std::uint8_t hall_lfd_high = 8;

    // For raw-enabled mappings target/applied store the raw value directly.
    // All other mappings retain the legacy display-domain behavior.
    static int factory_value(const FactoryMappedParameter& m) noexcept {
        if (!m.original_raw_domain) return m.default_value;
        if (m.factory_raw != INT32_MIN) return m.factory_raw;
        return original_parameter::assign_display(0,m.default_value,m.minimum<0);
    }
    static bool valid_raw_value(const FactoryMappedParameter& m,int raw) noexcept {
        if (!m.original_raw_domain || !original_parameter::valid_raw(raw,m.minimum<0)) return false;
        const auto d=original_parameter::display(raw);
        return d>=m.minimum && d<=m.maximum;
    }

    Impl(const FactoryMappedParameter* definitions, std::size_t count,
         const std::uint8_t* serial_ports = nullptr, std::size_t bus_count = 0)
        : mappings(definitions), mapping_count(count),
          parameters(definitions && count ? std::make_unique<ParameterState[]>(count) : nullptr) {
        if (serial_ports && bus_count <= input_bus_ports.size()) {
            input_bus_count = bus_count;
            std::copy(serial_ports, serial_ports + bus_count, input_bus_ports.begin());
        }
        for (auto& level : input_bus_levels) level.store(100, std::memory_order_relaxed);
        for (auto& solo : input_bus_solos) solo.store(false, std::memory_order_relaxed);
        if (!parameters) return;
        for (std::size_t i = 0; i < mapping_count; ++i) {
            parameters[i].target.store(factory_value(mappings[i]), std::memory_order_relaxed);
            parameters[i].applied = factory_value(mappings[i]);
        }
    }

    std::size_t find_mapping(std::string_view id) const noexcept {
        for (std::size_t i = 0; i < mapping_count; ++i)
            if (mappings[i].id == id) return i;
        return mapping_count;
    }

    bool valid_mappings() const noexcept {
        if (input_bus_count > input_bus_ports.size()) return false;
        for (std::size_t i = 0; i < input_bus_count; ++i) {
            if (input_bus_ports[i] > 3) return false;
            for (std::size_t j = 0; j < i; ++j)
                if (input_bus_ports[j] == input_bus_ports[i]) return false;
        }
        if (mapping_count && (!mappings || !parameters)) return false;
        for (std::size_t i = 0; i < mapping_count; ++i) {
            const auto& m = mappings[i];
            if(m.rotor_operand){
                if(m.rotor_operand>4 || m.id.empty() || m.label.empty() || m.minimum!=0 ||
                   m.maximum!=(m.rotor_operand==4?1:99) || m.default_value<0 || m.default_value>m.maximum ||
                   m.encoder || m.transition_encoder || m.coupled_encoder || m.points || m.point_count ||
                   (m.rotor_operand!=4 && (!m.original_raw_domain || !valid_raw_value(m,factory_value(m)) || original_parameter::display(factory_value(m))!=m.default_value)))return false;
                for(std::size_t j=i+1;j<mapping_count;++j)if(m.id==mappings[j].id||m.rotor_operand==mappings[j].rotor_operand)return false;
                continue;
            }
            const unsigned encoder_count = unsigned(m.encoder != nullptr) +
                unsigned(m.transition_encoder != nullptr) + unsigned(m.coupled_encoder != nullptr);
            const bool has_encoder = encoder_count != 0;
            if (encoder_count > 1) return false;
            const auto peer = m.coupled_encoder ? find_mapping(m.coupled_peer_id) : mapping_count;
            if (m.coupled_encoder && (peer >= mapping_count || peer == i ||
                !mappings[peer].coupled_encoder || mappings[peer].coupled_peer_id != m.id ||
                mappings[peer].original_raw_domain != m.original_raw_domain)) return false;
            if (m.original_raw_domain && (!has_encoder || m.minimum < -99 || m.maximum > 99 ||
                !valid_raw_value(m,factory_value(m)) ||
                original_parameter::display(factory_value(m)) != m.default_value)) return false;
            if (m.id.empty() || m.label.empty() || m.minimum > m.maximum ||
                m.default_value < m.minimum || m.default_value > m.maximum ||
                (has_encoder ? (m.points || m.point_count != 0 ||
                                (m.encoder && m.transition_encoder))
                           : (!m.points || m.point_count != static_cast<std::size_t>(m.maximum - m.minimum + 1)))) return false;
            if (has_encoder) {
                std::array<ParameterPoint::RegisterWrite, kMaximumEncodedWrites> encoded{};
                std::size_t count = 0;
                const bool ok = m.coupled_encoder
                    ? m.coupled_encoder(factory_value(m), factory_value(mappings[peer]),
                                        encoded.data(), encoded.size(), count)
                    : m.transition_encoder
                    ? m.transition_encoder(factory_value(m), factory_value(m),
                                           encoded.data(), encoded.size(), count)
                    : m.encoder(factory_value(m), encoded.data(), encoded.size(), count);
                if (!ok ||
                    count == 0 || count > encoded.size()) return false;
                for (std::size_t k = 0; k < count; ++k)
                    if (encoded[k].gpr >= 0xc0 || encoded[k].value24 > 0xffffffu) return false;
            }
            if (has_encoder) {
                for (std::size_t j = i + 1; j < mapping_count; ++j)
                    if (m.id == mappings[j].id) return false;
                continue;
            }
            for (std::size_t j = 0; j < m.point_count; ++j) {
                const auto& p = m.points[j];
                if (p.value != m.minimum + static_cast<std::int32_t>(j) ||
                    !p.writes || p.write_count == 0 || p.write_count > kMaximumMappedWrites) return false;
                for (std::size_t k = 0; k < p.write_count; ++k)
                    if (p.writes[k].gpr >= 0xc0 || p.writes[k].value24 > 0xffffffu) return false;
            }
            for (std::size_t j = i + 1; j < mapping_count; ++j)
                if (m.id == mappings[j].id) return false;
        }
        return true;
    }

    void reset_mapping_state() noexcept {
        write_pending = false;
        pending_generation = 0;
        next_parameter = 0;
        hall_lfd_reapply = false;
        hall_lfd_high = 8;
        for (std::size_t i = 0; i < mapping_count; ++i)
            parameters[i].applied = factory_value(mappings[i]);
    }

    void service_parameter_writes() noexcept {
        // Snapshot CPU targets before DSP frames. No fake GPR writes.
        int rotor_values[4]{};unsigned rotor_mask=0;
        for(std::size_t i=0;i<mapping_count;++i)if(mappings[i].rotor_operand){
            const unsigned n=mappings[i].rotor_operand-1;
            rotor_values[n]=parameters[i].target.load(std::memory_order_acquire);rotor_mask|=1u<<n;
        }
        if(rotor_mask==15)runtime.setRotorOperands(rotor_values[0],rotor_values[1],rotor_values[2],rotor_values[3]!=0);
        const auto status = runtime.getRealtimeStatus();
        if (write_pending && status.parameter_write_applied_generation >= pending_generation) {
            parameters[pending_parameter].applied = pending_value;
            write_pending = false;
        }
        if (write_pending || status.parameter_writes_pending != 0) return;
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
        if (hall_compatibility) {
            if (!status.initialization_schedule_complete) return;
            const auto state = runtime.getStatus();
            const auto di = find_mapping("decay"), li = find_mapping("lf");
            if (state.hall_decay_step_available && di < mapping_count && li < mapping_count) {
                const int decay = parameters[di].target.load(std::memory_order_acquire);
                const int lf = parameters[li].target.load(std::memory_order_acquire);
                if (decay != state.hall_decay_display_value) {
                    // Use the original direction-sensitive raw editor path, including
                    // duplicate display codes, rather than reverse-guessing a raw code.
                    if (runtime.setHallDecayDisplayValue(decay,status.processed_dsp_frames)) {
                        write_pending=true;pending_parameter=di;pending_value=decay;
                        pending_generation=runtime.getRealtimeStatus().parameter_write_generation;
                        hall_lfd_reapply=true;
                    }
                    return;
                }
                parameters[di].applied=decay;
                if (lf != parameters[li].applied || hall_lfd_reapply) {
                    const auto row=std::size_t(lf+99);
                    const auto high=lf==parameters[li].applied ? hall_lfd_high :
                        (lf>parameters[li].applied ? hall_v02_maps::kLfdHighUp[row] :
                                                      hall_v02_maps::kLfdHighDown[row]);
                    // The recovered LF sweep at raw DECAY 52 is bounded to
                    // signed offsets [-52,+75]. The original decay routine also
                    // limits its default positive offset to 127-raw. Until other
                    // raw-decay sweeps are recovered, use the same conservative
                    // combined 7-bit coefficient bound for the listening pilot.
                    const int raw=state.hall_decay_raw_code;
                    const int signed_high=high>=128?int(high)-256:int(high);
                    const auto bounded=std::clamp(signed_high,-raw,127-raw);
                    const ParameterPoint::RegisterWrite w{0x5b,
                        ((std::uint32_t(bounded)&0xffu)<<16)|std::uint32_t(raw)};
                    if (runtime.setRegisterGroup(&w,1,status.processed_dsp_frames)) {
                        write_pending=true;pending_parameter=li;pending_value=lf;
                        pending_generation=runtime.getRealtimeStatus().parameter_write_generation;
                        hall_lfd_high=std::uint8_t(high);
                        hall_lfd_reapply=false;
                    }
                    return;
                }
            } else {
                // An unfamiliar checkpoint must not freeze every other parameter.
                // Keep the pre-existing generic mapping fallback for this package.
                hall_compatibility=false;
            }
        }
#endif
        for (std::size_t offset = 0; offset < mapping_count; ++offset) {
            const auto i = (next_parameter + offset) % mapping_count;
            const auto target = parameters[i].target.load(std::memory_order_acquire);
            if (target == parameters[i].applied) continue;
            const auto& mapping = mappings[i];
            if(mapping.rotor_operand){parameters[i].applied=target;continue;}
            if (hall_compatibility && (mapping.id=="decay" || mapping.id=="lf")) continue;
            const ParameterPoint::RegisterWrite* writes = nullptr;
            std::size_t write_count = 0;
            std::array<ParameterPoint::RegisterWrite, kMaximumEncodedWrites> encoded{};
            if (mapping.encoder || mapping.transition_encoder || mapping.coupled_encoder) {
                const auto peer = mapping.coupled_encoder
                    ? find_mapping(mapping.coupled_peer_id) : mapping_count;
                if (mapping.coupled_encoder && peer >= mapping_count) continue;
                const bool ok = mapping.coupled_encoder
                    ? mapping.coupled_encoder(target, parameters[peer].applied,
                                               encoded.data(), encoded.size(), write_count)
                    : mapping.transition_encoder
                    ? mapping.transition_encoder(target, parameters[i].applied,
                                                 encoded.data(), encoded.size(), write_count)
                    : mapping.encoder(target, encoded.data(), encoded.size(), write_count);
                if (!ok || write_count == 0 || write_count > encoded.size()) continue;
                writes = encoded.data();
            } else {
                const auto point_index = static_cast<std::size_t>(target - mapping.minimum);
                if (point_index >= mapping.point_count) continue;
                const auto& point = mapping.points[point_index];
                writes = point.writes;
                write_count = point.write_count;
            }
            const auto frame = status.processed_dsp_frames;
            if (runtime.setRegisterGroup(writes, write_count, frame, mapping.id=="feedback")) {
                write_pending = true;
                pending_parameter = i;
                pending_value = target;
                next_parameter = (i + 1) % mapping_count;
                pending_generation = runtime.getRealtimeStatus().parameter_write_generation;
                break;
            }
        }
    }
};

FactoryProgramController::FactoryProgramController() : impl_(new Impl(nullptr, 0)) {}
FactoryProgramController::FactoryProgramController(const FactoryMappedParameter* mappings,
                                                   std::size_t mapping_count)
    : impl_(new Impl(mappings, mapping_count)) {}
FactoryProgramController::FactoryProgramController(const FactoryMappedParameter* mappings,
        std::size_t mapping_count, const std::uint8_t* input_bus_serial_ports,
        std::size_t input_bus_count)
    : impl_(new Impl(mappings, mapping_count, input_bus_serial_ports, input_bus_count)) {}
FactoryProgramController::~FactoryProgramController() = default;
FactoryProgramController::FactoryProgramController(FactoryProgramController&&) noexcept = default;
FactoryProgramController& FactoryProgramController::operator=(FactoryProgramController&&) noexcept = default;

bool FactoryProgramController::prepareHallCompatibility(const ValidatedEffectPackage& package,
                                                         double host_rate_hz) {
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
    auto& s = *impl_;
    s.hall_compatibility=false;
    if (package.descriptor.slot!=1 || package.descriptor.factory_variation!=1 ||
        !std::isfinite(host_rate_hz) || host_rate_hz<8000.0 || host_rate_hz>192000.0 ||
        s.find_mapping("decay")>=s.mapping_count || s.find_mapping("lf")>=s.mapping_count ||
        !s.valid_mappings() || !s.runtime.loadEffect(package,RateMode::Experimental48000)) {
        s.ready.store(false,std::memory_order_release);return false;
    }
    s.host_rate_hz=host_rate_hz;
    s.latency_frames=static_cast<std::uint32_t>(std::ceil(host_rate_hz/48000.0)+1.0);
    if(s.latency_frames>=s.dry_delay[0].size()){
        s.ready.store(false,std::memory_order_release);return false;
    }
    for(auto& channel:s.dry_delay)channel.fill(0.0f);
    s.dry_position=0;
    s.reset_mapping_state();
    s.hall_compatibility=true;
    s.ready.store(true,std::memory_order_release);
    return true;
#else
    return prepare(package,host_rate_hz);
#endif
}

void FactoryProgramController::enableProductionRouting() noexcept { impl_->production_routing=true; }

bool FactoryProgramController::prepare(const ValidatedEffectPackage& package, double host_rate_hz) {
    auto& s = *impl_;
    s.hall_compatibility=false;
    if (!std::isfinite(host_rate_hz) || host_rate_hz < 8000.0 || host_rate_hz > 192000.0 ||
        !s.configure_production_route(package) || !s.valid_mappings() ||
        !s.runtime.loadEffect(package, RateMode::FactoryReference)) {
        s.ready.store(false, std::memory_order_release);
        return false;
    }
    s.host_rate_hz = host_rate_hz;
    s.latency_frames = static_cast<std::uint32_t>(
        std::ceil(host_rate_hz / package.descriptor.factory_reference_rate_hz) + 1.0);
    if (s.latency_frames >= s.dry_delay[0].size()) {
        s.ready.store(false, std::memory_order_release);
        return false;
    }
    for (auto& channel : s.dry_delay) channel.fill(0.0f);
    s.dry_position = 0;
    s.reset_mapping_state();
    s.ready.store(true, std::memory_order_release);
    return true;
}

bool FactoryProgramController::prepare(
    const ValidatedEffectPackage& package,
    std::shared_ptr<const es5510_capture::State> checkpoint, double host_rate_hz) {
    auto& s = *impl_;
    s.hall_compatibility=false;
    if (!std::isfinite(host_rate_hz) || host_rate_hz < 8000.0 || host_rate_hz > 192000.0 ||
        !s.configure_production_route(package) || !s.valid_mappings() ||
        !s.runtime.loadEffect(package, std::move(checkpoint), RateMode::FactoryReference)) {
        s.ready.store(false, std::memory_order_release);
        return false;
    }
    s.host_rate_hz = host_rate_hz;
    s.latency_frames = static_cast<std::uint32_t>(
        std::ceil(host_rate_hz / package.descriptor.factory_reference_rate_hz) + 1.0);
    if (s.latency_frames >= s.dry_delay[0].size()) {
        s.ready.store(false, std::memory_order_release);
        return false;
    }
    for (auto& channel : s.dry_delay) channel.fill(0.0f);
    s.dry_position = 0;
    s.reset_mapping_state();
    s.ready.store(true, std::memory_order_release);
    return true;
}

bool FactoryProgramController::setParameter(std::string_view id, std::int32_t value) noexcept {
    auto& s = *impl_;
    if (id == "mix" && value >= 0 && value <= 100) {
        setMix(static_cast<float>(value));
        return true;
    }
    if (s.mapping_count && (!s.mappings || !s.parameters)) return false;
    for (std::size_t i = 0; i < s.mapping_count; ++i) {
        const auto& mapping = s.mappings[i];
        if (mapping.id != id) continue;
        if (value < mapping.minimum || value > mapping.maximum) return false;
        auto& target=s.parameters[i].target;
        if (mapping.original_raw_domain) {
            auto previous=target.load(std::memory_order_acquire);
            do {
                const auto raw=original_parameter::assign_display(previous,value,mapping.minimum<0);
                if (raw==previous) return true;
                if (target.compare_exchange_weak(previous,raw,std::memory_order_acq_rel,
                                                std::memory_order_acquire)) return true;
            } while(true);
        }
        target.store(value, std::memory_order_release);
        return true;
    }
    return false;
}

bool FactoryProgramController::setRawParameter(std::string_view id,std::int32_t raw) noexcept {
    auto& s=*impl_;
    const auto i=s.find_mapping(id);
    if(i>=s.mapping_count || !s.parameters || !s.valid_raw_value(s.mappings[i],raw)) return false;
    s.parameters[i].target.store(raw,std::memory_order_release);
    return true;
}

bool FactoryProgramController::getRawParameter(std::string_view id,std::int32_t& raw) const noexcept {
    const auto& s=*impl_;
    const auto i=s.find_mapping(id);
    if(i>=s.mapping_count || !s.parameters || !s.mappings[i].original_raw_domain) return false;
    raw=s.parameters[i].target.load(std::memory_order_acquire);
    return true;
}

bool FactoryProgramController::refreshInitialParameter(std::string_view id) noexcept {
    auto& s = *impl_;
    const auto index=s.find_mapping(id);
    if(index>=s.mapping_count || !s.parameters || !s.mappings[index].encoder) return false;
    // Raw-enabled mappings must not overwrite authentic factory initialization.
    if(s.mappings[index].original_raw_domain) return true;
    s.parameters[index].applied=s.mappings[index].minimum-1;
    return true;
}

bool FactoryProgramController::setProductionSend(std::size_t bus,std::int32_t percent) noexcept {
    auto& s=*impl_;
    if(bus>=3||percent<0||percent>100)return false;
    constexpr std::uint8_t ports[]{0,2,3};
    for(std::size_t i=0;i<s.input_bus_count;++i)if(s.input_bus_ports[i]==ports[bus]){
        s.input_bus_levels[i].store(percent,std::memory_order_release);return true;
    }
    return false;
}

bool FactoryProgramController::setInputBusLevel(std::size_t bus, std::int32_t percent) noexcept {
    if (impl_->production_routing) return true; // legacy host state cannot override factory routing
    if (bus >= impl_->input_bus_count || percent < 0 || percent > 100) return false;
    impl_->input_bus_levels[bus].store(percent, std::memory_order_release);
    return true;
}

bool FactoryProgramController::setInputBusSolo(std::size_t bus, bool enabled) noexcept {
    if (impl_->production_routing) return true; // no external solo in production
    if (bus >= impl_->input_bus_count) return false;
    impl_->input_bus_solos[bus].store(enabled, std::memory_order_release);
    return true;
}

void FactoryProgramController::setMix(float wet_percent) noexcept {
    const float wet = std::isfinite(wet_percent)
        ? std::clamp(wet_percent / 100.0f, 0.0f, 1.0f) : 0.0f;
    impl_->wet.store(wet, std::memory_order_relaxed);
}

bool FactoryProgramController::reset() noexcept {
    auto& s = *impl_;
    if (!s.ready.load(std::memory_order_acquire) || !s.runtime.reset()) return false;
    for (auto& channel : s.dry_delay) channel.fill(0.0f);
    s.dry_position = 0;
    s.reset_mapping_state();
    return true;
}

void FactoryProgramController::process(const float* const* inputs, float* const* outputs,
                                       std::size_t frames) noexcept {
    auto& s = *impl_;
    if (s.ready.load(std::memory_order_acquire)) s.service_parameter_writes();
    if (s.input_bus_count) {
        std::array<float, 4> levels{};
        std::array<bool, 4> solos{};
        for (std::size_t i = 0; i < s.input_bus_count; ++i) {
            levels[i] = static_cast<float>(s.input_bus_levels[i].load(std::memory_order_acquire)) / 100.0f;
            solos[i] = s.input_bus_solos[i].load(std::memory_order_acquire);
        }
        process_stereo_insert_buses(s.runtime, s.ready.load(std::memory_order_acquire),
            s.host_rate_hz, s.latency_frames, s.wet.load(std::memory_order_relaxed),
            inputs, outputs, frames, s.input_bus_ports.data(), s.input_bus_count,
            levels.data(), solos.data(), s.dry_delay, s.dry_position,
            s.production_routing && !s.hall_compatibility);
    } else {
        process_stereo_insert(s.runtime, s.ready.load(std::memory_order_acquire),
            s.host_rate_hz, s.latency_frames, s.wet.load(std::memory_order_relaxed),
            inputs, outputs, frames, s.dry_delay, s.dry_position);
    }
}

RuntimeRealtimeStatus FactoryProgramController::getRealtimeStatus() const noexcept {
    return impl_->runtime.getRealtimeStatus();
}

} // namespace trollfx::es5510

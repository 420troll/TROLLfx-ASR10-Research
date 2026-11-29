// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 TROLLfx contributors
#include "mpc_plugin.h"
#include "ES5510DSPBackend.h"
#include "ES5510FactoryPackageProvider.h"
#if defined(TROLLFX_VST2_TEST_API)
#include "ASR10VST2TestAPI.h"
#endif
#include "trollfx/es5510_factory_parameter_control_v01.hpp"
#include "trollfx/es5510_factory_parameter_discovery_v02.hpp"
#include "trollfx/es5510_factory_editor_v03.hpp"
#include "trollfx/es5510_factory_editor_v04.hpp"
#include "trollfx/es5510_hall_decay_control.hpp"
#include "trollfx/es5510_hall_v02_maps.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <iterator>
#include <string>
#include <vector>

namespace {
constexpr const auto& kEffectNames = trollfx::es5510::factory_editor_v03::kEffectNames;

std::size_t verifiedControlCount(std::uint8_t slot) noexcept;

std::vector<std::string> effectChoices(const IValidatedFactoryPackageProvider* provider) {
    std::vector<std::string> choices;
    choices.reserve(50);
    for (std::uint8_t slot = 1; slot <= 50; ++slot) {
        const bool available = provider && provider->package_for_slot(slot);
        const auto controls = verifiedControlCount(slot);
        choices.emplace_back(std::string(kEffectNames[slot - 1]) +
                             (available ? "  [READY]" : "  [UNAVAILABLE]") +
                             (controls ? "  [" + std::to_string(controls) + " EDIT]" : "  [NO EDIT]"));
    }
    return choices;
}

std::vector<std::string> numericChoices(int first, int second) {
    return {std::to_string(first) + " BUS", std::to_string(second) + " BUS"};
}

std::vector<std::string> hallDecayDisplayChoices() {
    std::vector<std::string> choices;
    choices.reserve(100);
    for (int value = 0; value <= 99; ++value) choices.emplace_back(std::to_string(value));
    return choices;
}

std::vector<std::string> hallIntegerChoices(int first, int last, bool signed_text=false,
                                             const char* suffix="") {
    std::vector<std::string> choices;
    choices.reserve(static_cast<std::size_t>(last-first+1));
    for (int value=first; value<=last; ++value) {
        std::string label;
        if (signed_text && value>=0) label="+";
        label += std::to_string(value);
        label += suffix;
        choices.push_back(std::move(label));
    }
    return choices;
}

const IValidatedFactoryPackageProvider* resolveProvider() {
    const auto* injected = TROLLfx_GetValidatedFactoryPackageProvider();
    return injected ? injected : TROLLfx_GetProductionFactoryPackageProvider();
}

int choiceAt(const mpc::Plugin& plugin, int index) noexcept {
    return plugin.getInt(index);
}

using trollfx::es5510::factory_editor_v03::FactoryControl;
constexpr const auto& kFactoryControls = trollfx::es5510::factory_editor_v03::kControls;
constexpr std::size_t kLegacyControlCount = trollfx::es5510::factory_editor_v03::kLegacyControlCount;
constexpr std::size_t kV2ControlCount = std::size(kFactoryControls) - kLegacyControlCount;
constexpr const auto& kV4Controls = trollfx::es5510::factory_editor_v04::kControls;
constexpr std::size_t kV4ControlCount = std::size(kV4Controls);
constexpr std::size_t kDynamicEditSlotCount = 8;
constexpr std::size_t editBankCountForControls(std::size_t count) noexcept {
    return count <= kDynamicEditSlotCount ? 1 :
        (count + kDynamicEditSlotCount - 1) / kDynamicEditSlotCount;
}

const trollfx::es5510::factory_editor_v04::Control* dynamicEditControl(
    std::uint8_t slot, std::size_t ordinal) noexcept {
    for (const auto& control : kV4Controls) {
        if (control.slot != slot) continue;
        if (ordinal-- == 0) return &control;
    }
    return nullptr;
}

std::size_t dynamicEditControlCount(std::uint8_t slot) noexcept {
    std::size_t count = 0;
    for (const auto& control : kV4Controls) count += control.slot == slot ? 1u : 0u;
    return count;
}

std::size_t dynamicEditBankCount(std::uint8_t slot) noexcept {
    return editBankCountForControls(dynamicEditControlCount(slot));
}

std::vector<std::string> dynamicEditBankChoices() {
    std::size_t max_banks = 2;
    for (std::uint8_t slot = 1; slot <= 50; ++slot)
        max_banks = std::max(max_banks, dynamicEditBankCount(slot));
    std::vector<std::string> choices;
    choices.reserve(max_banks);
    for (std::size_t i = 0; i < max_banks; ++i)
        choices.emplace_back("EDIT " + std::to_string(i + 1));
    return choices;
}

std::size_t verifiedControlCount(std::uint8_t slot) noexcept {
    std::size_t count = 0;
    for (const auto& control : kFactoryControls) count += control.slot == slot ? 1u : 0u;
    return count;
}

const trollfx::es5510::VerifiedParameterDefinition* findParameter(
    const IValidatedFactoryPackageProvider* provider, std::uint8_t slot, const char* id) noexcept {
    const auto* package = provider ? provider->package_for_slot(slot) : nullptr;
    if (!package || !id) return nullptr;
    const auto& parameters = package->descriptor.parameters;
    const auto it = std::find_if(parameters.begin(), parameters.end(),
        [id](const auto& parameter) { return parameter.id == id; });
    return it == parameters.end() ? nullptr : &*it;
}

std::vector<std::string> parameterChoices(
    const IValidatedFactoryPackageProvider* provider, std::uint8_t slot,
    const char* id, bool& supported) {
    const bool has_package = provider && provider->package_for_slot(slot);
    const auto* parameter = findParameter(provider, slot, id);
    trollfx::es5510::EffectDescriptor fallback;
    if (!parameter && !has_package) {
        fallback.slot = slot;
        trollfx::es5510::parameter_discovery_v02::append_verified_parameters(fallback);
        const auto it = std::find_if(fallback.parameters.begin(), fallback.parameters.end(),
            [id](const auto& candidate) { return candidate.id == id; });
        if (it != fallback.parameters.end()) parameter = &*it;
    }
    supported = parameter && !parameter->verified_points.empty();
    if (!supported) return {"UNVERIFIED"};
    std::vector<std::string> choices;
    choices.reserve(parameter->verified_points.size() + 1);
    choices.emplace_back("UNCHANGED");
    for (const auto& point : parameter->verified_points) {
        choices.push_back(point.display_text.empty() ? std::to_string(point.display_value)
                                                     : point.display_text);
    }
    return choices;
}
} // namespace

class ASR10FXCollection final : public mpc::Plugin {
    enum ParamIndex { Fx = 0, Wet, In, Out, Bypass, Status,
                      LegacyBus1, LegacyBus2, HallBus1, HallBus2, Rom02Bus1, Rom02Bus2 };

    static mpc::PluginInfo makeInfo() {
        mpc::PluginInfo info;
        info.name = "TROLLfx ASR-10 HALL Reverb V0.3";
        info.vendor = "TROLLfx";
        info.uniqueId = MPC_FOURCC('T', 'R', 'V', '3');
        info.version = 300;
        info.isInstrument = false;
        info.numInputs = 2;
        info.numOutputs = 2;
        return info;
    }

public:
    ASR10FXCollection()
        : mpc::Plugin(makeInfo()), provider_(resolveProvider()),
          backend_(provider_) {
        applied_control_values_.fill(-1);
        using namespace mpc;
        addParam(choiceParam("effect_slot", "FX Slot", effectChoices(provider_), 0));
        addParam(floatParam("host_wet", "Mix", 0, 100, 35, "%", 0));
        addParam(floatParam("host_input_gain", "Input Gain", -24, 24, 0, "dB", 1));
        addParam(floatParam("host_output_gain", "Output Gain", -24, 24, 0, "dB", 1));
        addParam(boolParam("host_bypass", "Host Bypass", false));
        addParam(choiceParam("load_status", "Load Status",
            {"Package required", "Unavailable", "Ready", "Load failed", "Loading"}, 0));
        // Retain IDs and choice ordering from the previous candidate so saved
        // VST chunks remain readable. These legacy selectors are intentionally
        // absent from the skin; only the new verified controls affect DSP.
        addParam(choiceParam("reverb_bus1", "Reverb BUS1",
            {"HALL 28", "HALL 29", "ROM02 25", "ROM02 26"}, 0));
        addParam(choiceParam("reverb_bus2", "Reverb BUS2",
            {"HALL 28", "HALL 29", "ROM02 25", "ROM02 26"}, 0));
        addParam(choiceParam("hall_bus1", "REVERB MIX BUS1 (HALL)", numericChoices(28, 29), 0));
        addParam(choiceParam("hall_bus2", "REVERB MIX BUS2 (HALL)", numericChoices(28, 29), 0));
        addParam(choiceParam("rom02_bus1", "REVERB MIX BUS1 (44KHZ)", numericChoices(25, 26), 0));
        addParam(choiceParam("rom02_bus2", "REVERB MIX BUS2 (44KHZ)", numericChoices(25, 26), 0));
        for (std::size_t i = kLegacyControlCount; i < std::size(kFactoryControls); ++i) {
            const auto& control = kFactoryControls[i];
            bool supported = false;
            auto choices = parameterChoices(provider_, control.slot, control.id, supported);
            control_supported_[i - kLegacyControlCount] = supported;
            std::string id = "factory_";
            id += control.id;
            id += "_slot";
            id += std::to_string(control.slot);
            addParam(choiceParam(id.c_str(), control.label, std::move(choices), 0));
        }
        // V4 controls keep their existing IDs and indices. HALL DECAY retains
        // its stable index/ID/name but now presents the recovered display
        // range; its legacy chunk values are migrated in the VST dispatcher.
        for (const auto& control : kV4Controls) {
            std::vector<std::string> choices;
            const bool full_hall_decay = control.slot == 1 && std::string(control.id) == "decay_time";
            if (full_hall_decay) {
                choices = hallDecayDisplayChoices();
                hall_decay_full_range_parameter_index_ = control.parameter_index;
            } else {
                choices.reserve(control.point_count);
                for (std::size_t p = 0; p < control.point_count; ++p) choices.emplace_back(control.labels[p]);
            }
            addParam(choiceParam(control.parameter_id, control.host_name, std::move(choices),
                                full_hall_decay ? 40 : 0));
        }
        // V4.1 appends stable routing parameters after every existing ID. Their
        // names stay generic in the stock SDK; formatValue() supplies the active
        // factory label/value and the audio thread routes each slot by FX Slot.
        for (std::size_t i = 0; i < kDynamicEditSlotCount; ++i) {
            const auto number = std::to_string(i + 1);
            const auto id = "factory_edit_slot_" + number;
            const auto name = "EDIT SLOT " + number;
            edit_slot_parameter_indices_[i] = addParam(floatParam(id.c_str(), name.c_str(), 0.0f, 1.0f, 0.0f, "", 3));
        }
        edit_bank_parameter_index_ = addParam(choiceParam("factory_edit_bank", "EDIT BANK", dynamicEditBankChoices(), 0));
        for (std::size_t i = 0; i < kDynamicEditSlotCount; ++i) {
            const auto number = std::to_string(i + 1);
            const auto id = "edit_slot_" + number + "_available";
            const auto name = "SLOT " + number + " ON";
            auto available = boolParam(id.c_str(), name.c_str(), false);
            available.automatable = false;
            edit_slot_available_indices_[i] = addParam(available);
        }
        auto bank_available = boolParam("edit_bank_available", "BANK SELECT ON", false);
        bank_available.automatable = false;
        edit_bank_available_index_ = addParam(bank_available);
        // V0.2 appends experimental HALL editors after the complete V0.1 host
        // parameter list; no existing identity or index is changed.
        hall_parameter_indices_[0] = addParam(choiceParam("hall_low_freq_decay", "LOW FREQ DECAY",
            hallIntegerChoices(-99, 99, true), 105));
        // Qualify this duplicate source label so the generated SDK skin binds
        // the new HALL control (index 65), not the pre-existing hidden ROOM
        // parameter whose legacy display name is also simply "DIFFUSION".
        hall_parameter_indices_[1] = addParam(choiceParam("hall_diffusion", "DIFFUSION (HALL)",
            hallIntegerChoices(0, 99), 78));
        hall_parameter_indices_[2] = addParam(choiceParam("hall_hi_freq_damping", "HI FREQ DAMPING",
            hallIntegerChoices(0, 99), 31));
        hall_parameter_indices_[3] = addParam(choiceParam("hall_detune_rate", "DETUNE RATE",
            hallIntegerChoices(0, 99), 26));
        hall_parameter_indices_[4] = addParam(choiceParam("hall_detune_amount", "DETUNE AMT",
            hallIntegerChoices(0, 99), 9));
        hall_parameter_indices_[5] = addParam(choiceParam("hall_pre_delay", "PRE-DELAY TIME",
            hallIntegerChoices(0, 500, false, " ms"), 30));
        hall_applied_values_ = {{6, 78, 31, 26, 9, 30}};
        for (auto& changed : v4_control_changed_) changed.store(false, std::memory_order_relaxed);
        for (auto& changed : edit_slot_changed_) changed.store(false, std::memory_order_relaxed);
        for (auto& changed : hall_parameter_changed_) changed.store(false, std::memory_order_relaxed);
        refreshDynamicEditWorkspace(false);
    }

    // The stock SDK's setParameter callback sends non-finite normalized values
    // through clamp() (whose comparisons do not reject NaN). Keep the VST2
    // boundary safe while retaining the SDK's behavior for all finite values.
    void setVst2Parameter(int index, float normalized) noexcept {
        if (index < 0 || index >= numParams()) return;
        // Reject malformed host events without changing the current value.
        // In particular, a NaN must not propagate into effect selection,
        // modulation, wet/dry, or verified DSP routing.
        if (!std::isfinite(normalized)) return;
        for (std::size_t i = 0; i < kDynamicEditSlotCount; ++i) {
            if (index != edit_slot_parameter_indices_[i]) continue;
            const auto slot = static_cast<std::uint8_t>(std::clamp(getInt(Fx), 0, 49) + 1);
            const auto bank = static_cast<std::size_t>(std::clamp(getInt(edit_bank_parameter_index_), 0, 255));
            const auto* control = dynamicEditControl(slot, bank * kDynamicEditSlotCount + i);
            if (!control || control->point_count == 0 ||
                control->parameter_index == hall_decay_full_range_parameter_index_) return;
            break;
        }
        setNormalised(index, normalized);
    }

#if defined(TROLLFX_VST2_TEST_API)
    void testEnableRawOverride() noexcept {
        test_raw_override_.store(true, std::memory_order_release);
    }
    bool testSetHallRaw(int raw_code) noexcept {
        if (raw_code < 0 || raw_code > 127 ||
            !backend_.set_test_hall_raw(static_cast<std::uint8_t>(raw_code))) return false;
        test_raw_override_.store(true, std::memory_order_release);
        return true;
    }
    bool testRuntimeStatus(TROLLfxVst2RuntimeStatus& out) const noexcept {
        if (backend_.status() != ES5510BackendStatus::Ready) return false;
        const auto status = backend_.runtime_status();
        out.dsp_frames = status.processed_dsp_frames;
        out.writes_applied = status.scheduled_writes_applied;
        out.parameter_write_generation = status.parameter_write_generation;
        out.parameter_write_applied_generation = status.parameter_write_applied_generation;
        out.hall_decay_write_generation = status.hall_decay_write_generation;
        out.hall_decay_write_applied_generation = status.hall_decay_write_applied_generation;
        out.initialization_complete_frame = status.initialization_complete_frame;
        out.firmware_writes_pending = status.firmware_writes_pending;
        out.parameter_writes_pending = status.parameter_writes_pending;
        out.initialization_complete = status.initialization_schedule_complete;
        out.last_parameter_write_applied = status.last_parameter_write_applied;
        out.hall_state_provenance = static_cast<std::uint8_t>(status.hall_decay_state_provenance);
        out.hall_raw_code = status.hall_decay_raw_code;
        out.hall_display_value = status.hall_decay_display_value;
        out.factory_variation = status.factory_variation;
        return true;
    }
    int testStepHallDecay(int variation, int direction) noexcept {
        // Model the desktop controller's between-block state refresh before
        // admitting the next directional step.
        if (variation == 1) backend_.hall_decay_editor_state(1, 1);
        return static_cast<int>(backend_.step_hall_decay_time(1, static_cast<std::uint8_t>(variation), direction));
    }
    int testSetHallRawState(int variation, int raw_code) noexcept {
        if (raw_code < 0 || raw_code > 127) return static_cast<int>(trollfx::es5510::HallDecayAdapterResult::UnsupportedContext);
        if (variation == 1) backend_.hall_decay_editor_state(1, 1);
        const auto result = backend_.set_hall_decay_raw_code(
            1, static_cast<std::uint8_t>(variation), static_cast<std::uint8_t>(raw_code));
        if (result == trollfx::es5510::HallDecayAdapterResult::Pending) {
            const auto runtime = backend_.runtime_status();
            hall_decay_full_range_write_pending_ = true;
            hall_decay_full_range_pending_generation_ = runtime.hall_decay_write_generation;
            // The test-only raw selector represents a user edit; keep the
            // ordinary saved parameter record aligned with the selected code.
            if (variation == 1 && hall_decay_full_range_parameter_index_ >= 0)
                set(hall_decay_full_range_parameter_index_,
                    trollfx::es5510::os353::hall_decay_display_for_raw(static_cast<std::uint8_t>(raw_code)));
        }
        return static_cast<int>(result);
    }
#endif

    void prepare(double rate, int) override {
        const auto selected = static_cast<std::uint8_t>(std::clamp(getInt(Fx), 0, 49) + 1);
        backend_.prepare(selected, rate);
        applied_slot_ = 0;
    }

    void reset() override { applied_slot_ = 0; }

    void saveExtraState(std::vector<std::uint8_t>& out) override {
        // Versioned private extension in the SDK's existing MPCP v2 extra-state
        // area; the host chunk header and all original parameter records remain
        // byte-for-byte compatible. Raw identity distinguishes LCD duplicates.
        const bool valid = hall_saved_raw_valid_.load(std::memory_order_acquire);
        const bool full_control_used = hall_full_control_enabled_.load(std::memory_order_acquire);
        const std::uint8_t flags = static_cast<std::uint8_t>((valid ? 1 : 0) | (full_control_used ? 2 : 0));
        out.insert(out.end(), {'H', 'D', 'C', '1', 1, flags,
                               static_cast<std::uint8_t>(valid ? hall_saved_raw_.load(std::memory_order_acquire) : 0)});
    }

    void loadExtraState(const std::uint8_t* data, std::size_t size) override {
        if (!data || size != 7 || data[0] != 'H' || data[1] != 'D' ||
            data[2] != 'C' || data[3] != '1' || data[4] != 1 || (data[5] & ~3u) != 0 || data[6] > 127)
            return;
        const bool has_raw = (data[5] & 1u) != 0;
        const bool full_control_used = (data[5] & 2u) != 0;
        const int saved_display = hall_decay_full_range_parameter_index_ >= 0
            ? std::clamp(getInt(hall_decay_full_range_parameter_index_), 0, 99)
            : -1;
        const bool raw_matches_parameter = has_raw && saved_display >= 0 &&
            trollfx::es5510::os353::hall_decay_display_for_raw(data[6]) == saved_display;
        const bool raw_mismatch = has_raw && !raw_matches_parameter;
        const bool apply_saved_display = full_control_used || raw_mismatch;
        hall_full_control_enabled_.store(apply_saved_display, std::memory_order_release);
        if (raw_matches_parameter) {
            // The raw extension disambiguates duplicate display values only
            // when it represents the same saved host parameter. getChunk may
            // run before the queued register group applies, so an older raw
            // code must not replace the newer parameter value on reload.
            hall_restore_raw_.store(data[6], std::memory_order_release);
            hall_restore_pending_.store(true, std::memory_order_release);
            hall_decay_full_range_changed_.store(true, std::memory_order_release);
            hall_saved_raw_.store(data[6], std::memory_order_release);
            hall_saved_raw_valid_.store(true, std::memory_order_release);
        } else {
            hall_restore_pending_.store(false, std::memory_order_release);
            hall_saved_raw_valid_.store(false, std::memory_order_release);
            if (apply_saved_display) {
                hall_decay_full_range_changed_.store(true, std::memory_order_release);
                if (hall_decay_full_range_parameter_index_ >= 0)
                    hall_full_control_enabled_.store(true, std::memory_order_release);
            }
        }
    }

    bool migrateLegacyParameterState(std::uint32_t chunk_version, bool has_extra_state,
                                      const std::string& id, float& plain,
                                      float& normalised) override {
        if (has_extra_state || id != "factory_v4_slot1_decay_time") return false;
        // The pre-V1.1 choice parameter stored plain 0/1 and normalized 0/1
        // for displayed 40/41. New chunks always carry HDC1, so only an older
        // extension-free MPCP chunk can enter this explicit migration.
        if (chunk_version == 1) {
            if (plain != 0.0f && plain != 1.0f) return false;
        } else if (chunk_version == 2) {
            if ((plain != 0.0f && plain != 1.0f) || normalised != plain) return false;
        } else {
            return false;
        }
        plain = plain == 0.0f ? 40.0f : 41.0f;
        normalised = plain / 99.0f;
        hall_full_control_enabled_.store(true, std::memory_order_release);
        hall_decay_full_range_changed_.store(true, std::memory_order_release);
        hall_restore_raw_.store(plain == 40.0f ? 52 : 53, std::memory_order_release);
        hall_restore_pending_.store(true, std::memory_order_release);
        return true;
    }

    void parameterChanged(int index, float) override {
        if (syncing_edit_workspace_.load(std::memory_order_acquire)) return;
        for (std::size_t i=0; i<hall_parameter_indices_.size(); ++i) {
            if (hall_parameter_indices_[i] == index) {
                hall_parameter_changed_[i].store(true, std::memory_order_release);
                return;
            }
        }
        if (index == Fx) {
            refreshDynamicEditWorkspace(true);
            return;
        }
        if (index == hall_decay_full_range_parameter_index_) {
            // DECAY rewrites GPR 0x5B as part of its five-register group.
            // Preserve the selected LFD display value and reapply its captured
            // packed high byte after the DECAY group has drained.
            hall_parameter_changed_[0].store(true, std::memory_order_release);
            hall_lfd_reapply_requested_.store(true, std::memory_order_release);
            hall_decay_full_range_changed_.store(true, std::memory_order_release);
            hall_full_control_enabled_.store(true, std::memory_order_release);
            const auto selected = static_cast<std::uint8_t>(std::clamp(getInt(Fx), 0, 49) + 1);
            for (std::size_t i = 0; i < kV4ControlCount; ++i) {
                if (kV4Controls[i].parameter_index == index) {
                    v4_control_changed_[i].store(false, std::memory_order_release);
                    // Index 48 is the legacy EDIT SLOT 3 representation of
                    // this same HALL control. Keep its serialized/display
                    // mirror synchronized without allowing it to schedule a
                    // second DSP write or changing its public identity.
                    if (kV4Controls[i].slot == selected &&
                        !applying_routed_edit_slot_.load(std::memory_order_acquire)) {
                        for (std::size_t ordinal = 0; ordinal < kDynamicEditSlotCount; ++ordinal) {
                            if (dynamicEditControl(selected, ordinal) != &kV4Controls[i]) continue;
                            syncEditSlotFromControl(ordinal, kV4Controls[i]);
                            break;
                        }
                    }
                }
            }
            return;
        }
        if (index == edit_bank_parameter_index_) {
            refreshDynamicEditWorkspace(true);
            return;
        }
        for (std::size_t i = 0; i < kDynamicEditSlotCount; ++i) {
            if (edit_slot_parameter_indices_[i] == index) {
                edit_slot_changed_[i].store(true, std::memory_order_release);
                return;
            }
        }
        for (std::size_t i = 0; i < kV4ControlCount; ++i) {
            if (kV4Controls[i].parameter_index == index) {
                v4_control_changed_[i].store(true, std::memory_order_release);
                const auto selected = static_cast<std::uint8_t>(std::clamp(getInt(Fx), 0, 49) + 1);
                if (kV4Controls[i].slot == selected &&
                    !applying_routed_edit_slot_.load(std::memory_order_acquire)) {
                    for (std::size_t ordinal = 0; ordinal < kDynamicEditSlotCount; ++ordinal) {
                        if (dynamicEditControl(selected, ordinal) != &kV4Controls[i]) continue;
                        syncEditSlotFromControl(ordinal, kV4Controls[i]);
                        break;
                    }
                }
                return;
            }
        }
    }

    bool formatValue(int index, float plain, std::string& out) override {
        const auto status = backend_.status();
        if (index == Wet) {
            out = std::to_string(static_cast<int>(std::lround(plain))) + "%";
            return true;
        }
        if (index == In || index == Out) {
            char value[32];
            std::snprintf(value, sizeof(value), "%.1f dB", static_cast<double>(plain));
            out = value;
            return true;
        }
        if (index == Status) {
            switch (status) {
                case ES5510BackendStatus::NoProvider: out = "MISSING"; break;
                case ES5510BackendStatus::Unavailable: out = "UNAVAIL"; break;
                case ES5510BackendStatus::Loading: out = "LOADING"; break;
                case ES5510BackendStatus::Ready: out = "READY"; break;
                case ES5510BackendStatus::Failed: out = "LOAD ERR"; break;
            }
            return true;
        }
        for (std::size_t i = 0; i < kDynamicEditSlotCount; ++i) {
            if (index != edit_slot_parameter_indices_[i]) continue;
            const auto slot = static_cast<std::uint8_t>(std::clamp(getInt(Fx), 0, 49) + 1);
            const auto bank = static_cast<std::size_t>(std::clamp(getInt(edit_bank_parameter_index_), 0, 255));
            const auto* control = dynamicEditControl(slot, bank * kDynamicEditSlotCount + i);
            if (!control || control->point_count == 0) {
                out = "NO VERIFIED CONTROL";
                return true;
            }
            if (control->parameter_index == hall_decay_full_range_parameter_index_) {
                out = std::string("DECAY TIME 0-99: ") + std::to_string(getInt(control->parameter_index));
                return true;
            }
            const auto point = static_cast<std::size_t>(std::clamp(
                static_cast<int>(std::lround(plain * static_cast<float>(control->point_count - 1))),
                0, static_cast<int>(control->point_count - 1)));
            out = control->label;
            out += " ";
            for (std::size_t p = 0; p < control->point_count; ++p) {
                if (p) out += "/";
                out += control->labels[p];
            }
            out += ":";
            out += control->labels[point];
            return true;
        }
        if (index != Fx) return false;
        const int slot_index = std::clamp(static_cast<int>(plain), 0, 49);
        const auto slot = static_cast<std::uint8_t>(slot_index + 1);
        const auto* package = provider_ ? provider_->package_for_slot(slot) : nullptr;
        const char* state = "UNAVAILABLE";
        if (!provider_) state = "MISSING";
        else if (!package) state = "UNAVAILABLE";
        else if (status == ES5510BackendStatus::Loading) state = "LOADING";
        else if (status == ES5510BackendStatus::Failed) state = "FAILED";
        else if (backend_.active_slot() == slot && status == ES5510BackendStatus::Ready)
            state = "READY";
        else state = "SELECTED";
        out = std::string(kEffectNames[slot_index]) + " / " + state;
        return true;
    }

    void process(mpc::ProcessContext& context) override {
        const auto selected = static_cast<std::uint8_t>(std::clamp(getInt(Fx), 0, 49) + 1);
        backend_.request_effect(selected);
        backend_.set_mix(get(Wet) / 100.0f, get(In), get(Out), getInt(Bypass) != 0);

        // Parameter controls are consumed on the owning audio thread and only
        // after the target package has become active. setRegister is bounded,
        // frame-scheduled, and does not allocate.
        const auto active = backend_.active_slot();
        if (active != applied_slot_) {
            applied_slot_ = active;
            applied_control_values_.fill(-1);
            hall_parameter_pending_.fill(false);
            hall_pending_generations_.fill(0);
            hall_lfd_applied_high_byte_ = 8;
            hall_lfd_reapply_requested_.store(false, std::memory_order_release);
            for (std::size_t i=0; i<hall_applied_values_.size(); ++i) {
                hall_applied_values_[i]=hall_default_values_[i];
                const int target=hallDisplayValue(i);
                hall_parameter_changed_[i].store(target!=hall_default_values_[i], std::memory_order_release);
            }
            hall_decay_restore_waiting_applied_ = false;
            hall_decay_full_range_write_pending_ = false;
            hall_decay_full_range_pending_generation_ = 0;
            hall_decay_full_range_applied_display_ = -1;
            if (active == 1 && !hall_restore_pending_.load(std::memory_order_acquire) &&
                hall_saved_raw_valid_.load(std::memory_order_acquire)) {
                hall_restore_raw_.store(hall_saved_raw_.load(std::memory_order_acquire), std::memory_order_release);
                hall_restore_pending_.store(true, std::memory_order_release);
            }
        }
#if defined(TROLLFX_VST2_TEST_API)
        const bool test_raw_override = test_raw_override_.load(std::memory_order_acquire);
#else
        constexpr bool test_raw_override = false;
#endif
        if (!test_raw_override) {
            applyVerifiedControls(active);
            applyRoutedEditSlots(active, selected);
            applyV4Controls(active);
            applyHallDecayFullRange(active);
            applyHallExtendedControls(active);
        }

        const float* inputs[2] = {context.inputs ? context.inputs[0] : nullptr,
                                  context.inputs ? context.inputs[1] : nullptr};
        float* outputs[2] = {context.outputs ? context.outputs[0] : nullptr,
                             context.outputs ? context.outputs[1] : nullptr};
        backend_.process(inputs, outputs,
                         static_cast<std::size_t>(std::max(0, context.numFrames)));
        refreshHallDecayAppliedState(active);
    }

private:
    void refreshDynamicEditWorkspace(bool update_display) {
        if (syncing_edit_workspace_.exchange(true, std::memory_order_acq_rel)) {
            return;
        }
        const auto slot = static_cast<std::uint8_t>(std::clamp(getInt(Fx), 0, 49) + 1);
        auto bank = static_cast<std::size_t>(std::clamp(getInt(edit_bank_parameter_index_), 0, 255));
        const auto bank_count = dynamicEditBankCount(slot);
        if (bank >= bank_count) {
            bank = 0;
            set(edit_bank_parameter_index_, 0.0f);
        }
        if (getNormalised(edit_bank_available_index_) != (bank_count > 1 ? 1.0f : 0.0f))
            setNormalised(edit_bank_available_index_, bank_count > 1 ? 1.0f : 0.0f);
        for (std::size_t i = 0; i < kDynamicEditSlotCount; ++i) {
            const auto* control = dynamicEditControl(slot, bank * kDynamicEditSlotCount + i);
            // The EFFECT page uses these non-automatable booleans only to gate
            // touchscreen edit affordances. HALL slot 3 is a legacy mirror of
            // the direct index-29 decay control; its setter intentionally
            // rejects duplicate writes, so do not advertise it as editable.
            const bool hall_decay_alias = slot == 1 && bank == 0 && i == 2;
            const float available = control && !hall_decay_alias ? 1.0f : 0.0f;
            if (getNormalised(edit_slot_available_indices_[i]) != available)
                setNormalised(edit_slot_available_indices_[i], available);
            const float value = control ? getNormalised(control->parameter_index) : 0.0f;
            if (std::abs(getNormalised(edit_slot_parameter_indices_[i]) - value) > 1e-6f)
                setNormalised(edit_slot_parameter_indices_[i], value);
        }
        syncing_edit_workspace_.store(false, std::memory_order_release);
        if (update_display) requestDisplayUpdate();
    }

    void syncEditSlotFromControl(std::size_t ordinal,
        const trollfx::es5510::factory_editor_v04::Control& control) {
        if (syncing_edit_workspace_.exchange(true, std::memory_order_acq_rel)) return;
        setNormalised(edit_slot_parameter_indices_[ordinal], getNormalised(control.parameter_index));
        syncing_edit_workspace_.store(false, std::memory_order_release);
        requestDisplayUpdate();
    }

    void applyRoutedEditSlots(std::uint8_t active, std::uint8_t selected) noexcept {
        if (active == 0 || active != selected) return;
        for (std::size_t i = 0; i < kDynamicEditSlotCount; ++i) {
            if (!edit_slot_changed_[i].exchange(false, std::memory_order_acq_rel)) continue;
            const auto bank = static_cast<std::size_t>(std::clamp(getInt(edit_bank_parameter_index_), 0, 255));
            const auto* control = dynamicEditControl(active, bank * kDynamicEditSlotCount + i);
            if (!control || control->point_count == 0) continue;
            // HALL's stable index 29 is now edited directly from the static
            // EFFECT page. Keep the hidden Q3 parameter and its serialized
            // 40/41 value intact, but do not let that stale route overwrite
            // the migrated full-range parameter during load.
            if (control->parameter_index == hall_decay_full_range_parameter_index_) continue;
            const float norm = getNormalised(edit_slot_parameter_indices_[i]);
            const auto point = static_cast<int>(std::lround(norm * static_cast<float>(control->point_count - 1)));
            applying_routed_edit_slot_.store(true, std::memory_order_release);
            const int selected = std::clamp(point, 0, static_cast<int>(control->point_count - 1));
            set(control->parameter_index, static_cast<float>(selected));
            applying_routed_edit_slot_.store(false, std::memory_order_release);
        }
    }

    void applyVerifiedControls(std::uint8_t active) noexcept {
        for (std::size_t i = 0; i < std::size(kFactoryControls); ++i) {
            const auto& control = kFactoryControls[i];
            if (control.slot != active) continue;
            if (i >= kLegacyControlCount && !control_supported_[i - kLegacyControlCount]) continue;
            const int selected_point = choiceAt(*this, control.parameter_index);
            if (selected_point == applied_control_values_[i]) continue;
            if (i >= kLegacyControlCount && selected_point == 0) {
                applied_control_values_[i] = 0; // explicit no-write choice; not a factory default/reset
                continue;
            }
            const int catalog_point = i >= kLegacyControlCount ? selected_point - 1 : selected_point;
            const auto* definition = findParameter(provider_, active, control.id);
            if (!definition || catalog_point < 0 ||
                static_cast<std::size_t>(catalog_point) >= definition->verified_points.size()) continue;
            const auto display_value = definition->verified_points[static_cast<std::size_t>(catalog_point)].display_value;
            if (backend_.set_verified_parameter(active, control.id, display_value))
                applied_control_values_[i] = selected_point;
        }
    }

    void applyV4Controls(std::uint8_t active) noexcept {
        for (std::size_t i = 0; i < kV4ControlCount; ++i) {
            const auto& control = kV4Controls[i];
            if (control.parameter_index == hall_decay_full_range_parameter_index_) continue;
            if (control.slot != active || !v4_control_changed_[i].exchange(false, std::memory_order_acq_rel)) continue;
            const auto selected = static_cast<std::size_t>(std::max(0, choiceAt(*this, control.parameter_index)));
            if (selected >= control.point_count) continue;
            if (backend_.set_verified_parameter(active, control.id, control.values[selected])) continue;
            // Keep the change pending until the selected package is active and
            // the bounded runtime write is accepted.
            v4_control_changed_[i].store(true, std::memory_order_release);
        }
    }

    void applyHallDecayFullRange(std::uint8_t active) noexcept {
        if (active != 1 || backend_.active_slot() != 1 || hall_decay_restore_waiting_applied_ ||
            hall_decay_full_range_write_pending_) return;
        const int target = std::clamp(getInt(hall_decay_full_range_parameter_index_), 0, 99);
        if (hall_restore_pending_.load(std::memory_order_acquire)) {
            const auto raw = hall_restore_raw_.load(std::memory_order_acquire);
            if (!backend_.restore_hall_decay_raw_code(1, 1, raw)) return;
            const auto runtime = backend_.runtime_status();
            hall_restore_pending_.store(false, std::memory_order_release);
            hall_decay_restore_waiting_applied_ = true;
            hall_decay_full_range_write_pending_ = true;
            hall_decay_full_range_pending_generation_ = runtime.hall_decay_write_generation;
            hall_parameter_changed_[0].store(true, std::memory_order_release);
            hall_lfd_reapply_requested_.store(true, std::memory_order_release);
            return;
        }
        if (!hall_full_control_enabled_.load(std::memory_order_acquire)) return;
        const bool explicit_change = hall_decay_full_range_changed_.exchange(false, std::memory_order_acq_rel);
        if (!explicit_change && target == hall_decay_full_range_applied_display_) return;
        const auto before = backend_.runtime_status();
        if (!backend_.set_hall_decay_display_value(1, 1, target)) {
            hall_decay_full_range_changed_.store(true, std::memory_order_release);
            return;
        }
        const auto runtime = backend_.runtime_status();
        if (runtime.parameter_write_generation == before.parameter_write_generation &&
            runtime.parameter_writes_pending == 0 && runtime.hall_decay_step_available &&
            runtime.hall_decay_display_value == target) {
            hall_decay_full_range_applied_display_ = target;
            hall_saved_raw_.store(runtime.hall_decay_raw_code, std::memory_order_release);
            hall_saved_raw_valid_.store(true, std::memory_order_release);
        } else {
            hall_decay_full_range_write_pending_ = true;
            hall_decay_full_range_pending_display_ = target;
            hall_decay_full_range_pending_generation_ = runtime.hall_decay_write_generation;
            hall_parameter_changed_[0].store(true, std::memory_order_release);
            hall_lfd_reapply_requested_.store(true, std::memory_order_release);
        }
    }

    void refreshHallDecayAppliedState(std::uint8_t active) noexcept {
        if (active != 1 || backend_.active_slot() != 1 || backend_.status() != ES5510BackendStatus::Ready)
            return;
        const auto runtime = backend_.runtime_status();
        if (!runtime.hall_decay_step_available) return;
        if (hall_decay_full_range_write_pending_ && hall_decay_full_range_pending_generation_ != 0 &&
            runtime.hall_decay_write_applied_generation >= hall_decay_full_range_pending_generation_) {
            hall_saved_raw_.store(runtime.hall_decay_raw_code, std::memory_order_release);
            hall_saved_raw_valid_.store(true, std::memory_order_release);
            hall_decay_full_range_applied_display_ = runtime.hall_decay_display_value;
            hall_decay_full_range_write_pending_ = false;
            hall_decay_full_range_pending_generation_ = 0;
            if (hall_decay_restore_waiting_applied_) hall_decay_restore_waiting_applied_ = false;
        } else if (!hall_decay_full_range_write_pending_ && runtime.parameter_writes_pending == 0 &&
                   hall_decay_full_range_applied_display_ < 0) {
            hall_saved_raw_.store(runtime.hall_decay_raw_code, std::memory_order_release);
            hall_saved_raw_valid_.store(true, std::memory_order_release);
            hall_decay_full_range_applied_display_ = runtime.hall_decay_display_value;
        }
    }

    int hallDisplayValue(std::size_t control) const noexcept {
        const int choice=std::max(0, choiceAt(*this, hall_parameter_indices_[control]));
        return control==0 ? choice-99 : (control==5 ? choice : choice);
    }

    bool queueHallWrites(const trollfx::es5510::ParameterPoint::RegisterWrite* writes,
                         std::size_t count, std::size_t control, int value) noexcept {
        if (!backend_.set_hall_register_group(1, writes, count)) return false;
        const auto status=backend_.runtime_status();
        hall_parameter_pending_[control]=true;
        hall_pending_values_[control]=value;
        hall_pending_generations_[control]=status.parameter_write_generation;
        if (control==0) hall_lfd_pending_high_byte_=static_cast<std::uint8_t>((writes[0].value24>>16)&0xffu);
        hall_parameter_changed_[control].store(false, std::memory_order_release);
        return true;
    }

    void applyHallExtendedControls(std::uint8_t active) noexcept {
        if (active!=1 || backend_.active_slot()!=1 || backend_.status()!=ES5510BackendStatus::Ready) return;
        const auto runtime=backend_.runtime_status();
        for (std::size_t i=0;i<hall_parameter_indices_.size();++i) {
            if (hall_parameter_pending_[i]) {
                if (runtime.parameter_write_applied_generation < hall_pending_generations_[i]) continue;
                hall_applied_values_[i]=hall_pending_values_[i];
                if (i==0) hall_lfd_applied_high_byte_=hall_lfd_pending_high_byte_;
                hall_parameter_pending_[i]=false;
                hall_pending_generations_[i]=0;
            }
            const int target=hallDisplayValue(i);
            const bool requested=hall_parameter_changed_[i].exchange(false,std::memory_order_acq_rel);
            if (!requested && target==hall_applied_values_[i]) continue;
            const bool up=target>=hall_applied_values_[i];
            const bool preserve_lfd_raw=i==0 && target==hall_applied_values_[i] &&
                hall_lfd_reapply_requested_.load(std::memory_order_acquire);
            std::array<trollfx::es5510::ParameterPoint::RegisterWrite,6> writes{};
            std::size_t count=0;
            if (i==0) { // LFD capture is anchored to original DECAY raw 0x34.
                if (!runtime.hall_decay_step_available ||
                    runtime.parameter_writes_pending!=0) {
                    hall_parameter_changed_[i].store(true,std::memory_order_release);
                    continue;
                }
                const auto row=static_cast<std::size_t>(target+99);
                const auto high=preserve_lfd_raw ? hall_lfd_applied_high_byte_ :
                    (up ? trollfx::es5510::hall_v02_maps::kLfdHighUp[row]
                        : trollfx::es5510::hall_v02_maps::kLfdHighDown[row]);
                // Provisional joint model: the captured OS table supplies the
                // packed 0x5B high byte at DECAY raw 0x34, while the low byte
                // carries the current DECAY raw code. Existing matched traces
                // show this byte separation; full DECAY x LFD cross-validation
                // is incomplete, so retain this as experimental behavior.
                writes[0]={0x5b,((high&0xffu)<<16)|runtime.hall_decay_raw_code}; count=1;
            } else if (i==1) {
                const auto row=static_cast<std::size_t>(target);
                const auto raw=up ? trollfx::es5510::hall_v02_maps::kDiffusionRawUp[row]
                                  : trollfx::es5510::hall_v02_maps::kDiffusionRawDown[row];
                if (raw>=trollfx::es5510::hall_v02_maps::kDiffusionWrites.size()) continue;
                const auto& group=trollfx::es5510::hall_v02_maps::kDiffusionWrites[raw];
                constexpr std::array<std::uint8_t,6> gprs{{0x07,0x09,0x0a,0x0b,0x0c,0x14}};
                for (std::size_t n=0;n<count+6;++n) writes[n]={gprs[n],group[n]};
                count=6;
            } else if (i==2) {
                const auto row=static_cast<std::size_t>(target);
                const auto raw=up ? trollfx::es5510::hall_v02_maps::kHfdRawUp[row]
                                  : trollfx::es5510::hall_v02_maps::kHfdRawDown[row];
                if (raw>=trollfx::es5510::hall_v02_maps::kHfdPairs.size()) continue;
                const auto& pair=trollfx::es5510::hall_v02_maps::kHfdPairs[raw];
                writes[0]={0x6d,pair[0]}; writes[1]={0x6c,pair[1]}; count=2;
            } else if (i==3) {
                const auto row=static_cast<std::size_t>(target);
                writes[0]={0x6a,up?trollfx::es5510::hall_v02_maps::kDetuneRateUp[row]
                                   :trollfx::es5510::hall_v02_maps::kDetuneRateDown[row]}; count=1;
            } else if (i==4) {
                const auto row=static_cast<std::size_t>(target);
                writes[0]={0x68,up?trollfx::es5510::hall_v02_maps::kDetuneAmountUp[row]
                                   :trollfx::es5510::hall_v02_maps::kDetuneAmountDown[row]}; count=1;
            } else if (i==5) {
                const auto row=static_cast<std::size_t>(target);
                const auto& pair=trollfx::es5510::hall_v02_maps::kPredelayWrites[row];
                writes[0]={0x01,pair[0]}; writes[1]={0x08,pair[1]}; count=2;
            }
            if (!queueHallWrites(writes.data(),count,i,target))
                hall_parameter_changed_[i].store(true,std::memory_order_release);
            else if (i==0)
                hall_lfd_reapply_requested_.store(false, std::memory_order_release);
        }
    }

    const IValidatedFactoryPackageProvider* provider_ = nullptr;
    ES5510DSPBackend backend_;
    std::uint8_t applied_slot_ = 0; // audio thread only
    std::array<int, sizeof(kFactoryControls) / sizeof(kFactoryControls[0])> applied_control_values_{};
    std::array<bool, kV2ControlCount> control_supported_{};
    std::array<std::atomic<bool>, kV4ControlCount> v4_control_changed_{};
    int hall_decay_full_range_parameter_index_ = -1;
    std::atomic<bool> hall_decay_full_range_changed_{false};
    std::atomic<bool> hall_full_control_enabled_{false};
    std::atomic<bool> hall_restore_pending_{false};
    std::atomic<std::uint8_t> hall_restore_raw_{0};
    std::atomic<bool> hall_saved_raw_valid_{false};
    std::atomic<std::uint8_t> hall_saved_raw_{0};
    bool hall_decay_restore_waiting_applied_ = false; // audio thread only
    bool hall_decay_full_range_write_pending_ = false; // audio thread only
    int hall_decay_full_range_pending_display_ = -1; // audio thread only
    std::uint64_t hall_decay_full_range_pending_generation_ = 0; // audio thread only
    int hall_decay_full_range_applied_display_ = -1; // audio thread only
    std::array<int, kDynamicEditSlotCount> edit_slot_parameter_indices_{};
    std::array<int, kDynamicEditSlotCount> edit_slot_available_indices_{};
    int edit_bank_parameter_index_ = -1;
    int edit_bank_available_index_ = -1;
    std::array<int,6> hall_parameter_indices_{};
    const std::array<int,6> hall_default_values_{{6,78,31,26,9,30}};
    std::array<int,6> hall_applied_values_{{6,78,31,26,9,30}}; // audio thread only
    std::array<int,6> hall_pending_values_{}; // audio thread only
    std::array<std::uint64_t,6> hall_pending_generations_{}; // audio thread only
    std::array<bool,6> hall_parameter_pending_{}; // audio thread only
    std::array<std::atomic<bool>,6> hall_parameter_changed_{};
    std::atomic<bool> hall_lfd_reapply_requested_{false};
    std::uint8_t hall_lfd_applied_high_byte_=8; // packed state at default LFD +6
    std::uint8_t hall_lfd_pending_high_byte_=8;
    std::array<std::atomic<bool>, kDynamicEditSlotCount> edit_slot_changed_{};
    std::atomic<bool> syncing_edit_workspace_{false};
    std::atomic<bool> applying_routed_edit_slot_{false};
#if defined(TROLLFX_VST2_TEST_API)
    std::atomic<bool> test_raw_override_{false};
#endif
};

#ifndef TROLLFX_FORCE_PLUGIN_TEST
namespace {
void setVst2ParameterFinite(AEffect* effect, VstInt32 index, float value) {
    if (!effect || !effect->object) return;
    static_cast<ASR10FXCollection*>(effect->object)->setVst2Parameter(index, value);
}
}

extern "C" MPC_EXPORT AEffect* VSTPluginMain(audioMasterCallback host) {
    if (host != nullptr && host(nullptr, audioMasterVersion, 0, 0, nullptr, 0.0f) == 0)
        return nullptr;
    auto* effect = mpc::detail::createEffect(new ASR10FXCollection(), host);
    if (effect) effect->setParameter = &setVst2ParameterFinite;
    return effect;
}

#if defined(TROLLFX_VST2_TEST_API)
extern "C" MPC_EXPORT int TROLLfx_VST2TestSetHallRaw(AEffect* effect, int raw_code) {
    if (!effect || !effect->object) return 0;
    return static_cast<ASR10FXCollection*>(effect->object)->testSetHallRaw(raw_code) ? 1 : 0;
}
extern "C" MPC_EXPORT int TROLLfx_VST2TestEnableRawOverride(AEffect* effect) {
    if (!effect || !effect->object) return 0;
    static_cast<ASR10FXCollection*>(effect->object)->testEnableRawOverride();
    return 1;
}
extern "C" MPC_EXPORT int TROLLfx_VST2TestRuntimeStatus(
        AEffect* effect, TROLLfxVst2RuntimeStatus* out) {
    if (!effect || !effect->object || !out) return 0;
    return static_cast<ASR10FXCollection*>(effect->object)->testRuntimeStatus(*out) ? 1 : 0;
}
extern "C" MPC_EXPORT int TROLLfx_VST2TestStepHallDecay(AEffect* effect, int variation, int direction) {
    if (!effect || !effect->object) return -1;
    return static_cast<ASR10FXCollection*>(effect->object)->testStepHallDecay(variation, direction);
}
extern "C" MPC_EXPORT int TROLLfx_VST2TestSetHallRawState(AEffect* effect, int variation, int raw_code) {
    if (!effect || !effect->object) return -1;
    return static_cast<ASR10FXCollection*>(effect->object)->testSetHallRawState(variation, raw_code);
}
#endif

#if defined(__APPLE__)
extern "C" MPC_EXPORT AEffect* main_macho(audioMasterCallback host) {
    return VSTPluginMain(host);
}
#endif
#endif

// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 TROLLfx contributors
#include "mpc_plugin.h"
#include "ASR10HallBackend.h"
#include "ASR10HallPackageProvider.h"
#include "trollfx/es5510_hall_decay_control.hpp"
#include "trollfx/es5510_hall_v02_maps.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {
std::vector<std::string> integers(int first, int last, bool signed_text = false,
                                  const char* suffix = "") {
    std::vector<std::string> values;
    values.reserve(static_cast<std::size_t>(last - first + 1));
    for (int value = first; value <= last; ++value) {
        std::string text;
        if (signed_text && value >= 0) text += '+';
        text += std::to_string(value);
        text += suffix;
        values.emplace_back(std::move(text));
    }
    return values;
}

int bounded_choice(const mpc::Plugin& plugin, int index, int maximum) noexcept {
    return std::clamp(plugin.getInt(index), 0, maximum);
}
} // namespace

class ASR10HallPlugin final : public mpc::Plugin {
    enum Param : int { Decay, Diffusion, LowDecay, Damping, DetuneRate,
                       DetuneAmount, PreDelay, Mix, Count };
    static_assert(Count == 8);

    static mpc::PluginInfo makeInfo() {
        mpc::PluginInfo info;
        info.name = "TROLLfx ASR-10 HALL V0.4 Clean";
        info.vendor = "TROLLfx";
        info.uniqueId = MPC_FOURCC('T', 'R', 'V', '4');
        info.version = 400;
        info.isInstrument = false;
        info.numInputs = 2;
        info.numOutputs = 2;
        return info;
    }

public:
    ASR10HallPlugin()
        : mpc::Plugin(makeInfo()), provider_(&ASR10HallPackageProvider::instance()),
          backend_(provider_) {
        addParam(mpc::choiceParam("decay_time", "DECAY TIME", integers(0, 99), 40));
        addParam(mpc::choiceParam("diffusion", "DIFFUSION", integers(0, 99), 78));
        addParam(mpc::choiceParam("low_freq_decay", "LOW FREQ DECAY", integers(-99, 99, true), 105));
        addParam(mpc::choiceParam("hi_freq_damping", "HI FREQ DAMPING", integers(0, 99), 31));
        addParam(mpc::choiceParam("detune_rate", "DETUNE RATE", integers(0, 99), 26));
        addParam(mpc::choiceParam("detune_amount", "DETUNE AMT", integers(0, 99), 9));
        addParam(mpc::choiceParam("pre_delay", "PRE-DELAY TIME", integers(0, 500, false, " ms"), 30));
        addParam(mpc::floatParam("mix", "Mix", 0.0f, 100.0f, 35.0f, "%", 0));
        changed_[Decay].store(false, std::memory_order_relaxed);
        changed_[Diffusion].store(false, std::memory_order_relaxed);
        changed_[LowDecay].store(false, std::memory_order_relaxed);
        changed_[Damping].store(false, std::memory_order_relaxed);
        changed_[DetuneRate].store(false, std::memory_order_relaxed);
        changed_[DetuneAmount].store(false, std::memory_order_relaxed);
        changed_[PreDelay].store(false, std::memory_order_relaxed);
    }

    void setVst2Parameter(int index, float normalized) noexcept {
        if (index < 0 || index >= numParams() || !std::isfinite(normalized)) return;
        setNormalised(index, normalized);
    }

    void prepare(double rate, int) override {
        prepared_ = backend_.prepare(rate);
        decay_applied_display_ = -1;
        decay_pending_ = false;
        for (int i = Diffusion; i <= PreDelay; ++i) {
            applied_[static_cast<std::size_t>(i)] = defaults_[static_cast<std::size_t>(i)];
            changed_[static_cast<std::size_t>(i)].store(false, std::memory_order_release);
        }
        // Factory package initialization supplies the established V0.3 startup state.
        // Only edits made after preparation enqueue parameter writes.
    }

    void reset() override {
        // Preserve the initialized factory runtime; host reset does not reload DSP state.
    }

    void parameterChanged(int index, float) override {
        if (index >= Diffusion && index <= PreDelay)
            changed_[static_cast<std::size_t>(index)].store(true, std::memory_order_release);
        else if (index == Decay) {
            decay_changed_.store(true, std::memory_order_release);
        }
    }

    bool formatValue(int index, float plain, std::string& out) override {
        if (index == Mix) {
            out = std::to_string(static_cast<int>(std::lround(plain))) + "%";
            return true;
        }
        if (index == PreDelay) {
            out = std::to_string(static_cast<int>(std::lround(plain))) + " ms";
            return true;
        }
        return false;
    }

    void saveExtraState(std::vector<std::uint8_t>& out) override {
        const bool valid = raw_valid_.load(std::memory_order_acquire);
        out.insert(out.end(), {'H', 'D', 'C', '1', 1, static_cast<std::uint8_t>(valid ? 1 : 0),
                               static_cast<std::uint8_t>(valid ? saved_raw_.load(std::memory_order_acquire) : 0)});
    }

    void loadExtraState(const std::uint8_t* data, std::size_t size) override {
        if (!data || size != 7 || data[0] != 'H' || data[1] != 'D' || data[2] != 'C' ||
            data[3] != '1' || data[4] != 1 || (data[5] & ~1u) != 0 || data[6] > 127) return;
        const bool has_raw = (data[5] & 1u) != 0;
        const int display = bounded_choice(*this, Decay, 99);
        const bool matches = has_raw &&
            trollfx::es5510::os353::hall_decay_display_for_raw(data[6]) == display;
        raw_restore_pending_.store(matches, std::memory_order_release);
        if (matches) {
            raw_restore_.store(data[6], std::memory_order_release);
            saved_raw_.store(data[6], std::memory_order_release);
            raw_valid_.store(true, std::memory_order_release);
        } else {
            raw_valid_.store(false, std::memory_order_release);
            decay_changed_.store(true, std::memory_order_release);
        }
    }

    void process(mpc::ProcessContext& context) override {
        if (!prepared_) {
            float* outputs[2] = {context.outputs ? context.outputs[0] : nullptr,
                                 context.outputs ? context.outputs[1] : nullptr};
            if (outputs[0]) std::fill_n(outputs[0], std::max(0, context.numFrames), 0.0f);
            if (outputs[1]) std::fill_n(outputs[1], std::max(0, context.numFrames), 0.0f);
            return;
        }
        backend_.set_mix(get(Mix));
        const auto runtime = backend_.runtime_status();
        if (raw_restore_pending_.load(std::memory_order_acquire) &&
            runtime.hall_decay_step_available && runtime.parameter_writes_pending == 0) {
            if (backend_.restore_decay_raw(raw_restore_.load(std::memory_order_acquire))) {
                decay_pending_ = true;
                decay_pending_generation_ = backend_.runtime_status().hall_decay_write_generation;
                raw_restore_pending_.store(false, std::memory_order_release);
                decay_applied_display_ = -1;
                lfd_reapply_requested_.store(true, std::memory_order_release);
            }
        } else if (!raw_restore_pending_.load(std::memory_order_acquire)) {
            applyDecay();
        }
        applyControls();
        const float* inputs[2] = {context.inputs ? context.inputs[0] : nullptr,
                                  context.inputs ? context.inputs[1] : nullptr};
        float* outputs[2] = {context.outputs ? context.outputs[0] : nullptr,
                             context.outputs ? context.outputs[1] : nullptr};
        backend_.process(inputs, outputs, static_cast<std::size_t>(std::max(0, context.numFrames)));
        refreshDecayState();
    }

private:
    // Values here are displayed-domain values; LOW FREQ DECAY's choice index
    // 105 corresponds to the displayed +6 default.
    static constexpr std::array<int, Count> defaults_{{40, 78, 6, 31, 26, 9, 30, 35}};

    void applyDecay() noexcept {
        if (decay_pending_) return;
        const auto before = backend_.runtime_status();
        if (!before.hall_decay_step_available || before.parameter_writes_pending != 0) return;
        const int target = bounded_choice(*this, Decay, 99);
        const bool explicit_edit = decay_changed_.exchange(false, std::memory_order_acq_rel);
        if (!explicit_edit && decay_applied_display_ >= 0) return;
        if (before.hall_decay_display_value == target) {
            decay_applied_display_ = target;
            saved_raw_.store(before.hall_decay_raw_code, std::memory_order_release);
            raw_valid_.store(true, std::memory_order_release);
            return;
        }
        if (!backend_.set_decay_display(target)) {
            decay_changed_.store(true, std::memory_order_release);
            return;
        }
        const auto after = backend_.runtime_status();
        if (after.hall_decay_write_generation != before.hall_decay_write_generation) {
            decay_pending_ = true;
            decay_pending_generation_ = after.hall_decay_write_generation;
            // The DECAY group rewrites packed GPR 0x5B. Preserve V0.3 behavior
            // by reapplying the selected LFD byte only after this group drains.
            lfd_reapply_requested_.store(true, std::memory_order_release);
        } else {
            decay_applied_display_ = after.hall_decay_display_value;
            saved_raw_.store(after.hall_decay_raw_code, std::memory_order_release);
            raw_valid_.store(true, std::memory_order_release);
        }
    }

    void refreshDecayState() noexcept {
        const auto state = backend_.runtime_status();
        if (!state.hall_decay_step_available) return;
        if (decay_pending_ && state.hall_decay_write_applied_generation >= decay_pending_generation_) {
            decay_pending_ = false;
            decay_applied_display_ = state.hall_decay_display_value;
            saved_raw_.store(state.hall_decay_raw_code, std::memory_order_release);
            raw_valid_.store(true, std::memory_order_release);
        }
    }

    void applyControls() noexcept {
        const auto state = backend_.runtime_status();
        if (state.parameter_writes_pending != 0 || decay_pending_ || !state.hall_decay_step_available) return;
        for (int index = Diffusion; index <= PreDelay; ++index) {
            const auto i = static_cast<std::size_t>(index);
            if (pending_[i]) {
                if (state.parameter_write_applied_generation < pending_generation_[i]) continue;
                applied_[i] = pending_value_[i];
                if (i == LowDecay) lfd_applied_high_byte_ = lfd_pending_high_byte_;
                pending_[i] = false;
            }
            const int target = bounded_choice(*this, index, index == LowDecay ? 198 :
                (index == PreDelay ? 500 : 99)) + (index == LowDecay ? -99 : 0);
            const bool requested = changed_[i].exchange(false, std::memory_order_acq_rel);
            if (!requested && target == applied_[i]) continue;
            const bool up = target >= applied_[i];
            const bool preserve_lfd = index == LowDecay && target == applied_[i] &&
                lfd_reapply_requested_.load(std::memory_order_acquire);
            std::array<trollfx::es5510::ParameterPoint::RegisterWrite, 6> writes{};
            std::size_t count = 0;
            if (index == LowDecay) {
                const auto row = static_cast<std::size_t>(target + 99);
                const auto high = preserve_lfd ? lfd_applied_high_byte_ :
                    (up ? trollfx::es5510::hall_v02_maps::kLfdHighUp[row]
                        : trollfx::es5510::hall_v02_maps::kLfdHighDown[row]);
                writes[0] = {0x5b, ((high & 0xffu) << 16) | state.hall_decay_raw_code};
                count = 1;
            } else if (index == Diffusion) {
                const auto raw = up ? trollfx::es5510::hall_v02_maps::kDiffusionRawUp[target]
                                    : trollfx::es5510::hall_v02_maps::kDiffusionRawDown[target];
                if (raw >= trollfx::es5510::hall_v02_maps::kDiffusionWrites.size()) continue;
                constexpr std::array<std::uint8_t, 6> regs{{0x07, 0x09, 0x0a, 0x0b, 0x0c, 0x14}};
                const auto& group = trollfx::es5510::hall_v02_maps::kDiffusionWrites[raw];
                for (std::size_t n = 0; n < regs.size(); ++n) writes[n] = {regs[n], group[n]};
                count = regs.size();
            } else if (index == Damping) {
                const auto raw = up ? trollfx::es5510::hall_v02_maps::kHfdRawUp[target]
                                    : trollfx::es5510::hall_v02_maps::kHfdRawDown[target];
                if (raw >= trollfx::es5510::hall_v02_maps::kHfdPairs.size()) continue;
                const auto& pair = trollfx::es5510::hall_v02_maps::kHfdPairs[raw];
                writes[0] = {0x6d, pair[0]}; writes[1] = {0x6c, pair[1]}; count = 2;
            } else if (index == DetuneRate) {
                writes[0] = {0x6a, up ? trollfx::es5510::hall_v02_maps::kDetuneRateUp[target]
                                        : trollfx::es5510::hall_v02_maps::kDetuneRateDown[target]}; count = 1;
            } else if (index == DetuneAmount) {
                writes[0] = {0x68, up ? trollfx::es5510::hall_v02_maps::kDetuneAmountUp[target]
                                        : trollfx::es5510::hall_v02_maps::kDetuneAmountDown[target]}; count = 1;
            } else if (index == PreDelay) {
                const auto& pair = trollfx::es5510::hall_v02_maps::kPredelayWrites[target];
                writes[0] = {0x01, pair[0]}; writes[1] = {0x08, pair[1]}; count = 2;
            }
            if (!backend_.set_register_group(writes.data(), count)) {
                changed_[i].store(true, std::memory_order_release);
                continue;
            }
            const auto queued = backend_.runtime_status();
            pending_[i] = true;
            pending_value_[i] = target;
            pending_generation_[i] = queued.parameter_write_generation;
            if (index == LowDecay) {
                lfd_pending_high_byte_ = static_cast<std::uint8_t>((writes[0].value24 >> 16) & 0xffu);
                lfd_reapply_requested_.store(false, std::memory_order_release);
            }
        }
    }

    ASR10HallPackageProvider* provider_;
    ASR10HallBackend backend_;
    bool prepared_ = false;
    std::array<int, Count> applied_{{40, 78, 6, 31, 26, 9, 30, 35}};
    std::array<int, Count> pending_value_{};
    std::array<std::uint64_t, Count> pending_generation_{};
    std::array<bool, Count> pending_{};
    std::array<std::atomic<bool>, Count> changed_{};
    std::uint8_t lfd_applied_high_byte_ = 8;
    std::uint8_t lfd_pending_high_byte_ = 8;
    std::atomic<bool> lfd_reapply_requested_{false};
    std::atomic<bool> decay_changed_{false};
    std::atomic<bool> raw_valid_{false};
    std::atomic<std::uint8_t> saved_raw_{0};
    std::atomic<bool> raw_restore_pending_{false};
    std::atomic<std::uint8_t> raw_restore_{0};
    bool decay_pending_ = false;
    std::uint64_t decay_pending_generation_ = 0;
    int decay_applied_display_ = -1;
};

#ifndef TROLLFX_FORCE_PLUGIN_TEST
namespace {
void setVst2ParameterFinite(AEffect* effect, VstInt32 index, float value) {
    if (!effect || !effect->object) return;
    static_cast<ASR10HallPlugin*>(effect->object)->setVst2Parameter(index, value);
}
}
extern "C" MPC_EXPORT AEffect* VSTPluginMain(audioMasterCallback host) {
    if (host != nullptr && host(nullptr, audioMasterVersion, 0, 0, nullptr, 0.0f) == 0) return nullptr;
    auto* effect = mpc::detail::createEffect(new ASR10HallPlugin(), host);
    if (effect) effect->setParameter = &setVst2ParameterFinite;
    return effect;
}
#if defined(__APPLE__)
extern "C" MPC_EXPORT AEffect* main_macho(audioMasterCallback host) { return VSTPluginMain(host); }
#endif
#endif

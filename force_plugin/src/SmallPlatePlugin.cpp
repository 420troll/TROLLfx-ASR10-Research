// SPDX-License-Identifier: GPL-3.0-only
#include "mpc_plugin.h"
#include "SmallPlateBackend.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

class SmallPlatePlugin final : public mpc::Plugin {
    enum : int { DecayAB, Mix };
    static mpc::PluginInfo info() {
        mpc::PluginInfo p; p.name = "TROLLfx ASR10 PLATE V0.1";
        p.vendor = "TROLLfx"; p.uniqueId = MPC_FOURCC('T','R','P','1'); p.version = 100;
        p.isInstrument = false; p.numInputs = 2; p.numOutputs = 2; return p;
    }
public:
    SmallPlatePlugin() : mpc::Plugin(info()) {
        addParam(mpc::choiceParam("decay_time_captured_ab", "DECAY TIME",
                                  {"0.71 s (captured)", "0.73 s (captured)"}, 0));
        addParam(mpc::floatParam("mix", "Mix", 0.0f, 100.0f, 35.0f, "%", 0));
    }
    void setVst2Parameter(int i, float value) noexcept {
        if (i >= 0 && i < numParams() && std::isfinite(value)) setNormalised(i, value);
    }
    void prepare(double sample_rate, int) override { ready_ = backend_.prepare(sample_rate); }
    void reset() override {}
    void process(mpc::ProcessContext& context) override {
        const auto state = backend_.runtime_status();
        if (pending_ && state.parameter_write_applied_generation >= pending_generation_) {
            applied_decay_ = pending_decay_;
            pending_ = false;
        }
        const int desired = std::clamp(getInt(DecayAB), 0, 1);
        if (ready_ && !pending_ && desired != applied_decay_) {
            const trollfx::es5510::ParameterPoint::RegisterWrite write{
                0x6e, desired ? 0x1c0000u : 0x1b0000u
            };
            if (backend_.set_register_group(&write, 1)) {
                pending_ = true;
                pending_decay_ = desired;
                pending_generation_ = backend_.runtime_status().parameter_write_generation;
            }
        }
        backend_.set_mix(get(Mix));
        const float* inputs[2] = {context.inputs ? context.inputs[0] : nullptr,
                                  context.inputs ? context.inputs[1] : nullptr};
        float* outputs[2] = {context.outputs ? context.outputs[0] : nullptr,
                             context.outputs ? context.outputs[1] : nullptr};
        backend_.process(inputs, outputs, static_cast<std::size_t>(std::max(0, context.numFrames)));
    }
private:
    SmallPlateBackend backend_;
    bool ready_ = false;
    bool pending_ = false;
    int applied_decay_ = 0;
    int pending_decay_ = 0;
    std::uint64_t pending_generation_ = 0;
};

#ifndef TROLLFX_FORCE_PLUGIN_TEST
namespace { void set_parameter(AEffect* effect, VstInt32 index, float value) {
    if (effect && effect->object) static_cast<SmallPlatePlugin*>(effect->object)->setVst2Parameter(index, value);
} }
extern "C" MPC_EXPORT AEffect* VSTPluginMain(audioMasterCallback host) {
    if (host != nullptr && host(nullptr, audioMasterVersion, 0, 0, nullptr, 0.0f) == 0) return nullptr;
    auto* effect = mpc::detail::createEffect(new SmallPlatePlugin(), host);
    if (effect) effect->setParameter = &set_parameter;
    return effect;
}
#if defined(__APPLE__)
extern "C" MPC_EXPORT AEffect* main_macho(audioMasterCallback host) { return VSTPluginMain(host); }
#endif
#endif

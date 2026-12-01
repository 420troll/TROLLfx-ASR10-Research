// SPDX-License-Identifier: GPL-3.0-only
// Force VST2 candidate, based on Windows V0.5.1 commit 289e6c7.
#include "mpc_plugin.h"
#include "trollfx/factory_program_controller.hpp"
#include "trollfx/rom10_factory_mapped_handlers.hpp"
#include "trollfx/rom10_decay_feedback_preview.hpp"
#include "trollfx/rom10_variation_modulation.hpp"
#include "FactoryPackageProvider.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <memory>
namespace {
using trollfx::es5510::FactoryMappedParameter;
namespace rom10 = trollfx::es5510::rom10;
constexpr int kMix=0,kBypass=1,kSend=14,kSolo=17,kVariation=23;
constexpr int mapped_id(std::size_t i) noexcept { return i<12 ? 2+int(i) : 20+int(i-12); }
constexpr std::array<std::uint8_t,3> kPorts{{0,2,3}};
const FactoryMappedParameter kMappings[] = {
    {"hi_freq_damping", "R HF Damp", "", 0, 99, 1, nullptr, 0,
        &trollfx::es5510::rom10::encode_hi_freq_damping},
    {"reverb_detune_rate", "R Det Rate", "", 0, 99, 36, nullptr, 0,
        &trollfx::es5510::rom10::encode_reverb_detune_rate},
    {"reverb_detune_amount", "R Det Amt", "", 0, 99, 12, nullptr, 0,
        &trollfx::es5510::rom10::encode_reverb_detune_amount},
    {"chorus_rate", "C Rate", "", 0, 99, 10, nullptr, 0,
        &trollfx::es5510::rom10::encode_chorus_rate},
    {"chorus_amount", "C Amt", "", 0, 99, 28, nullptr, 0,
        &trollfx::es5510::rom10::encode_chorus_amount},
    {"bus1_rev_after_chor", "B1 R Mix", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_bus1_reverb_after_chorus},
    {"bus2_reverb_mix", "B2 R Mix", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_bus2_reverb_mix},
    {"bus3_ddl_mix", "B3 D Mix", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_bus3_ddl_mix},
    {"chorus_mix", "C Mix", "", 0, 99, 50, nullptr, 0,
        &trollfx::es5510::rom10::encode_chorus_mix},
    {"ddl_time_l_ms", "D Time L", "ms", 0, 1500, 100, nullptr, 0,
        &trollfx::es5510::rom10::encode_ddl_time_l},
    {"ddl_time_r_ms", "D Time R", "ms", 0, 1500, 200, nullptr, 0,
        &trollfx::es5510::rom10::encode_ddl_time_r},
    {"chorus_feedback", "C FB", "", -99, 99, 0, nullptr, 0,
        nullptr, &trollfx::es5510::rom10::encode_chorus_feedback_transition},
    {"reverb_decay_time", "R Decay", "", 0, 99, 24, nullptr, 0,
        nullptr, nullptr, &trollfx::es5510::rom10::encode_decay_pair, "low_freq_decay"},
    {"low_freq_decay", "R LF Decay", "", -99, 99, 5, nullptr, 0,
        nullptr, nullptr, &trollfx::es5510::rom10::encode_lf_pair, "reverb_decay_time"},
    {"ddl_feedback", "D FB", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_ddl_feedback_target},
};
static_assert(std::size(kMappings) == 15);

const FactoryEffectIdentity kIdentity{
    10, "CHOR+REV+DDL", "20e6fe0f4df56c54b9dfdea4d5b0bd02d1d67558525e89078dcafa15372afd29",
    89, 88, 29761.895, 1, {72, 2, 1, true}
};


class Rom10Force final : public mpc::Plugin {
    static mpc::PluginInfo info() {
        mpc::PluginInfo p; p.name="TROLLfx ASR10 CHOR+REV+DDL V0.5.1";
        p.vendor="TROLLfx"; p.uniqueId=MPC_FOURCC('T','R','1','0');
        p.version=501; p.isInstrument=false; p.numInputs=2; p.numOutputs=2; return p;
    }
    void addMapped(std::size_t i) {
        const auto& m=kMappings[i];
        addParam(mpc::floatParam(m.id.data(),m.label.data(),float(m.minimum),
            float(m.maximum),float(m.default_value),m.units.data(),0));
    }
    int value(std::size_t i) {
        const auto& m=kMappings[i];
        return std::clamp(int(std::lround(get(mapped_id(i)))),m.minimum,m.maximum);
    }
    void recall() noexcept {
        for(std::size_t i=0;i<15;++i) {
            const auto& m=kMappings[i]; const int v=variations_.current()[i];
            setNormalised(mapped_id(i),float(v-m.minimum)/float(m.maximum-m.minimum));
            controller_.setParameter(m.id,v);
            last_[i]=v;
        }
    }
public:
    Rom10Force():mpc::Plugin(info()),controller_(kMappings,15,kPorts.data(),kPorts.size()) {
        addParam(mpc::floatParam("mix","Mix",0,100,35,"%",0));
        addParam(mpc::choiceParam("bypass","Bypass",{"Off","On"},0));
        for(std::size_t i=0;i<12;++i) addMapped(i);
        addParam(mpc::floatParam("b1_in","B1 In",0,100,100,"%",0));
        addParam(mpc::floatParam("b2_in","B2 In",0,100,100,"%",0));
        addParam(mpc::floatParam("b3_in","B3 In",0,100,100,"%",0));
        addParam(mpc::choiceParam("b1_solo","B1 Solo",{"Off","On"},0));
        addParam(mpc::choiceParam("b2_solo","B2 Solo",{"Off","On"},0));
        addParam(mpc::choiceParam("b3_solo","B3 Solo",{"Off","On"},0));
        for(std::size_t i=12;i<15;++i) addMapped(i);
        addParam(mpc::choiceParam("variation","Var",
            std::vector<std::string>(rom10::kVariationNames.begin(),rom10::kVariationNames.end()),0));
        last_=rom10::kVariationDefaults[0];
    }
    void setVst2Parameter(int i,float v) noexcept {
        if(i>=0 && i<numParams() && std::isfinite(v)) setNormalised(i,std::clamp(v,0.0f,1.0f));
    }
    void prepare(double rate,int) override {
        if(!provider_) provider_=std::make_unique<FactoryPackageProvider>(kIdentity);
        ready_=provider_->package() && controller_.prepare(*provider_->package(),rate);
        if(ready_) {
            const auto requested=std::size_t(std::clamp(getInt(kVariation),0,3));
            if(requested!=variations_.active()) { variations_.select(requested); recall(); }
            else for(std::size_t i=0;i<15;++i) {
                const int v=value(i); variations_.edit(i,v);
                controller_.setParameter(kMappings[i].id,v); last_[i]=v;
            }
        }
    }
    void reset() override {}
    void process(mpc::ProcessContext& c) override {
        const int frames=std::max(0,c.numFrames);
        if(!c.outputs) return;
        const float* in[2]={c.inputs?c.inputs[0]:nullptr,c.inputs?c.inputs[1]:nullptr};
        float* out[2]={c.outputs[0],c.outputs[1]};
        if(ready_) {
            const auto requested=std::size_t(std::clamp(getInt(kVariation),0,3));
            if(requested!=variations_.active()) { variations_.select(requested); recall(); }
            for(std::size_t i=0;i<15;++i) {
                const int v=value(i);
                if(v!=last_[i]) { variations_.edit(i,v); controller_.setParameter(kMappings[i].id,v); last_[i]=v; }
            }
            controller_.setMix(get(kMix));
            for(int b=0;b<3;++b) {
                controller_.setInputBusLevel(b,int(std::lround(get(kSend+b))));
                controller_.setInputBusSolo(b,getInt(kSolo+b)!=0);
            }
            if(!getInt(kBypass) && out[0] && out[1]) {
                controller_.process(in,out,std::size_t(frames)); return;
            }
        }
        for(int ch=0;ch<2;++ch) if(out[ch])
            for(int i=0;i<frames;++i) out[ch][i]=in[ch]?in[ch][i]:0.0f;
    }
private:
    rom10::Rom10VariationBuffers variations_{rom10::kVariationDefaults};
    std::array<int,15> last_{};
    std::unique_ptr<FactoryPackageProvider> provider_;
    trollfx::es5510::FactoryProgramController controller_;
    bool ready_=false;
};
void set_parameter(AEffect* e,VstInt32 i,float v) {
    if(e&&e->object) static_cast<Rom10Force*>(e->object)->setVst2Parameter(i,v);
}
}
#ifndef TROLLFX_FORCE_PLUGIN_TEST
extern "C" MPC_EXPORT AEffect* VSTPluginMain(audioMasterCallback host) {
    if(host && host(nullptr,audioMasterVersion,0,0,nullptr,0.0f)==0) return nullptr;
    auto* e=mpc::detail::createEffect(new Rom10Force(),host);
    if(e) e->setParameter=&set_parameter;
    return e;
}
#endif

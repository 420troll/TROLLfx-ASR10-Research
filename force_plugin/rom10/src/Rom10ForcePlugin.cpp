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
using VariationRows = std::array<std::array<int,15>,4>;
constexpr std::size_t kVariationStateBytes = 6 + 4 * 15 * 2;


class Rom10Force final : public mpc::Plugin {
    static mpc::PluginInfo info() {
        mpc::PluginInfo p; p.name="TROLLfx TR10 CHOR+REV+DDL V0.5.1";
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
            const bool changed = value(i) != v;
            setNormalised(mapped_id(i),float(v-m.minimum)/float(m.maximum-m.minimum));
            controller_.setParameter(m.id,v);
            if (changed) notifyHostParameterChanged(mapped_id(i));
            last_[i]=v;
        }
        publishVariationState();
        requestDisplayUpdate();
    }
    void publishVariationState() noexcept {
        variation_state_sequence_.fetch_add(1, std::memory_order_acq_rel);
        for (std::size_t v=0;v<4;++v)
            for (std::size_t i=0;i<15;++i)
                variation_state_rows_[v][i].store(variations_.row(v)[i],std::memory_order_relaxed);
        variation_state_active_.store(static_cast<int>(variations_.active()),std::memory_order_relaxed);
        variation_state_sequence_.fetch_add(1,std::memory_order_release);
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
        publishVariationState();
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
            publishVariationState();
        }
    }
    void reset() override {
        if (variation_restore_pending_.exchange(false,std::memory_order_acq_rel)) {
            variations_.restore(pending_rows_,pending_active_);
            recall();
        }
    }
    void saveExtraState(std::vector<std::uint8_t>& out) override {
        VariationRows rows{};
        std::size_t active=0;
        for (;;) {
            const auto before=variation_state_sequence_.load(std::memory_order_acquire);
            if (before&1u) continue;
            for (std::size_t v=0;v<rows.size();++v)
                for (std::size_t i=0;i<rows[v].size();++i)
                    rows[v][i]=variation_state_rows_[v][i].load(std::memory_order_relaxed);
            active=static_cast<std::size_t>(variation_state_active_.load(std::memory_order_relaxed));
            if (before==variation_state_sequence_.load(std::memory_order_acquire)) break;
        }
        out.insert(out.end(),{'R','1','0','V',1,static_cast<std::uint8_t>(active)});
        for (const auto& row:rows) for (const int value:row) {
            const auto bits=static_cast<std::uint16_t>(static_cast<std::int16_t>(value));
            out.push_back(static_cast<std::uint8_t>(bits&0xff));
            out.push_back(static_cast<std::uint8_t>(bits>>8));
        }
    }
    void loadExtraState(const std::uint8_t* data,std::size_t size) override {
        if (!data || size!=kVariationStateBytes || data[0]!='R' || data[1]!='1' ||
            data[2]!='0' || data[3]!='V' || data[4]!=1 || data[5]>=4) return;
        VariationRows rows{};
        std::size_t offset=6;
        for (std::size_t v=0;v<rows.size();++v) for (std::size_t i=0;i<rows[v].size();++i) {
            const auto bits=static_cast<std::uint16_t>(data[offset]) |
                (static_cast<std::uint16_t>(data[offset+1])<<8);
            const int value=static_cast<std::int16_t>(bits);
            if (value<kMappings[i].minimum || value>kMappings[i].maximum) return;
            rows[v][i]=value;
            offset+=2;
        }
        pending_rows_=rows;
        pending_active_=data[5];
        variation_restore_pending_.store(true,std::memory_order_release);
    }
    void process(mpc::ProcessContext& c) override {
        const int frames=std::max(0,c.numFrames);
        if(!c.outputs) return;
        const float* in[2]={c.inputs?c.inputs[0]:nullptr,c.inputs?c.inputs[1]:nullptr};
        float* out[2]={c.outputs[0],c.outputs[1]};
        if(ready_) {
            const auto requested=std::size_t(std::clamp(getInt(kVariation),0,3));
            if(requested!=variations_.active()) { variations_.select(requested); recall(); }
            bool variation_edit_changed=false;
            for(std::size_t i=0;i<15;++i) {
                const int v=value(i);
                if(v!=last_[i]) {
                    variations_.edit(i,v); controller_.setParameter(kMappings[i].id,v); last_[i]=v;
                    variation_edit_changed=true;
                }
            }
            if (variation_edit_changed) publishVariationState();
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
    std::array<std::array<std::atomic<int>,15>,4> variation_state_rows_{};
    std::atomic<int> variation_state_active_{0};
    std::atomic<std::uint32_t> variation_state_sequence_{0};
    VariationRows pending_rows_{};
    std::size_t pending_active_=0;
    std::atomic<bool> variation_restore_pending_{false};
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

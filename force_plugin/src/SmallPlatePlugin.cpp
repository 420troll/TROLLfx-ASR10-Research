// SPDX-License-Identifier: GPL-3.0-only
#include "mpc_plugin.h"
#include "SmallPlateBackend.h"
#include "SmallPlateMappings.h"
#include "small_plate_parameters_generated.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <string>

class SmallPlatePlugin final : public mpc::Plugin {
    enum : int { Decay, PreDelay, HFDamping, HFBandwidth, Diffusion1, Diffusion2,
                 DecayDefinition, ER1, ER2, ER3, ER4, Balance, Mix };
    static constexpr std::size_t kMapped=trollfx::generated::trp1::kDspMappedParameterCount;
    static mpc::PluginInfo info() {
        mpc::PluginInfo p; p.name="TROLLfx ASR10 PLATE V0.2";
        p.vendor="TROLLfx"; p.uniqueId=MPC_FOURCC('T','R','P','1'); p.version=200;
        p.isInstrument=false; p.numInputs=2; p.numOutputs=2; return p;
    }
    static int value(const SmallPlatePlugin& self,int i) noexcept {
        if(i==Decay) return static_cast<int>(std::lround(self.get(Decay)*100.0f));
        const int raw=self.getInt(i);
        if(i==ER1||i==ER2||i==ER3||i==ER4||i==Balance) return raw-99;
        return raw;
    }
    static trollfx::es5510::small_plate::Group make_group(int i,int v) noexcept {
        using namespace trollfx::es5510::small_plate;
        switch(i) {
        case Decay: return decay_time_hundredths(v);
        case PreDelay: return predelay_ms(v);
        case HFDamping: return high_freq_damping(v);
        case HFBandwidth: return high_freq_bandwidth(v);
        case Diffusion1: return diffusion1(v);
        case Diffusion2: return diffusion2(v);
        case DecayDefinition: return decay_definition(v);
        case ER1: return early_reflection_level(0,v);
        case ER2: return early_reflection_level(1,v);
        case ER3: return early_reflection_level(2,v);
        case ER4: return early_reflection_level(3,v);
        case Balance: return lr_balance(v);
        default: return {};
        }
    }
public:
    SmallPlatePlugin():mpc::Plugin(info()) {
        trollfx::generated::trp1::register_parameters(*this);
    }
    void setVst2Parameter(int i,float v) noexcept {
        if(i>=0&&i<numParams()&&std::isfinite(v)) setNormalised(i,v);
    }
    void prepare(double rate,int) override {
        ready_=backend_.prepare(rate); pending_=false; pending_generation_=0; active_parameter_=-1;
        constexpr std::array<int,kMapped> defaults{{71,0,0,99,79,87,51,0,0,0,0,-5}};
        applied_=defaults;
    }
    void reset() override {}
    void parameterChanged(int i,float) override {
        if(i>=0&&i<static_cast<int>(kMapped)) changed_[static_cast<std::size_t>(i)].store(true,std::memory_order_release);
    }
    bool formatValue(int i,float plain,std::string& out) override {
        if(i==Decay) { char buffer[24]; std::snprintf(buffer,sizeof buffer,"%.2f s",plain); out=buffer; return true; }
        const int shown=static_cast<int>(std::lround(plain));
        if(i==PreDelay) out=std::to_string(shown)+" ms";
        else if(i==ER1||i==ER2||i==ER3||i==ER4||i==Balance) {
            const int signed_value=shown-99; out=(signed_value>0?"+":"")+std::to_string(signed_value);
        } else if(i==Mix) out=std::to_string(shown)+"%";
        else return false;
        return true;
    }
    void process(mpc::ProcessContext& c) override {
        if(!ready_) { if(c.outputs) for(int ch=0;ch<2;++ch) if(c.outputs[ch]) std::fill_n(c.outputs[ch],std::max(0,c.numFrames),0.0f); return; }
        const auto status=backend_.runtime_status();
        if(pending_&&status.parameter_write_applied_generation>=pending_generation_) {
            if(active_parameter_>=0) applied_[static_cast<std::size_t>(active_parameter_)]=pending_value_;
            pending_=false; active_parameter_=-1;
        }
        if(!pending_&&status.parameter_writes_pending==0) {
            for(std::size_t i=0;i<kMapped;++i) {
                const int target=value(*this,static_cast<int>(i));
                changed_[i].exchange(false,std::memory_order_acq_rel);
                if(target==applied_[i]) continue;
                const auto group=make_group(static_cast<int>(i),target);
                if(group.count&&backend_.set_register_group(group.writes.data(),group.count)) {
                    pending_=true; active_parameter_=static_cast<int>(i); pending_value_=target;
                    pending_generation_=backend_.runtime_status().parameter_write_generation; break;
                }
                changed_[i].store(true,std::memory_order_release);
            }
        }
        backend_.set_mix(get(Mix));
        const float* in[2]={c.inputs?c.inputs[0]:nullptr,c.inputs?c.inputs[1]:nullptr};
        float* out[2]={c.outputs?c.outputs[0]:nullptr,c.outputs?c.outputs[1]:nullptr};
        backend_.process(in,out,static_cast<std::size_t>(std::max(0,c.numFrames)));
    }
private:
    SmallPlateBackend backend_;
    bool ready_=false,pending_=false;
    int active_parameter_=-1,pending_value_=0;
    std::uint64_t pending_generation_=0;
    std::array<int,kMapped> applied_{};
    std::array<std::atomic<bool>,kMapped> changed_{};
};

#ifndef TROLLFX_FORCE_PLUGIN_TEST
namespace { void set_parameter(AEffect* e,VstInt32 i,float v) { if(e&&e->object) static_cast<SmallPlatePlugin*>(e->object)->setVst2Parameter(i,v); } }
extern "C" MPC_EXPORT AEffect* VSTPluginMain(audioMasterCallback host) {
    if(host!=nullptr&&host(nullptr,audioMasterVersion,0,0,nullptr,0.0f)==0) return nullptr;
    auto* e=mpc::detail::createEffect(new SmallPlatePlugin(),host); if(e)e->setParameter=&set_parameter; return e;
}
#if defined(__APPLE__)
extern "C" MPC_EXPORT AEffect* main_macho(audioMasterCallback host) { return VSTPluginMain(host); }
#endif
#endif

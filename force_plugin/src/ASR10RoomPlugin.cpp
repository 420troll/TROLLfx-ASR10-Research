// SPDX-License-Identifier: GPL-3.0-only
#include "mpc_plugin.h"
#include "ASR10RoomBackend.h"
#include "trollfx/es5510_room_v02_mappings.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <string>
#include <vector>

namespace {
std::vector<std::string> choices(int first, int last, bool signed_values=false) {
    std::vector<std::string> out;
    out.reserve(static_cast<std::size_t>(last-first+1));
    for (int i=first; i<=last; ++i) {
        if (signed_values && i>0) out.push_back("+"+std::to_string(i));
        else out.push_back(std::to_string(i));
    }
    return out;
}
}

class ASR10RoomPlugin final : public mpc::Plugin {
    enum : int { Decay, LowFreqDecay, Diffusion, HFDamping, HFBandwidth,
                 DetuneRate, DetuneAmount, PreDelay, Mix };
    static constexpr std::size_t kMappedParameters=8;
    static mpc::PluginInfo info() {
        mpc::PluginInfo p; p.name="TROLLfx ASR10 ROOM Shared V0.2";
        p.vendor="TROLLfx"; p.uniqueId=MPC_FOURCC('T','R','R','3'); p.version=201;
        p.isInstrument=false; p.numInputs=2; p.numOutputs=2; return p;
    }
    static int display_value(const ASR10RoomPlugin& self, int i) noexcept {
        const int value=self.getInt(i);
        return i==LowFreqDecay ? value-99 : value;
    }
    static trollfx::es5510::room_v02::Group make_group(int i, int value, bool increasing) noexcept {
        using namespace trollfx::es5510::room_v02;
        switch(i) {
        case Decay: return decay(value,increasing);
        case LowFreqDecay: return low_freq_decay(value);
        case Diffusion: return diffusion(value);
        case HFDamping: return high_freq_damping(value);
        case HFBandwidth: return high_freq_bandwidth(value);
        case DetuneRate: return detune_rate(value);
        case DetuneAmount: return detune_amount(value);
        case PreDelay: return pre_delay(value);
        default: return {};
        }
    }
public:
    ASR10RoomPlugin() : mpc::Plugin(info()) {
        addParam(mpc::choiceParam("decay_time","DECAY TIME",choices(0,99),64));
        addParam(mpc::choiceParam("low_freq_decay","LOW FREQ DECAY",choices(-99,99,true),105));
        addParam(mpc::choiceParam("diffusion","DIFFUSION",choices(0,99),50));
        addParam(mpc::choiceParam("hi_freq_damping","HI FREQ DAMPING",choices(0,99),9));
        addParam(mpc::choiceParam("hi_freq_bandwidth","HI FREQ BANDWIDTH",choices(0,99),84));
        addParam(mpc::choiceParam("detune_rate","DETUNE RATE",choices(0,99),26));
        addParam(mpc::choiceParam("detune_amount","DETUNE AMT",choices(0,99),8));
        addParam(mpc::choiceParam("pre_delay","PRE-DELAY TIME",choices(0,500),1));
        addParam(mpc::floatParam("mix","Mix",0.0f,100.0f,35.0f,"%",0));
    }
    void setVst2Parameter(int i,float v) noexcept {
        if(i>=0&&i<numParams()&&std::isfinite(v)) setNormalised(i,v);
    }
    void prepare(double rate,int) override {
        ready_=backend_.prepare(rate);
        pending_=false; pending_generation_=0; active_parameter_=-1;
        for(std::size_t i=0;i<kMappedParameters;++i) {
            applied_[i]=default_value(static_cast<int>(i));
            changed_[i].store(false,std::memory_order_relaxed);
        }
    }
    void reset() override {}
    void parameterChanged(int i,float) override {
        if(i>=0&&i<static_cast<int>(kMappedParameters)) changed_[static_cast<std::size_t>(i)].store(true,std::memory_order_release);
    }
    bool formatValue(int i,float plain,std::string& out) override {
        const int value=static_cast<int>(std::lround(plain));
        if(i==LowFreqDecay) {
            const int shown=value-99;
            out=(shown>0?"+":"")+std::to_string(shown);
        }
        else if(i==PreDelay) out=std::to_string(value)+" ms";
        else if(i==Mix) out=std::to_string(value)+"%";
        else return false;
        return true;
    }
    void process(mpc::ProcessContext& c) override {
        if(!ready_) { if(c.outputs) for(int ch=0;ch<2;++ch) if(c.outputs[ch]) std::fill_n(c.outputs[ch],std::max(0,c.numFrames),0.0f); return; }
        backend_.set_mix(get(Mix));
        const auto status=backend_.runtime_status();
        if(pending_ && status.parameter_write_applied_generation>=pending_generation_) {
            if(active_parameter_>=0) applied_[static_cast<std::size_t>(active_parameter_)]=pending_value_;
            pending_=false; active_parameter_=-1;
        }
        if(!pending_ && status.parameter_writes_pending==0) {
            // Coalesce rapid touchscreen edits: at most one ordered register group is queued,
            // and the next group uses the latest host value once the previous group applies.
            for(std::size_t i=0;i<kMappedParameters;++i) {
                const int target=display_value(*this,static_cast<int>(i));
                const bool notified=changed_[i].exchange(false,std::memory_order_acq_rel);
                if(target==applied_[i]) continue;
                if(!notified && target==applied_[i]) continue;
                const auto group=make_group(static_cast<int>(i),target,target>applied_[i]);
                if(group.count && backend_.set_register_group(group.writes.data(),group.count)) {
                    pending_=true; active_parameter_=static_cast<int>(i); pending_value_=target;
                    pending_generation_=backend_.runtime_status().parameter_write_generation;
                    break;
                }
                changed_[i].store(true,std::memory_order_release);
            }
        }
        const float* in[2]={c.inputs?c.inputs[0]:nullptr,c.inputs?c.inputs[1]:nullptr};
        float* out[2]={c.outputs?c.outputs[0]:nullptr,c.outputs?c.outputs[1]:nullptr};
        backend_.process(in,out,static_cast<std::size_t>(std::max(0,c.numFrames)));
    }
private:
    static int default_value(int i) noexcept {
        constexpr std::array<int,8> defaults{{64,6,50,9,84,26,8,1}};
        return defaults[static_cast<std::size_t>(i)];
    }
    ASR10RoomBackend backend_;
    bool ready_=false, pending_=false;
    int active_parameter_=-1, pending_value_=0;
    std::uint64_t pending_generation_=0;
    std::array<int,kMappedParameters> applied_{};
    std::array<std::atomic<bool>,kMappedParameters> changed_{};
};

#ifndef TROLLFX_FORCE_PLUGIN_TEST
namespace { void set_parameter(AEffect* e,VstInt32 i,float v) { if(e&&e->object) static_cast<ASR10RoomPlugin*>(e->object)->setVst2Parameter(i,v); } }
extern "C" MPC_EXPORT AEffect* VSTPluginMain(audioMasterCallback host) {
    if(host!=nullptr&&host(nullptr,audioMasterVersion,0,0,nullptr,0.0f)==0) return nullptr;
    auto* e=mpc::detail::createEffect(new ASR10RoomPlugin(),host); if(e)e->setParameter=&set_parameter; return e;
}
#if defined(__APPLE__)
extern "C" MPC_EXPORT AEffect* main_macho(audioMasterCallback host){return VSTPluginMain(host);}
#endif
#endif

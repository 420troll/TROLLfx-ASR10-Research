// SPDX-License-Identifier: GPL-3.0-only
#include "mpc_plugin.h"
#include "ASR10RoomBackend.h"
#include "room_parameters_generated.hpp"
#include <algorithm>
#include <cmath>
#include <string>

class ASR10RoomPlugin final : public mpc::Plugin {
    enum : int { Decay, LowFreqDecay, Diffusion, HFDamping, HFBandwidth,
                 DetuneRate, DetuneAmount, PreDelay, Mix };
    static constexpr std::size_t kMappedParameters=trollfx::generated::trr3::kDspMappedParameterCount;
    static mpc::PluginInfo info() {
        mpc::PluginInfo p; p.name="TROLLfx ASR10 ROOM Shared V0.2";
        p.vendor="TROLLfx"; p.uniqueId=MPC_FOURCC('T','R','R','3'); p.version=201;
        p.isInstrument=false; p.numInputs=2; p.numOutputs=2; return p;
    }
    static int display_value(const ASR10RoomPlugin& self, int i) noexcept {
        const int value=self.getInt(i);
        return i==LowFreqDecay ? value-99 : value;
    }
public:
    ASR10RoomPlugin() : mpc::Plugin(info()) {
        trollfx::generated::trr3::register_parameters(*this);
    }
    void setVst2Parameter(int i,float v) noexcept {
        if(i>=0&&i<numParams()&&std::isfinite(v)) setNormalised(i,v);
    }
    void prepare(double rate,int) override {
        ready_=backend_.prepare(rate);
    }
    void reset() override {}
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
        for(std::size_t i=0;i<kMappedParameters;++i)
            backend_.set_parameter(static_cast<trollfx::es5510::RoomParameter>(i),
                                   display_value(*this,static_cast<int>(i)));
        backend_.set_mix(get(Mix));
        const float* in[2]={c.inputs?c.inputs[0]:nullptr,c.inputs?c.inputs[1]:nullptr};
        float* out[2]={c.outputs?c.outputs[0]:nullptr,c.outputs?c.outputs[1]:nullptr};
        backend_.process(in,out,static_cast<std::size_t>(std::max(0,c.numFrames)));
    }
private:
    ASR10RoomBackend backend_;
    bool ready_=false;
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

// SPDX-License-Identifier: GPL-3.0-only
#include "mpc_plugin.h"
#include "SmallPlateBackend.h"
#include "small_plate_parameters_generated.hpp"
#include <algorithm>
#include <cmath>
#include <string>

#if __has_include("small_plate_build_config.h")
#include "small_plate_build_config.h"
#endif
#ifndef TROLLFX_SMALL_PLATE_PLUGIN_NAME
#define TROLLFX_SMALL_PLATE_PLUGIN_NAME "TROLLfx ASR10 PLATE V0.2"
#define TROLLFX_SMALL_PLATE_VERSION 200
#define TROLLFX_SMALL_PLATE_PLUGIN_UID MPC_FOURCC('T','R','P','1')
#define TROLLFX_SMALL_PLATE_GENERATED_NAMESPACE trp1
#endif

class SmallPlatePlugin final : public mpc::Plugin {
    enum : int { Decay, PreDelay, HFDamping, HFBandwidth, Diffusion1, Diffusion2,
                 DecayDefinition, ER1, ER2, ER3, ER4, Balance, Mix };
    static constexpr std::size_t kMapped=trollfx::generated::TROLLFX_SMALL_PLATE_GENERATED_NAMESPACE::kDspMappedParameterCount;
    static mpc::PluginInfo info() {
        mpc::PluginInfo p; p.name=TROLLFX_SMALL_PLATE_PLUGIN_NAME;
        p.vendor="TROLLfx"; p.uniqueId=TROLLFX_SMALL_PLATE_PLUGIN_UID; p.version=TROLLFX_SMALL_PLATE_VERSION;
        p.isInstrument=false; p.numInputs=2; p.numOutputs=2; return p;
    }
    static int value(const SmallPlatePlugin& self,int i) noexcept {
        if(i==Decay) return static_cast<int>(std::lround(self.get(Decay)*100.0f));
        const int raw=self.getInt(i);
        if(i==ER1||i==ER2||i==ER3||i==ER4||i==Balance) return raw-99;
        return raw;
    }
public:
    SmallPlatePlugin():mpc::Plugin(info()) {
        trollfx::generated::TROLLFX_SMALL_PLATE_GENERATED_NAMESPACE::register_parameters(*this);
    }
    void setVst2Parameter(int i,float v) noexcept {
        if(i>=0&&i<numParams()&&std::isfinite(v)) setNormalised(i,v);
    }
    void prepare(double rate,int) override {
        ready_=backend_.prepare(rate);
    }
    void reset() override {}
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
        for(std::size_t i=0;i<kMapped;++i)
            backend_.set_parameter(static_cast<trollfx::es5510::SmallPlateParameter>(i),
                                   value(*this,static_cast<int>(i)));
        backend_.set_mix(get(Mix));
        const float* in[2]={c.inputs?c.inputs[0]:nullptr,c.inputs?c.inputs[1]:nullptr};
        float* out[2]={c.outputs?c.outputs[0]:nullptr,c.outputs?c.outputs[1]:nullptr};
        backend_.process(in,out,static_cast<std::size_t>(std::max(0,c.numFrames)));
    }
private:
    SmallPlateBackend backend_;
    bool ready_=false;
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

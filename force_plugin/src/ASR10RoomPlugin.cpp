// SPDX-License-Identifier: GPL-3.0-only
#include "mpc_plugin.h"
#include "ASR10RoomBackend.h"
#include "trollfx/es5510_room_v01_maps.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <string>
#include <vector>
namespace {
std::vector<std::string> choices(int first,int last) {
    std::vector<std::string> out; out.reserve(static_cast<std::size_t>(last-first+1));
    for(int i=first;i<=last;++i) out.push_back(std::to_string(i));
    return out;
}
}
class ASR10RoomPlugin final : public mpc::Plugin {
    enum : int { Decay=0, Mix=1 };
    static mpc::PluginInfo info() {
        mpc::PluginInfo p; p.name="TROLLfx ASR-10 ROOM V0.1";
        p.vendor="TROLLfx"; p.uniqueId=MPC_FOURCC('T','R','R','1'); p.version=100;
        p.isInstrument=false; p.numInputs=2; p.numOutputs=2; return p;
    }
public:
    ASR10RoomPlugin():mpc::Plugin(info()) {
        addParam(mpc::choiceParam("decay_time","DECAY TIME",choices(0,99),64));
        addParam(mpc::floatParam("mix","Mix",0.0f,100.0f,35.0f,"%",0));
    }
    void setVst2Parameter(int i,float v) noexcept { if(i>=0&&i<numParams()&&std::isfinite(v)) setNormalised(i,v); }
    void prepare(double rate,int) override {
        ready_=backend_.prepare(rate); applied_decay_=64; pending_=false; pending_generation_=0;
    }
    void reset() override {}
    void parameterChanged(int i,float) override { if(i==Decay) decay_changed_.store(true,std::memory_order_release); }
    bool formatValue(int i,float plain,std::string& out) override {
        if(i==Mix) { out=std::to_string(static_cast<int>(std::lround(plain)))+"%"; return true; }
        return false;
    }
    void process(mpc::ProcessContext& c) override {
        if(!ready_) { if(c.outputs) for(int ch=0;ch<2;++ch) if(c.outputs[ch]) std::fill_n(c.outputs[ch],std::max(0,c.numFrames),0.0f); return; }
        backend_.set_mix(get(Mix));
        auto status=backend_.runtime_status();
        if(pending_ && status.parameter_write_applied_generation>=pending_generation_) {
            applied_decay_=pending_value_; pending_=false;
        }
        const int target=std::clamp(getInt(Decay),0,99);
        const bool changed=decay_changed_.exchange(false,std::memory_order_acq_rel);
        if(!pending_ && target!=applied_decay_ && (changed || target!=applied_decay_)) {
            const bool up=target>applied_decay_;
            const auto& group=up ? trollfx::es5510::room_v01_maps::kDecayUp[static_cast<std::size_t>(target)]
                                 : trollfx::es5510::room_v01_maps::kDecayDown[static_cast<std::size_t>(target)];
            constexpr std::array<std::uint8_t,4> regs{{0x6e,0x03,0x04,0x05}};
            std::array<trollfx::es5510::ParameterPoint::RegisterWrite,4> writes{};
            for(std::size_t n=0;n<regs.size();++n) writes[n]={regs[n],group[n]};
            if(backend_.set_decay_group(writes.data(),writes.size())) {
                pending_=true; pending_value_=target;
                pending_generation_=backend_.runtime_status().parameter_write_generation;
            } else decay_changed_.store(true,std::memory_order_release);
        }
        const float* in[2]={c.inputs?c.inputs[0]:nullptr,c.inputs?c.inputs[1]:nullptr};
        float* out[2]={c.outputs?c.outputs[0]:nullptr,c.outputs?c.outputs[1]:nullptr};
        backend_.process(in,out,static_cast<std::size_t>(std::max(0,c.numFrames)));
    }
private:
    ASR10RoomBackend backend_;
    bool ready_=false, pending_=false;
    int applied_decay_=64,pending_value_=64;
    std::uint64_t pending_generation_=0;
    std::atomic<bool> decay_changed_{false};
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

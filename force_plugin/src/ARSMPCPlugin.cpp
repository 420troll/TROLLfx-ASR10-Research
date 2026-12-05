// SPDX-License-Identifier: GPL-3.0-only
// ARS MPC Force frontend: fixed host parameter identities, one live DSP engine.
#include "mpc_plugin.h"
#include "FactoryPackageProvider.h"
#include "ARSMPCIdentities.hpp"
#include "trollfx/fx_unit_controller.hpp"
#include "trollfx/fx_unit_editor_model.hpp"
#include "trollfx/fx_unit_raw_bank.hpp"
#include <array>
#include <atomic>
#include <chrono>
#include <thread>
#include <memory>
#include <cstdio>
namespace {
namespace u=trollfx::es5510::fx_unit;
namespace e=u::editor;
using namespace trollfx::es5510;
struct Bank {
    std::atomic<int> variation{0};
    int appliedVariation=0;
    std::array<int,32> display{},raw{};
    std::array<int,32> params{};
    std::array<int,3> sends{};
    int variationParam=-1;
};
std::string key(unsigned s,std::string_view id) {
    char prefix[8];std::snprintf(prefix,sizeof(prefix),"%02u_",s);
    return std::string(prefix)+std::string(id);
}
class ARSMPC final:public mpc::Plugin {
    static mpc::PluginInfo info() {
        mpc::PluginInfo i;i.name="ARS MPC V1.0";i.vendor="TROLLfx";
        i.uniqueId=MPC_FOURCC('A','R','M','1');i.version=1000;
        i.latencySamples=u::Controller::kLatency;return i;
    }
public:
    ARSMPC():mpc::Plugin(info()) {
        std::vector<std::string> names;
        for(const auto& d:u::kDefinitions)names.push_back(key(d.slot,d.name));
        addParam(mpc::choiceParam("effect","Effect",names,0));
        for(const auto& d:u::kDefinitions){
            auto& b=banks_[d.slot-1];b.params.fill(-1);b.sends.fill(-1);
            if(e::display_presets_available(d.slot)&&d.variation_count>1){
                std::vector<std::string> choices;
                for(unsigned v=0;v<d.variation_count;++v)choices.emplace_back(d.variation_names[v]);
                const auto id=key(d.slot,"variation");
                b.variationParam=addParam(mpc::choiceParam(id.c_str(),id.c_str(),choices,0));
            }
            for(unsigned k=0;k<3;++k)if(e::bus_enabled(d.slot,k)){
                auto id=key(d.slot,"send"+std::to_string(k+1));
                mpc::Param p;p.kind=mpc::Param::Kind::Int;p.id=id;p.name=id;
                p.min=0;p.max=100;p.def=(d.slot==4||d.slot==5)&&k==1?0:100;p.unit="%";
                b.sends[k]=addParam(p);
            }
            for(unsigned j=0;j<d.mapping_count;++j){
                const auto& m=d.mappings[j];auto id=key(d.slot,m.id);
                mpc::Param p;p.id=id;p.name=id;p.unit=std::string(m.units);
                // Include polarity in the exposed name, while stable saved-state ID stays unchanged.
                if(m.minimum<0)p.name+="~";
                p.kind=mpc::Param::Kind::Int;p.min=m.minimum;p.max=m.maximum;p.def=m.default_value;
                if(m.id=="decay")if(const auto* t=original_decay::table(d.slot)){
                    p.kind=mpc::Param::Kind::Choice;p.min=0;p.max=127;
                    p.def=original_decay::nearest(*t,m.default_value);
                    for(auto cs:*t){char buf[32];std::snprintf(buf,sizeof(buf),"%d.%02d s",cs/100,cs%100);p.choices.emplace_back(buf);}
                }
                if(e::guitar_cutoff(d.slot,m)){
                    p.kind=mpc::Param::Kind::Choice;p.min=0;p.max=filter_revision::kGuitarCutoffHz.size()-1;
                    p.def=e::normalized(d.slot,m,m.default_value)*p.max;
                    for(auto s:filter_revision::kGuitarCutoffLabels)p.choices.emplace_back(s);
                }
                b.params[j]=addParam(p);b.display[j]=m.default_value;
                b.raw[j]=u::presetRaw(d.slot,0,m,m.default_value);
            }
            b.variation.store(0);
        }
    }
    void setVst2Parameter(int index,float value) noexcept {if(std::isfinite(value))setNormalised(index,value);}
    ~ARSMPC() override {stopWorker();}
    void prepare(double rate,int) override {
        stopWorker();controller_.reset();
        if(!std::isfinite(rate)||rate<8000||rate>192000)return;
        rate_=rate;failed_.store(0);
        try{controller_=std::make_unique<u::Controller>();stop_.store(false);
            worker_=std::thread([this]{worker();});}
        catch(...){stopWorker();controller_.reset();}
    }
    void reset() override {
        // Re-establish factory aliases before applying restored host values.
        for(auto& bank:banks_)bank.appliedVariation=-1;
    }
    void parameterChanged(int index,float plain) override {
        if(!std::isfinite(plain))return;
        for(const auto& d:u::kDefinitions){auto& b=banks_[d.slot-1];
            if(index!=b.variationParam||index<0)continue;
            const int v=std::clamp(int(std::lround(plain)),0,int(d.variation_count)-1);
            if(b.variation.exchange(v)==v)return;
            for(unsigned j=0;j<d.mapping_count;++j){int val=0;if(d.default_value(v,j,val))
                setNormalised(b.params[j],float(e::normalized(d.slot,d.mappings[j],val)));}
            return;
        }
    }
    void process(mpc::ProcessContext& c) override {
        if(!c.outputs||c.numOutputs<2||!c.outputs[0]||!c.outputs[1]||c.numFrames<=0)return;
        const float* in[2]={c.inputs&&c.numInputs>0?c.inputs[0]:nullptr,c.inputs&&c.numInputs>1?c.inputs[1]:nullptr};
        float* out[2]={c.outputs[0],c.outputs[1]};
        if(!controller_){for(int k=0;k<2;++k)std::fill_n(out[k],c.numFrames,0.f);return;}
        sync(controller_->active_slot());
        controller_->process(in,out,c.numFrames,[this](EffectSlot slot) noexcept {sync(slot);});
        // Do not return an unprocessed fourth path if no factory package is active.
        if(!controller_->active_slot()||failed_.load()==selected())
            for(int k=0;k<2;++k)std::fill_n(out[k],c.numFrames,0.f);
    }
private:
    unsigned selected() const noexcept {
        const auto n=getNormalised(0);
        return std::isfinite(n)?unsigned(e::discrete(n,50)+1):1;
    }
    void sync(unsigned slot) noexcept {
        if(slot<1||slot>50)return;
        const auto& d=*u::find(slot);auto& b=banks_[slot-1];
        int v=0;if(b.variationParam>=0)v=e::discrete(getNormalised(b.variationParam),d.variation_count);
        // Refresh factory raw aliases on the audio thread; saved/automated SDK
        // parameter values remain authoritative.
        if(v!=b.appliedVariation){
            for(unsigned j=0;j<d.mapping_count;++j){int val=0;
                if(!d.default_value(v,j,val))continue;
                b.display[j]=val;b.raw[j]=u::presetRaw(slot,v,d.mappings[j],val);
            }
            b.appliedVariation=v;
        }
        for(unsigned k=0;k<3;++k)if(b.sends[k]>=0){
            float n=getNormalised(b.sends[k]);if(std::isfinite(n))controller_->set_send(slot,k,e::discrete(n,101));
        }
        for(unsigned j=0;j<d.mapping_count;++j){
            const auto& m=d.mappings[j];float n=getNormalised(b.params[j]);if(!std::isfinite(n))continue;
            const int val=e::native_value(slot,m,n);
            if(m.original_raw_domain){
                if(val!=b.display[j])b.raw[j]=original_parameter::assign_display(b.raw[j],val,m.minimum<0);
                controller_->set_raw_parameter(slot,m.id,b.raw[j]);
            }else controller_->set_parameter(slot,m.id,val);
            b.display[j]=val;
        }
    }
    void stopWorker(){stop_.store(true);if(worker_.joinable())worker_.join();}
    void worker() noexcept {
        unsigned last=0;
        while(!stop_.load()){
            controller_->collect_retired();
            auto slot=selected();
            if(slot!=last&&controller_->can_stage()){
                try{
                    FactoryPackageProvider provider(kARSMPCIdentities[slot-1]);
                    if(auto* package=provider.package()){
                        auto result=controller_->stage(*package,rate_,u::InputPolicy::EffectDefault);
                        if(result!=u::StageResult::Busy){last=slot;failed_.store(result==u::StageResult::Queued?0:slot);}
                    }else {last=slot;failed_.store(slot);}
                }catch(...){last=slot;failed_.store(slot);}
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }
    std::array<Bank,50> banks_{};
    std::unique_ptr<u::Controller> controller_;
    std::atomic<bool> stop_{true};
    std::atomic<unsigned> failed_{0};
    std::thread worker_;double rate_=44100;
};
}
namespace {
void setFinite(AEffect* effect,VstInt32 index,float value){
    if(effect&&effect->object)static_cast<ARSMPC*>(effect->object)->setVst2Parameter(index,value);
}
}
extern "C" MPC_EXPORT AEffect* VSTPluginMain(audioMasterCallback host){
    if(host&&host(nullptr,audioMasterVersion,0,0,nullptr,0.f)==0)return nullptr;
    try{auto* effect=mpc::detail::createEffect(new ARSMPC(),host);
        if(effect)effect->setParameter=&setFinite;return effect;
    }catch(...){return nullptr;}
}

// SPDX-License-Identifier: GPL-3.0-only
// ROM-42 factory-program preview. Identity and available serial inputs come from validated assets.
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "public.sdk/source/vst/vstparameters.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/base/ustring.h"
#include "base/source/fstreamer.h"
#include "trollfx/factory_program_controller.hpp"
#include "FactoryPackageProvider.h"
#include "FactoryMappedParameters.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <cstdio>

FactoryPackageProvider make_factory_provider();

namespace {
using namespace Steinberg;
using namespace Steinberg::Vst;
using generated_factory_mapping::kMappings;
constexpr ParamID kMix=0, kBypass=1, kMappedBase=2;
constexpr ParamID kInputRoute=kMappedBase+static_cast<ParamID>(kMappings.size());
constexpr ParamID kVariation=kInputRoute+1;
constexpr int32 kCount=static_cast<int32>(kVariation+1);
using generated_factory_mapping::kInputPorts;
#if defined(TROLLFX_ROM42_TABLE_REVISION)
constexpr int32 kStateMagic=0x52343232;
#else
constexpr int32 kStateMagic=0x52343231; // R421
#endif
#if defined(TROLLFX_ROM42_TABLE_REVISION)
const FUID kUID(0x8D21B964,0x7C054F62,0xA91E2742,0x42C1A702);
#else
const FUID kUID(0x8D21B964,0x7C054F62,0xA91E2742,0x42C1A701);
#endif

class FactoryPreviewEffect final : public SingleComponentEffect {
public:
    FactoryPreviewEffect():controller_(kMappings.data(),kMappings.size(),kInputPorts.data(),kInputPorts.size()) {}
    static FUnknown* createInstance(void*) {
        return static_cast<IAudioProcessor*>(new FactoryPreviewEffect);
    }
    tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE {
        controller_.enableProductionRouting();
        const auto result=SingleComponentEffect::initialize(context);
        if(result!=kResultOk) return result;
        addAudioInput(STR16("Stereo In"),SpeakerArr::kStereo,kMain,BusInfo::kDefaultActive);
        addAudioOutput(STR16("Stereo Out"),SpeakerArr::kStereo,kMain,BusInfo::kDefaultActive);
        auto* mix=new RangeParameter(STR16("Mix"),kMix,STR16("%"),0,100,100,100,ParameterInfo::kCanAutomate);
        mix->setPrecision(0); parameters.addParameter(mix);
        parameters.addParameter(STR16("Bypass"),nullptr,1,0,
            ParameterInfo::kCanAutomate|ParameterInfo::kIsBypass,kBypass);
        for(std::size_t i=0;i<kMappings.size();++i) {
            const auto& m=kMappings[i];
            if(m.id=="ratio" || m.id=="attack" || m.id=="release" || m.id=="gate_release") {
                String128 label{}; UString(label,128).fromAscii(m.label.data());
                const auto id=kMappedBase+static_cast<ParamID>(i);
                auto* choice=new StringListParameter(label,id,nullptr,
                    ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
                if(m.id=="ratio") {
                    for(auto* name:generated_factory_mapping::kRatioNames) {
                        String128 s{};UString(s,128).fromAscii(name);choice->appendString(s);
                    }
                } else if(m.id=="attack") {
                    for(int us:generated_factory_mapping::kAttackUs) {
                        char buf[32]{};
                        if(us<1000)std::snprintf(buf,sizeof(buf),"%d us",us);
                        else std::snprintf(buf,sizeof(buf),"%d ms",us/1000);
                        String128 s{};UString(s,128).fromAscii(buf);choice->appendString(s);
                    }
                } else {
                    for(int ms:generated_factory_mapping::kReleaseMs) {
                        char buf[32]{};std::snprintf(buf,sizeof(buf),"%d ms",ms);
                        String128 s{};UString(s,128).fromAscii(buf);choice->appendString(s);
                    }
                }
                parameters.addParameter(choice);
                setParamNormalized(id,double(m.default_value-m.minimum)/double(m.maximum-m.minimum));
                continue;
            }
            String128 label{},units{};
            UString(label,128).fromAscii(m.label.data());
            UString(units,128).fromAscii(m.units.data());
            auto* p=new RangeParameter(label,kMappedBase+static_cast<ParamID>(i),
                m.units.empty()?nullptr:units,m.minimum,m.maximum,m.default_value,
                m.maximum-m.minimum,ParameterInfo::kCanAutomate);
            p->setPrecision(0); parameters.addParameter(p);
        }
        auto* route=new StringListParameter(STR16("Input"),kInputRoute,nullptr,
            ParameterInfo::kIsHidden|ParameterInfo::kIsList);
        route->appendString(STR16("Factory"));
        for(auto port:kInputPorts) {
            String128 label{};
            const char name[]={'S','E','R',char('0'+port),0};
            UString(label,128).fromAscii(name);route->appendString(label);
        }
        parameters.addParameter(route);
        auto* variation=new StringListParameter(STR16("Var"),kVariation,nullptr,
            ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
        for(const auto* name:generated_factory_mapping::kVariationNames) {
            String128 label{}; UString(label,128).fromAscii(name); variation->appendString(label);
        }
        parameters.addParameter(variation);
        provider_.reset(new FactoryPackageProvider(make_factory_provider()));
        if(!provider_->package() || !controller_.prepare(*provider_->package(),48000.0)) return kResultFalse;
        applyAll();
        return kResultOk;
    }
    tresult PLUGIN_API setupProcessing(ProcessSetup& setup) SMTG_OVERRIDE {
        if(!provider_ || !provider_->package() ||
            !controller_.prepare(*provider_->package(),setup.sampleRate)) return kResultFalse;
        latency_=static_cast<uint32>(std::ceil(setup.sampleRate /
            provider_->package()->descriptor.factory_reference_rate_hz)+1.0);
        applyAll();
        return SingleComponentEffect::setupProcessing(setup);
    }
    uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE { return latency_; }
    tresult PLUGIN_API canProcessSampleSize(int32 s) SMTG_OVERRIDE {
        return s==kSample32?kResultTrue:kResultFalse;
    }
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement* in,int32 ni,
        SpeakerArrangement* out,int32 no) SMTG_OVERRIDE {
        if(ni!=1 || no!=1 || !in || !out || in[0]!=SpeakerArr::kStereo ||
           out[0]!=SpeakerArr::kStereo) return kResultFalse;
        return SingleComponentEffect::setBusArrangements(in,ni,out,no);
    }
    tresult PLUGIN_API process(ProcessData& d) SMTG_OVERRIDE {
        if(auto* changes=d.inputParameterChanges) {
            for(int pass=0;pass<2;++pass)
            for(int32 i=0;i<changes->getParameterCount();++i) {
                auto* q=changes->getParameterData(i);
                if(!q || q->getPointCount()<=0 || q->getParameterId()>=static_cast<ParamID>(kCount) || ((q->getParameterId()==kVariation)!=(pass==0))) continue;
                int32 offset=0; ParamValue v=0;
                if(q->getPoint(q->getPointCount()-1,offset,v)==kResultOk && std::isfinite(v)) {
                    v=std::clamp(v,0.0,1.0);
                    setParamNormalized(q->getParameterId(),v);
                    if(q->getParameterId()==kVariation) recallVariation(v);
                    else apply(q->getParameterId(),v);
                }
            }
        }
        publishVariation(d.outputParameterChanges);
        if(d.numSamples<=0 || d.numOutputs<1 || !d.outputs ||
            d.outputs[0].numChannels<2 || !d.outputs[0].channelBuffers32) return kResultOk;
        float* out[2]{d.outputs[0].channelBuffers32[0],d.outputs[0].channelBuffers32[1]};
        if(!out[0] || !out[1]) return kResultOk;
        const float* in[2]{nullptr,nullptr};
        if(d.numInputs>0 && d.inputs && d.inputs[0].numChannels>=2 && d.inputs[0].channelBuffers32) {
            in[0]=d.inputs[0].channelBuffers32[0]; in[1]=d.inputs[0].channelBuffers32[1];
        }
        d.outputs[0].silenceFlags=0;
        if(bypass_) {
            for(int32 i=0;i<d.numSamples;++i) {
                const float l=in[0]?in[0][i]:0.0f, r=in[1]?in[1][i]:0.0f;
                out[0][i]=l; out[1][i]=r;
            }
        } else controller_.process(in,out,static_cast<std::size_t>(d.numSamples));
        return kResultOk;
    }
    tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE {
        IBStreamer s(state,kLittleEndian);
        if(!s.writeInt32(kStateMagic)||!s.writeInt32(kCount)) return kResultFalse;
        for(int32 i=0;i<kCount;++i) if(!s.writeDouble(getParamNormalized(i))) return kResultFalse;
        return kResultOk;
    }
    tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE {
        IBStreamer s(state,kLittleEndian); int32 magic=0,count=0;
        if(!s.readInt32(magic)||!s.readInt32(count)||magic!=kStateMagic||count!=kCount) return kResultFalse;
        std::array<double,kCount> values{};
        values[kMix]=1.0;
        values[kBypass]=0.0;
        for(std::size_t i=0;i<kMappings.size();++i) {
            const auto& m=kMappings[i];
            values[kMappedBase+i]=double(m.default_value-m.minimum)/double(m.maximum-m.minimum);
        }
        for(int32 i=0;i<count;++i) {
            auto& v=values[i];
            if(!s.readDouble(v)||!std::isfinite(v)) return kResultFalse;
            v=std::clamp(v,0.0,1.0);
        }
        for(int32 i=0;i<kCount;++i) {setParamNormalized(i,values[i]);apply(i,values[i]);}
        return kResultOk;
    }
    IPlugView* PLUGIN_API createView(FIDString) SMTG_OVERRIDE {return nullptr;}
    OBJ_METHODS(FactoryPreviewEffect,SingleComponentEffect)
    tresult PLUGIN_API queryInterface(const TUID iid,void** obj) SMTG_OVERRIDE {
        return SingleComponentEffect::queryInterface(iid,obj);
    }
    REFCOUNT_METHODS(SingleComponentEffect)
private:
    void recallVariation(ParamValue v) noexcept {
        const auto next=static_cast<std::size_t>(std::llround(v*3.0));
        for(std::size_t i=0;i<kMappings.size();++i) {
            const auto& m=kMappings[i];
            const auto value=generated_factory_mapping::variationDefault(next,m.id);
            const auto id=kMappedBase+static_cast<ParamID>(i);
            const auto normalized=double(value-m.minimum)/double(m.maximum-m.minimum);
            setParamNormalized(id,normalized);
            controller_.setParameter(m.id,value);
        }
        variation_pending_=true;
    }
    void publishVariation(IParameterChanges* changes) noexcept {
        if(!variation_pending_ || !changes) return;
        bool complete=true;
        for(std::size_t i=0;i<kMappings.size();++i) {
            const auto id=kMappedBase+static_cast<ParamID>(i);
            int32 qi=0,pi=0;
            auto* q=changes->addParameterData(id,qi);
            if(!q || q->addPoint(0,getParamNormalized(id),pi)!=kResultOk) complete=false;
        }
        variation_pending_=!complete;
    }
    void apply(ParamID id,ParamValue v) noexcept {
        if(id==kMix) controller_.setMix(static_cast<float>(v*100.0));
        else if(id==kBypass) bypass_=v>=0.5;
        else if(id==kInputRoute) {
            const auto selected=static_cast<std::size_t>(std::llround(v*kInputPorts.size()));
            const auto port=selected==0 && provider_ && provider_->package()
                ? provider_->package()->descriptor.routing.input_port
                : selected>0 ? kInputPorts[selected-1] : kInputPorts[0];
            for(std::size_t i=0;i<kInputPorts.size();++i)
                controller_.setInputBusLevel(i,kInputPorts[i]==port?100:0);
        }
        else if(id>=kMappedBase && id<kInputRoute) {
            const auto& m=kMappings[id-kMappedBase];
            controller_.setParameter(m.id,static_cast<int32>(std::llround(
                m.minimum+v*(m.maximum-m.minimum))));
        }
    }
    void applyAll() noexcept {
        for(int32 i=0;i<kCount;++i) apply(i,getParamNormalized(i));
    }
    std::unique_ptr<FactoryPackageProvider> provider_;
    trollfx::es5510::FactoryProgramController controller_;
    bool bypass_=false;
    bool variation_pending_=false;
    uint32 latency_=3;
};
}
#if defined(TROLLFX_ROM42_TABLE_REVISION)
static constexpr char kTablePluginName[]="ASR42 EQ+Comp V0.2";
static constexpr char kTablePluginVersion[]="0.2.0";
#else
static constexpr char kTablePluginName[]="ASR42 EQ+Comp V0.1";
static constexpr char kTablePluginVersion[]="0.1.0";
#endif
BEGIN_FACTORY_DEF("TROLLfx","https://trollfx.audio","support@trollfx.audio")
    DEF_CLASS2(INLINE_UID_FROM_FUID(kUID),PClassInfo::kManyInstances,
        kVstAudioEffectClass,kTablePluginName,0,
        Steinberg::Vst::PlugType::kFx,kTablePluginVersion,kVstVersionString,
        FactoryPreviewEffect::createInstance)
END_FACTORY

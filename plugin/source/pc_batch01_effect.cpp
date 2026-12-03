// SPDX-License-Identifier: GPL-3.0-only
// Shared batch VST3 frontend; compile against the generated per-slot header.
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "public.sdk/source/vst/vstparameters.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/base/ustring.h"
#include "base/source/fstreamer.h"
#include "trollfx/factory_program_controller.hpp"
#include "trollfx/factory_raw_variations.hpp"
#include "trollfx/original_parameter_conversion.hpp"
#include "FactoryPackageProvider.h"
#include "FactoryMappedParameters.hpp"
#if defined(TROLLFX_PC_EXPERIMENTAL10)
#include "trollfx/fx_unit_editor_model.hpp"
#include <string>
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>

FactoryPackageProvider make_factory_provider();

namespace {
using namespace Steinberg;
using namespace Steinberg::Vst;
using generated_factory_mapping::kMappings;
constexpr ParamID kMix=0, kBypass=1, kMappedBase=2;
#if defined(TROLLFX_PC_EXPERIMENTAL10)
constexpr double kDefaultMix=35.0;
#elif defined(TROLLFX_PC_FINAL_FILTER)
constexpr double kDefaultMix=generated_factory_mapping::kRevisionMixDefault;
#elif defined(TROLLFX_PC_BATCH06)
constexpr double kDefaultMix=generated_factory_mapping::kFinalMixDefault;
#elif defined(TROLLFX_PC_BATCH04)
constexpr double kDefaultMix=100.0;
#else
constexpr double kDefaultMix=35.0;
#endif
constexpr bool kSplitInput=generated_factory_mapping::kSplitInput;
constexpr ParamID kMappedEnd=kMappedBase+static_cast<ParamID>(kMappings.size());
constexpr ParamID kInputRoute=kMappedEnd;
constexpr ParamID kVariation=kMappedEnd+(kSplitInput?0:1);
constexpr ParamID kSendBase=kVariation+1;
constexpr int32 kLegacyCount=static_cast<int32>(kSendBase);
constexpr int32 kCount=kLegacyCount+3;
using generated_factory_mapping::kInputPorts;
constexpr int32 kStateMagic=generated_factory_mapping::kStateMagic;
const FUID kUID(0x8D21B964,0x7C054F62,generated_factory_mapping::kUidPart3,generated_factory_mapping::kUidPart4);

// Preserve native Hz values; only the new versioned guitar UI uses ordinal choices.
inline bool discreteGuitar(const trollfx::es5510::FactoryMappedParameter& m) noexcept {
#if defined(TROLLFX_PC_FINAL_FILTER)
    return generated_factory_mapping::kGuitarDiscrete&&m.id=="lowpass";
#else
    (void)m;return false;
#endif
}
inline double nativeNormalized(const trollfx::es5510::FactoryMappedParameter& m,int value) noexcept {
#if defined(TROLLFX_PC_FINAL_FILTER)
    if(discreteGuitar(m)){
        const auto& hz=trollfx::es5510::filter_revision::kGuitarCutoffHz;
        std::size_t best=0;
        for(std::size_t i=1;i<hz.size();++i)if(std::abs(value-hz[i])<std::abs(value-hz[best]))best=i;
        return double(best)/double(hz.size()-1);
    }
#endif
    return double(value-m.minimum)/double(m.maximum-m.minimum);
}
inline int nativeValue(const trollfx::es5510::FactoryMappedParameter& m,double normalized) noexcept {
#if defined(TROLLFX_PC_FINAL_FILTER)
    if(discreteGuitar(m)){
        const auto& hz=trollfx::es5510::filter_revision::kGuitarCutoffHz;
        return hz[std::size_t(std::llround(std::clamp(normalized,0.0,1.0)*double(hz.size()-1)))];
    }
#endif
    return int(std::llround(m.minimum+normalized*(m.maximum-m.minimum)));
}

#if defined(TROLLFX_PC_EXPERIMENTAL10)
inline std::string experimentalLabel(const trollfx::es5510::FactoryMappedParameter& m) {
    const auto id=m.id;
    constexpr auto slot=generated_factory_mapping::kSlot;
    if(id=="lf")return "Low Frequency Decay";
    if(id=="hf_damp"||id=="damp")return "High Frequency Damping";
    if(id=="det_rate")return "Detune Rate";
    if(id=="det_amt")return "Detune Amount";
    if(id=="predelay")return "Pre-Delay";
    if(id=="bus1")return "Bus 1 Mix";
    if(id=="bus2")return "Bus 2 Mix";
    if(id=="bus3")return "Bus 3 Mix";
    if(id=="dly_time_l"||id=="delay_l")return "Delay Time Left";
    if(id=="dly_time_r"||id=="delay_r")return "Delay Time Right";
    if(id=="echo_time_l")return "Echo Time Left";
    if(id=="echo_time_r")return "Echo Time Right";
    if(id=="phase_fb")return "Phaser Feedback";
    if(id=="notch")return "Notch Depth";
    if(id=="sample_hold")return "Sample and Hold Rate";
    if(id=="regen")return "Delay Regeneration";
    if(id=="cross")return "Cross Regeneration";
    if(id=="damping")return "Regeneration Damping";
    if(id=="bass_fc")return "Bass Frequency";
    if(id=="treble_fc")return "Treble Frequency";
    if(id=="flange_rate")return "Flanger Rate";
    if(id=="flange_center")return "Flanger Center";
    if(id=="flange_feedback")return "Flanger Feedback";
    if(id=="chor_regen")return "Chorus Regeneration";
    if(id=="delay_regen")return "Delay Regeneration";
    if(id=="regen_l")return "Regeneration Left";
    if(id=="regen_r")return "Regeneration Right";
    if(id=="dry_ddl")return "Dry Signal to Delay";
    if(id=="dist_in")return "Distortion Input Gain";
    if(id=="dist_out")return "Distortion Output Gain";
    if(id=="speaker")return "Speaker Gain";
    if(id=="filter")return "Distortion Filter";
    if(id=="diff")return "Diffusion";
    if(slot==37){
        if(id=="rate")return "Phaser Rate";
        if(id=="width")return "Phaser Width";
        if(id=="center")return "Phaser Center";
        if(id=="feedback")return "Delay Feedback";
    }
    if(slot==35&&id=="width")return "Flanger Width";
    if((slot==39||slot==40)&&id.size()>=4){
        const char voice=id.back();
        if(voice=='1'||voice=='2'){
            const std::string prefix=std::string("Voice ")+voice+" ";
            if(id.substr(0,id.size()-1)=="semi")return prefix+"Semitones";
            if(id.substr(0,id.size()-1)=="fine")return prefix+"Fine Tune";
            if(id.substr(0,id.size()-1)=="vol")return prefix+"Volume";
            if(id.substr(0,id.size()-1)=="pan")return prefix+"Pan";
        }
    }
    return trollfx::es5510::fx_unit::editor::display_label(slot,m);
}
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
        // Preserve serialized parameter ID zero; factory-sum mode ignores host mix.
#if defined(TROLLFX_PC_FACTORY_SUM)
        auto* mix=new RangeParameter(STR16("Legacy Host Mix"),kMix,STR16("%"),0,100,100,100,ParameterInfo::kIsHidden);
#else
        auto* mix=new RangeParameter(STR16("Mix"),kMix,STR16("%"),0,100,kDefaultMix,100,ParameterInfo::kCanAutomate);
#endif
        mix->setPrecision(0); parameters.addParameter(mix);
        parameters.addParameter(STR16("Bypass"),nullptr,1,0,
            ParameterInfo::kCanAutomate|ParameterInfo::kIsBypass,kBypass);
        for(std::size_t i=0;i<kMappings.size();++i) {
            const auto& m=kMappings[i];
#if defined(TROLLFX_PC_FINAL_FILTER)
            if(discreteGuitar(m)){
                auto* p=new StringListParameter(STR16("Low Pass"),kMappedBase+static_cast<ParamID>(i),nullptr,ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
                for(const auto* name:trollfx::es5510::filter_revision::kGuitarCutoffLabels){
                    String128 label{};UString(label,128).fromAscii(name);p->appendString(label);
                }
                p->setNormalized(nativeNormalized(m,m.default_value));parameters.addParameter(p);continue;
            }
#endif
#if defined(TROLLFX_PC_BATCH04)
            if(m.id=="ratio") {
                auto* p=new StringListParameter(STR16("Ratio"),kMappedBase+static_cast<ParamID>(i),nullptr,ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
                for(const auto* name:generated_factory_mapping::kRatioLabels) {
                    String128 label{};UString(label,128).fromAscii(name);p->appendString(label);
                }
                p->setNormalized(double(m.default_value)/34.0);
                parameters.addParameter(p);continue;
            }
#endif
            if(m.id=="lr_lfo_phase") {
                auto* p=new StringListParameter(STR16("L/R LFO"),kMappedBase+static_cast<ParamID>(i),nullptr,ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
                p->appendString(STR16("Out of phase")); p->appendString(STR16("In phase"));
                parameters.addParameter(p); continue;
            }
            String128 label{},units{};
            #if defined(TROLLFX_PC_EXPERIMENTAL10)
            const auto full=experimentalLabel(m);
            UString(label,128).fromAscii(full.c_str());
#else
            UString(label,128).fromAscii(m.label.data());
#endif
            UString(units,128).fromAscii(m.units.data());
            auto* p=new RangeParameter(label,kMappedBase+static_cast<ParamID>(i),
                m.units.empty()?nullptr:units,m.minimum,m.maximum,m.default_value,
                m.maximum-m.minimum,ParameterInfo::kCanAutomate);
            p->setPrecision(0); parameters.addParameter(p);
        }
        for(unsigned bus=0;bus<3;++bus){
            String128 label{};
#if defined(TROLLFX_PC_FACTORY_SUM)
            constexpr unsigned slot=generated_factory_mapping::kSlot;
            const bool dry=bus==2&&(slot==6||slot==7||slot==8||slot==9);
            const char* titles[]={"Bus 1 Level","Bus 2 Level",dry?"Bus 3 Dry Level":"Bus 3 Level"};
            UString(label,128).fromAscii(titles[bus]);
            const unsigned serial[]={0,2,3};
            const bool active=std::find(kInputPorts.begin(),kInputPorts.end(),serial[bus])!=kInputPorts.end();
            auto* p=new RangeParameter(label,kSendBase+bus,STR16("%"),0,100,100,100,active?ParameterInfo::kCanAutomate:ParameterInfo::kIsHidden);
#else
            const char name[]="Bus 1 Input Send";
            char title[sizeof(name)]{};std::copy_n(name,sizeof(name),title);title[4]=char('1'+bus);
            UString(label,128).fromAscii(title);
            auto* p=new RangeParameter(label,kSendBase+bus,STR16("%"),0,100,100,100,ParameterInfo::kCanAutomate);
#endif
            p->setPrecision(0);parameters.addParameter(p);
        }
        if constexpr(!kSplitInput) {
        auto* route=new StringListParameter(STR16("Input"),kInputRoute,nullptr,
            ParameterInfo::kIsHidden|ParameterInfo::kIsList);
        route->appendString(STR16("Factory"));
        for(auto port:kInputPorts) {
            String128 label{};
            const char name[]={'S','E','R',char('0'+port),0};
            UString(label,128).fromAscii(name);route->appendString(label);
        }
#if defined(TROLLFX_PC_EXPERIMENTAL10)
        if constexpr(kInputPorts.size()>1)route->appendString(STR16("All inputs (split)"));
        if constexpr(generated_factory_mapping::kDefaultSplit)route->setNormalized(1.0);
#endif
        parameters.addParameter(route);
        }
        auto* variation=new StringListParameter(STR16("Variation"),kVariation,nullptr,
            ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
        for(const auto* name:generated_factory_mapping::kVariationNames) {
            String128 label{}; UString(label,128).fromAscii(name); variation->appendString(label);
        }
        parameters.addParameter(variation);
        provider_.reset(new FactoryPackageProvider(make_factory_provider()));
        if(!provider_->package() || !prepareController(48000.0)) return kResultFalse;
        applyAll();
        return kResultOk;
    }
    tresult PLUGIN_API setupProcessing(ProcessSetup& setup) SMTG_OVERRIDE {
        if(!provider_ || !provider_->package() ||
            !prepareController(setup.sampleRate)) return kResultFalse;
        double engineRate=provider_->package()->descriptor.factory_reference_rate_hz;
#if defined(TROLLFX_PC_EXPERIMENTAL10)
        if constexpr(generated_factory_mapping::kSlot==1)engineRate=48000.0;
#endif
        latency_=static_cast<uint32>(std::ceil(setup.sampleRate / engineRate)+1.0);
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
        if(!s.readInt32(magic)||!s.readInt32(count)||magic!=kStateMagic||(count!=kCount&&count!=kLegacyCount)) return kResultFalse;
        std::array<double,kCount> values{};
        values[kMix]=kDefaultMix/100.0;
        values[kBypass]=0.0;
        for(unsigned bus=0;bus<3;++bus)values[kSendBase+bus]=1.0;
        for(std::size_t i=0;i<kMappings.size();++i) {
            const auto& m=kMappings[i];
            values[kMappedBase+i]=nativeNormalized(m,m.default_value);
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
    bool prepareController(double rate) {
#if defined(TROLLFX_PC_EXPERIMENTAL10)
        if constexpr(generated_factory_mapping::kSlot==1)
            return controller_.prepareHallCompatibility(*provider_->package(),rate);
#endif
        return controller_.prepare(*provider_->package(),rate);
    }
    void recallVariation(ParamValue v) noexcept {
        const auto count=generated_factory_mapping::kVariationNames.size();
        const auto next=static_cast<std::size_t>(std::llround(std::clamp(v,0.0,1.0)*double(count-1)));
        for(std::size_t i=0;i<kMappings.size();++i) {
            const auto& m=kMappings[i];
            const auto value=generated_factory_mapping::variationDefault(next,m.id);
            const auto id=kMappedBase+static_cast<ParamID>(i);
            const auto normalized=nativeNormalized(m,value);
            setParamNormalized(id,normalized);
            int raw=0;
            if(m.original_raw_domain &&
               trollfx::es5510::factory_raw_variations::lookup(generated_factory_mapping::kSlot,next,m.id,raw) &&
               trollfx::es5510::original_parameter::display(raw)==value)
                controller_.setRawParameter(m.id,raw);
            else controller_.setParameter(m.id,value);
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
        else if(id>=kSendBase && id<kSendBase+3) controller_.setProductionSend(id-kSendBase,int(std::llround(v*100)));
        else if(!kSplitInput && id==kInputRoute) {
            #if defined(TROLLFX_PC_EXPERIMENTAL10)
            constexpr auto last=kInputPorts.size()+(kInputPorts.size()>1?1:0);
            const auto selected=static_cast<std::size_t>(std::llround(v*last));
            if(selected>kInputPorts.size()){
                for(std::size_t i=0;i<kInputPorts.size();++i)
                    controller_.setInputBusLevel(i,100/int(kInputPorts.size()));
                return;
            }
#else
            const auto selected=static_cast<std::size_t>(std::llround(v*kInputPorts.size()));
#endif
            const auto port=selected==0 && provider_ && provider_->package()
                ? provider_->package()->descriptor.routing.input_port
                : selected>0 ? kInputPorts[selected-1] : kInputPorts[0];
            for(std::size_t i=0;i<kInputPorts.size();++i)
                controller_.setInputBusLevel(i,kInputPorts[i]==port?100:0);
        }
        else if(id>=kMappedBase && id<kMappedEnd) {
            const auto& m=kMappings[id-kMappedBase];
            controller_.setParameter(m.id,nativeValue(m,v));
        }
    }
    void applyAll() noexcept {
        if constexpr(kSplitInput) {
            // Equal amplitude split, with conservative headroom for summed paths.
            constexpr int gain=100/static_cast<int>(kInputPorts.size());
            for(std::size_t i=0;i<kInputPorts.size();++i) controller_.setInputBusLevel(i,gain);
            // Preserve factory state except for corrected pan coefficients.
            controller_.refreshInitialParameter("pan1");
            controller_.refreshInitialParameter("pan3");
        }
        for(int32 i=0;i<kCount;++i) apply(i,getParamNormalized(i));
    }
    std::unique_ptr<FactoryPackageProvider> provider_;
    trollfx::es5510::FactoryProgramController controller_;
    bool bypass_=false;
    bool variation_pending_=false;
    uint32 latency_=3;
};
}
BEGIN_FACTORY_DEF("TROLLfx","https://trollfx.audio","support@trollfx.audio")
    DEF_CLASS2(INLINE_UID_FROM_FUID(kUID),PClassInfo::kManyInstances,
        kVstAudioEffectClass,generated_factory_mapping::kPluginName,0,
        Steinberg::Vst::PlugType::kFx,generated_factory_mapping::kPluginVersion,kVstVersionString,
        FactoryPreviewEffect::createInstance)
END_FACTORY

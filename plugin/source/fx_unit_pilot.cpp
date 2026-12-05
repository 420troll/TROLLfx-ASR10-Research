// SPDX-License-Identifier: GPL-3.0-only
// 50-effect collection candidate: one original-program engine, selected-effect custom editor.
// All asset loading and retired engine destruction are off the audio thread.
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "public.sdk/source/vst/vstparameters.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/base/ustring.h"
#include "base/source/fstreamer.h"
#include "trollfx/fx_unit_controller.hpp"
#include "trollfx/fx_unit_raw_bank.hpp"
#include "FxUnitCollectionIdentities.hpp"
#include "fx_unit_windows_editor.hpp"
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <thread>
namespace {
using namespace Steinberg;
using namespace Steinberg::Vst;
using namespace trollfx::es5510;
namespace unit=trollfx::es5510::fx_unit;
constexpr auto kSlots=unit::editor::kSlots;
constexpr unsigned kMaxControls=32;
constexpr ParamID kSelect=unit::editor::kSelect,kMix=unit::editor::kMix,kBypass=unit::editor::kBypass,kActive=unit::editor::kActive,kLoad=unit::editor::kLoad;
constexpr ParamID varID(EffectSlot slot){return unit::editor::variation_id(slot);}
constexpr ParamID controlID(EffectSlot slot,unsigned i){return unit::editor::control_id(slot,i);}
constexpr ParamID sendID(EffectSlot slot,unsigned bus){return varID(slot)+40+bus;}
constexpr int32 kPreviousV1Magic=0x46585011;
constexpr int32 kPreviousV101Magic=0x46585012;
constexpr int32 kPreviousARRMagic=0x41525201;
constexpr int32 kPreviousRetroMagic=0x41525203;
constexpr int32 kPreviousRawMagic=0x41525204; // V0.2/V0.3 raw banks
constexpr int32 kPreviousDualMagic=0x41525206; // V0.4 dual sends, four delay mappings
constexpr int32 kMagic=0x41525207; // V0.5 adds four mappings per delay effect
const FUID kUID(0x8D21B964,0x7C054F62,0xA91E27F0,0x41525207);
constexpr int indexOf(EffectSlot slot){
    for(unsigned i=0;i<kSlots.size();++i)if(kSlots[i]==slot)return int(i);
    return -1;
}
double normalized(EffectSlot slot,int value,const FactoryMappedParameter& m){
    return unit::editor::normalized(slot,m,value);
}
struct Bank {
    std::atomic<int> variation{0};
    std::array<std::atomic<int>,kMaxControls> values{};
    std::array<std::atomic<int>,kMaxControls> raw{};
    std::array<std::atomic<int>,3> sends{};
};
// Raw bank follows host assignment policy, preserving exact factory aliases
// where observed/derived and display-consistent. Legacy states migrate safely.
class FxUnitPilot final: public SingleComponentEffect {
public:
    FxUnitPilot()=default;
    ~FxUnitPilot() override {stopWorker();}
    static FUnknown* createInstance(void*){return static_cast<IAudioProcessor*>(new FxUnitPilot);}
    tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE {
        const auto result=SingleComponentEffect::initialize(context);
        if(result!=kResultOk)return result;
        addAudioInput(STR16("Stereo In"),SpeakerArr::kStereo,kMain,BusInfo::kDefaultActive);
        addAudioOutput(STR16("Stereo Out"),SpeakerArr::kStereo,kMain,BusInfo::kDefaultActive);
        auto* select=new StringListParameter(STR16("Effect"),kSelect,nullptr,ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
        auto* active=new StringListParameter(STR16("Active effect"),kActive,nullptr,ParameterInfo::kIsReadOnly|ParameterInfo::kIsList);
        active->appendString(STR16("None"));
        static_assert(kSlots.size()==kCollectionIdentities.size());
        for(unsigned i=0;i<kSlots.size();++i){
            if(kCollectionIdentities[i].slot!=kSlots[i]){delete select;delete active;return kResultFalse;}
            const auto* d=unit::find(kSlots[i]);
            if(!d||!unit::validate(*d)||d->mapping_count>kMaxControls){delete select;delete active;return kResultFalse;}
            String128 name{}; UString(name,128).fromAscii(kCollectionIdentities[i].name.c_str());
            select->appendString(name);active->appendString(name);
        }
        parameters.addParameter(select);
        auto* mix=new RangeParameter(STR16("Wet / Dry"),kMix,STR16("%"),0,100,100,100,ParameterInfo::kCanAutomate);
        mix->setPrecision(0);parameters.addParameter(mix);
        parameters.addParameter(STR16("Bypass"),nullptr,1,0,ParameterInfo::kCanAutomate|ParameterInfo::kIsBypass,kBypass);
        parameters.addParameter(active);
        auto* load=new StringListParameter(STR16("Load status"),kLoad,nullptr,ParameterInfo::kIsReadOnly|ParameterInfo::kIsList);
        load->appendString(STR16("Idle"));load->appendString(STR16("Loading"));load->appendString(STR16("Queued"));load->appendString(STR16("Failed"));
        parameters.addParameter(load);
        for(unsigned i=0;i<kSlots.size();++i){
            const auto slot=kSlots[i];const auto& d=*unit::find(slot);
            const auto prefix=std::to_string(unsigned(slot))+" ";
            for(unsigned b=0;b<3;++b){
                const int initial=((slot==4||slot==5)&&b==1)?0:100;
                banks_[i].sends[b].store(initial);
                String128 title{};UString(title,128).fromAscii((prefix+"Bus "+std::to_string(b+1)+" Input Send").c_str());
                auto* send=new RangeParameter(title,sendID(slot,b),STR16("%"),0,100,initial,100,ParameterInfo::kCanAutomate);
                send->setPrecision(0);parameters.addParameter(send);
            }
            if(unit::editor::display_presets_available(d.slot)&&d.variation_count>1){
                String128 title{};UString(title,128).fromAscii((prefix+"Captured Settings").c_str());
                auto* v=new StringListParameter(title,varID(slot),nullptr,ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
                for(unsigned j=0;j<d.variation_count;++j){String128 label{};UString(label,128).fromAscii(d.variation_names[j]);v->appendString(label);}
                parameters.addParameter(v);
            }
            for(unsigned j=0;j<d.mapping_count;++j){
                const auto& m=d.mappings[j];banks_[i].values[j].store(m.default_value);
                banks_[i].raw[j].store(unit::presetRaw(slot,0,m,m.default_value));
                String128 title{},units{};
                UString(title,128).fromAscii((prefix+unit::editor::display_label(slot,m)).c_str());
                UString(units,128).fromAscii(std::string(m.units).c_str());
                if(m.id=="decay")if(const auto* t=original_decay::table(slot)){
                    auto* p=new StringListParameter(title,controlID(slot,j),nullptr,ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
                    for(int cs:*t){const auto str=std::to_string(cs/100)+"."+(cs%100<10?"0":"")+std::to_string(cs%100)+" s";String128 label{};UString(label,128).fromAscii(str.c_str());p->appendString(label);}
                    p->setNormalized(normalized(slot,m.default_value,m));parameters.addParameter(p);continue;
                }
                if(unit::editor::guitar_cutoff(slot,m)){
                    auto* p=new StringListParameter(title,controlID(slot,j),nullptr,ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
                    for(const auto* name:filter_revision::kGuitarCutoffLabels){
                        String128 label{};UString(label,128).fromAscii(name);p->appendString(label);
                    }
                    p->setNormalized(normalized(slot,m.default_value,m));parameters.addParameter(p);continue;
                }
                auto* p=new RangeParameter(title,controlID(slot,j),m.units.empty()?nullptr:units,m.minimum,m.maximum,m.default_value,m.maximum-m.minimum,ParameterInfo::kCanAutomate);
                p->setPrecision(0);parameters.addParameter(p);
            }
        }
        return kResultOk;
    }
    tresult PLUGIN_API terminate() SMTG_OVERRIDE {
        stopWorker();controller_.reset();return SingleComponentEffect::terminate();
    }
    tresult PLUGIN_API setupProcessing(ProcessSetup& setup) SMTG_OVERRIDE {
        stopWorker();controller_.reset();
        if(!std::isfinite(setup.sampleRate)||setup.sampleRate<8000||setup.sampleRate>192000)return kResultFalse;
        const auto result=SingleComponentEffect::setupProcessing(setup);
        if(result!=kResultOk)return result;
        sampleRate_=setup.sampleRate;
        try{
            controller_=std::make_unique<unit::Controller>();
            stop_.store(false,std::memory_order_release);
            worker_=std::thread([this]{runWorker();});
        }catch(...){stopWorker();controller_.reset();return kResultFalse;}
        return kResultOk;
    }
    uint32 PLUGIN_API getLatencySamples() SMTG_OVERRIDE{return unit::Controller::kLatency;}
    tresult PLUGIN_API canProcessSampleSize(int32 s) SMTG_OVERRIDE{return s==kSample32?kResultTrue:kResultFalse;}
    tresult PLUGIN_API setBusArrangements(SpeakerArrangement* in,int32 ni,SpeakerArrangement* out,int32 no) SMTG_OVERRIDE{
        if(ni!=1||no!=1||!in||!out||in[0]!=SpeakerArr::kStereo||out[0]!=SpeakerArr::kStereo)return kResultFalse;
        return SingleComponentEffect::setBusArrangements(in,ni,out,no);
    }
    tresult PLUGIN_API process(ProcessData& d) SMTG_OVERRIDE{
        // Variations first, individual automation edits second.
        if(auto* changes=d.inputParameterChanges){
            for(int pass=0;pass<2;++pass)for(int32 i=0;i<changes->getParameterCount();++i){
                auto* q=changes->getParameterData(i);
                if(!q||q->getPointCount()<=0)continue;
                const auto id=q->getParameterId();
                if(isVariation(id)!=(pass==0))continue;
                int32 offset=0;ParamValue v=0;
                if(q->getPoint(q->getPointCount()-1,offset,v)==kResultOk&&std::isfinite(v))apply(id,std::clamp(v,0.0,1.0));
            }
        }
        if(controller_){
            controller_->set_mix(float(mix_.load()));
            controller_->set_bypass(bypass_.load());
            sync(static_cast<EffectSlot>(controller_->active_slot()));
        }
        if(d.numSamples>0&&d.numOutputs>0&&d.outputs&&d.outputs[0].numChannels>=2&&d.outputs[0].channelBuffers32){
            float* out[2]{d.outputs[0].channelBuffers32[0],d.outputs[0].channelBuffers32[1]};
            const float* in[2]{nullptr,nullptr};
            if(d.numInputs>0&&d.inputs&&d.inputs[0].numChannels>=2&&d.inputs[0].channelBuffers32){
                in[0]=d.inputs[0].channelBuffers32[0];in[1]=d.inputs[0].channelBuffers32[1];
            }
            if(out[0]&&out[1]){
                if(controller_)controller_->process(in,out,std::size_t(d.numSamples),[this](EffectSlot slot) noexcept{sync(slot);});
                else for(int32 i=0;i<d.numSamples;++i){out[0][i]=0;out[1][i]=0;}
                d.outputs[0].silenceFlags=0;
                for(unsigned c=0;c<2;++c){bool silent=true;for(int32 j=0;j<d.numSamples;++j)if(out[c][j]!=0.f){silent=false;break;}if(silent)d.outputs[0].silenceFlags|=(uint64(1)<<c);}
            }
        }
        if(d.outputParameterChanges){
            const int active=controller_?indexOf(static_cast<EffectSlot>(controller_->active_slot())):-1;
            publish(d.outputParameterChanges,kActive,double(active+1)/double(kSlots.size()));
            publish(d.outputParameterChanges,kLoad,double(load_.load())/3.0);
            for(unsigned i=0;i<kSlots.size();++i)if(pending_[i]){
                const auto& def=*unit::find(kSlots[i]);bool ok=true;
                for(unsigned j=0;j<def.mapping_count;++j)
                    ok=publish(d.outputParameterChanges,controlID(kSlots[i],j),normalized(kSlots[i],banks_[i].values[j].load(),def.mappings[j]))&&ok;
                pending_[i]=!ok;
            }
        }
        return kResultOk;
    }
    tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE{
        if(!state)return kResultFalse;IBStreamer s(state,kLittleEndian);
        if(!s.writeInt32(kMagic)||!s.writeInt32(selected_.load())||!s.writeInt32(mix_.load())||!s.writeInt32(bypass_.load()?1:0))return kResultFalse;
        for(unsigned i=0;i<kSlots.size();++i){
            const auto& def=*unit::find(kSlots[i]);
            if(!s.writeInt32(kSlots[i])||!s.writeInt32(banks_[i].variation.load())||!s.writeInt32(int32(def.mapping_count)))return kResultFalse;
            for(unsigned j=0;j<def.mapping_count;++j)
                if(!s.writeInt32(int32(controlID(kSlots[i],j)))||!s.writeInt32(banks_[i].values[j].load())||!s.writeInt32(banks_[i].raw[j].load()))return kResultFalse;
            for(unsigned b=0;b<3;++b)if(!s.writeInt32(banks_[i].sends[b].load()))return kResultFalse;
        }
        return kResultOk;
    }
    tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE{
        if(!state)return kResultFalse;IBStreamer s(state,kLittleEndian);
        int32 magic=0,selected=0,mix=0,bypass=0;
        if(!s.readInt32(magic)||(magic!=kMagic&&magic!=kPreviousDualMagic&&magic!=kPreviousRawMagic&&magic!=kPreviousRetroMagic&&magic!=kPreviousARRMagic&&magic!=kPreviousV101Magic&&magic!=kPreviousV1Magic)||!s.readInt32(selected)||selected<0||selected>=int32(kSlots.size())||
           !s.readInt32(mix)||mix<0||mix>100||!s.readInt32(bypass)||(bypass!=0&&bypass!=1))return kResultFalse;
        std::array<std::array<int32,3>,kSlots.size()> sends{};
        std::array<int32,kSlots.size()> vars{};std::array<std::array<int32,kMaxControls>,kSlots.size()> values{},raw{};
        for(unsigned i=0;i<kSlots.size();++i){
            const auto& def=*unit::find(kSlots[i]);int32 slot=0,count=0;
            if(!s.readInt32(slot)||slot!=kSlots[i]||!s.readInt32(vars[i])||vars[i]<0||std::size_t(vars[i])>=def.variation_count||(!unit::editor::display_presets_available(def.slot)&&vars[i]!=0)||
               !s.readInt32(count)||count!=int32((magic!=kMagic&&(def.slot==4||def.slot==5))?4:def.mapping_count))return kResultFalse;
            for(unsigned j=0;j<unsigned(count);++j){int32 id=0,v=0;
                if(!s.readInt32(id)||id!=int32(controlID(kSlots[i],j))||!s.readInt32(v)||v<def.mappings[j].minimum||v>def.mappings[j].maximum)return kResultFalse;
                values[i][j]=v;
                const auto& m=def.mappings[j];
                raw[i][j]=unit::presetRaw(def.slot,unsigned(vars[i]),m,v);
                if(magic==kMagic||magic==kPreviousDualMagic||magic==kPreviousRawMagic){
                    if(!s.readInt32(raw[i][j]))return kResultFalse;
                    if(!unit::valid_bank_raw(m,v,raw[i][j]))return kResultFalse;
                }
            }
            for(unsigned j=unsigned(count);j<def.mapping_count;++j){
                int v=0;if(!def.default_value(unsigned(vars[i]),j,v))return kResultFalse;
                values[i][j]=v;raw[i][j]=unit::presetRaw(def.slot,unsigned(vars[i]),def.mappings[j],v);
            }
            for(unsigned b=0;b<3;++b){sends[i][b]=100;if(magic!=kPreviousV1Magic&&(!s.readInt32(sends[i][b])||sends[i][b]<0||sends[i][b]>100))return kResultFalse;
                // Earlier releases stored an inactive secondary send, usually 100.
                // Do not turn it into audible processing on legacy-state import.
                if(magic!=kMagic&&magic!=kPreviousDualMagic&&(def.slot==4||def.slot==5)&&b==1)sends[i][b]=0;
            }
        }
        // Host is responsible for serializing state restoration with editing.
        // No DSP or worker ownership mutation occurs here.
        for(unsigned i=0;i<kSlots.size();++i){
            const auto& def=*unit::find(kSlots[i]);banks_[i].variation.store(vars[i]);
            for(unsigned b=0;b<3;++b){banks_[i].sends[b].store(sends[i][b]);setParamNormalized(sendID(kSlots[i],b),double(sends[i][b])/100.0);}
            if(unit::editor::display_presets_available(def.slot)&&def.variation_count>1)setParamNormalized(varID(kSlots[i]),double(vars[i])/double(def.variation_count-1));
            for(unsigned j=0;j<def.mapping_count;++j){
                banks_[i].values[j].store(values[i][j]);banks_[i].raw[j].store(raw[i][j]);
                setParamNormalized(controlID(kSlots[i],j),normalized(kSlots[i],values[i][j],def.mappings[j]));
            }
        }
        mix_.store(mix);bypass_.store(bypass!=0);selected_.store(selected);
        setParamNormalized(kSelect,double(selected)/double(kSlots.size()-1));setParamNormalized(kMix,double(mix)/100);setParamNormalized(kBypass,double(bypass));
        return kResultOk;
    }
    IPlugView* PLUGIN_API createView(FIDString name) SMTG_OVERRIDE{
#if defined(_WIN32)
        if(name&&std::strcmp(name,ViewType::kEditor)==0)return new unit::editor::WindowsView(*this);
#else
        (void)name;
#endif
        return nullptr;
    }
    OBJ_METHODS(FxUnitPilot,SingleComponentEffect)
    tresult PLUGIN_API queryInterface(const TUID iid,void** obj) SMTG_OVERRIDE{return SingleComponentEffect::queryInterface(iid,obj);}
    REFCOUNT_METHODS(SingleComponentEffect)
private:
    static bool isVariation(ParamID id) noexcept{
        for(auto slot:kSlots)if(id==varID(slot))return true;return false;
    }
    void apply(ParamID id,ParamValue v) noexcept{
        if(id==kSelect){selected_.store(int(std::llround(v*double(kSlots.size()-1))));setParamNormalized(id,v);return;}
        if(id==kMix){mix_.store(int(std::llround(v*100)));setParamNormalized(id,v);return;}
        if(id==kBypass){bypass_.store(v>=0.5);setParamNormalized(id,v);return;}
        for(unsigned i=0;i<kSlots.size();++i){
            const auto slot=kSlots[i];const auto& def=*unit::find(slot);
            for(unsigned b=0;b<3;++b)if(id==sendID(slot,b)){banks_[i].sends[b].store(int(std::llround(v*100)));setParamNormalized(id,v);return;}
            if(id==varID(slot)&&unit::editor::display_presets_available(slot)&&def.variation_count>1){
                const int k=int(std::llround(v*double(def.variation_count-1)));
                banks_[i].variation.store(k);setParamNormalized(id,v);
                for(unsigned j=0;j<def.mapping_count;++j){int val=0;if(!def.default_value(k,j,val))continue;
                    banks_[i].values[j].store(val);banks_[i].raw[j].store(unit::presetRaw(slot,unsigned(k),def.mappings[j],val));setParamNormalized(controlID(slot,j),normalized(slot,val,def.mappings[j]));}
                pending_[i]=true;return;
            }
            if(id>varID(slot)&&id<=varID(slot)+def.mapping_count){
                const auto j=id-varID(slot)-1;const auto& m=def.mappings[j];
                const int value=unit::editor::native_value(slot,m,v);
                if(m.original_raw_domain)banks_[i].raw[j].store(original_parameter::assign_display(banks_[i].raw[j].load(),value,m.minimum<0));
                banks_[i].values[j].store(value);
                setParamNormalized(id,v);return;
            }
        }
    }
    void sync(EffectSlot slot) noexcept{
        const int i=indexOf(slot);if(i<0||!controller_)return;const auto& def=*unit::find(slot);
        for(unsigned b=0;b<3;++b)controller_->set_send(slot,b,banks_[i].sends[b].load());
        for(unsigned j=0;j<def.mapping_count;++j){
            const auto& m=def.mappings[j];
            if(m.original_raw_domain)controller_->set_raw_parameter(slot,m.id,banks_[i].raw[j].load());
            else controller_->set_parameter(slot,m.id,banks_[i].values[j].load());
        }
    }
    bool publish(IParameterChanges* changes,ParamID id,ParamValue v) noexcept{
        setParamNormalized(id,v);int32 qi=0,pi=0;auto* q=changes->addParameterData(id,qi);
        return q&&q->addPoint(0,v,pi)==kResultOk;
    }
    void stopWorker() noexcept{stop_.store(true,std::memory_order_release);if(worker_.joinable())worker_.join();}
    void runWorker() noexcept{
        int last=-1;
        while(!stop_.load(std::memory_order_acquire)){
            controller_->collect_retired();
            const int selected=selected_.load(std::memory_order_acquire);
            if(selected!=last&&controller_->can_stage()){
                load_.store(1);
                try{
                    FactoryPackageProvider provider(kCollectionIdentities[selected]);
                    if(selected_.load()!=selected)continue;
                    const auto* package=provider.package();
                    // Host-neutral routing policy owns all slot-specific decisions.
                    const auto policy=unit::InputPolicy::EffectDefault;
                    const auto result=package?controller_->stage(*package,sampleRate_,policy):unit::StageResult::InvalidPackage;
                    if(result!=unit::StageResult::Busy){last=selected;load_.store(result==unit::StageResult::Queued?2:3);}
                }catch(...){last=selected;load_.store(3);}
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }
    std::array<Bank,kSlots.size()> banks_{};
    std::array<bool,kSlots.size()> pending_{};
    std::atomic<int> selected_{0},mix_{100},load_{0};
    std::atomic<bool> bypass_{false},stop_{true};
    double sampleRate_=48000;
    std::unique_ptr<unit::Controller> controller_;
    std::thread worker_;
};
}
BEGIN_FACTORY_DEF("TROLLfx","https://trollfx.audio","support@trollfx.audio")
    DEF_CLASS2(INLINE_UID_FROM_FUID(kUID),PClassInfo::kManyInstances,
        kVstAudioEffectClass,"TROLLfx ASR-10 ARR-50 V0.5",0,
        Steinberg::Vst::PlugType::kFx,"0.5.0",kVstVersionString,FxUnitPilot::createInstance)
END_FACTORY

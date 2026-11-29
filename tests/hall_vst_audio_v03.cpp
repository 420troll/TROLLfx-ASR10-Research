// Focused native SDK VST2 audio A/B for the V0.3 HALL controls.
#include "mpc_vst2_abi.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <dlfcn.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int kRate=48000, kBlock=256, kFrames=48000;
struct Host { double rate=kRate; int block=kBlock; } host;
VstIntPtr callback(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float) {
    if(op==audioMasterVersion) return 2400;
    if(op==audioMasterGetSampleRate) return static_cast<VstIntPtr>(host.rate);
    if(op==audioMasterGetBlockSize) return host.block;
    return 0;
}
using Entry=AEffect*(*)(audioMasterCallback);
struct Plugin {
    void* so=nullptr; AEffect* fx=nullptr;
    explicit Plugin(const char* path) {
        so=dlopen(path,RTLD_NOW|RTLD_LOCAL); if(!so) throw std::runtime_error(dlerror());
        auto entry=reinterpret_cast<Entry>(dlsym(so,"VSTPluginMain"));
        if(!entry) throw std::runtime_error("VSTPluginMain missing");
        fx=entry(callback);
        if(!fx || fx->magic!=kEffectMagic || fx->numInputs!=2 || fx->numOutputs!=2 || !fx->processReplacing)
            throw std::runtime_error("not a stereo SDK VST2 effect");
        fx->dispatcher(fx,effOpen,0,0,nullptr,0);
        fx->dispatcher(fx,effSetSampleRate,0,0,nullptr,float(kRate));
        fx->dispatcher(fx,effSetBlockSize,0,kBlock,nullptr,0);
        fx->dispatcher(fx,effMainsChanged,0,1,nullptr,0);
    }
    ~Plugin(){ if(fx){fx->dispatcher(fx,effMainsChanged,0,0,nullptr,0);fx->dispatcher(fx,effClose,0,0,nullptr,0);} if(so)dlclose(so); }
    void setPlain(int index,float plain,float max) { fx->setParameter(fx,index,plain/max); }
    float normalized(int index) const { return fx->getParameter(fx,index); }
};
struct Audio { std::vector<float> samples; float peak=0; };
Audio render(const char* path,int changed_index=-1,float target_plain=0,float target_max=1,
             int second_index=-1,float second_plain=0,float second_max=1) {
    Plugin p(path);
    if(std::abs(p.normalized(1)-0.35f)>0.01f)
        throw std::runtime_error("insert Mix default is not 35 percent");
    p.setPlain(1,100,100); // wet only, matching the V0.1 reference test
    p.setPlain(4,0,1);
    if(changed_index>=0) p.setPlain(changed_index,target_plain,target_max);
    if(second_index>=0) p.setPlain(second_index,second_plain,second_max);
    std::array<float,kBlock> il{},ir{},ol{},orr{};
    std::uint32_t seed=0xA5102026u;
    Audio a; a.samples.reserve(kFrames*2);
    for(int base=0;base<kFrames;base+=kBlock) {
        for(int i=0;i<kBlock;++i) {
            seed=1664525u*seed+1013904223u;
            const float n=(float((seed>>8)&0xffffu)/32768.0f-1.0f)*0.035f;
            const float t=float(base+i)/kRate;
            il[i]=0.12f*std::sin(2.0f*3.14159265358979323846f*440.0f*t)+n;
            ir[i]=0.10f*std::sin(2.0f*3.14159265358979323846f*660.0f*t)-n;
        }
        float* inputs[]={il.data(),ir.data()}; float* outputs[]={ol.data(),orr.data()};
        p.fx->processReplacing(p.fx,inputs,outputs,kBlock);
        for(int i=0;i<kBlock;++i) for(int c=0;c<2;++c) {
            const float y=c?orr[i]:ol[i];
            if(!std::isfinite(y)) throw std::runtime_error("nonfinite output");
            a.peak=std::max(a.peak,std::abs(y)); a.samples.push_back(y);
        }
    }
    return a;
}
double delta(const Audio&a,const Audio&b) {
    if(a.samples.size()!=b.samples.size()) throw std::runtime_error("render size changed");
    double e=0; for(std::size_t i=0;i<a.samples.size();++i){const double d=a.samples[i]-b.samples[i];e+=d*d;}
    return std::sqrt(e/a.samples.size());
}
}
int main(int argc,char**argv)try {
    if(argc!=2) throw std::runtime_error("usage: hall_vst_audio_v03 PLUGIN.so");
    // The cross-DECAY relation is provisional. Verify the selected LFD state
    // survives a DECAY edit and that its captured packed high-byte mapping
    // still reaches the DSP at a non-40 DECAY setting.
    {
        Plugin p(argv[1]);
        p.setPlain(64,106,198); // LFD +7 at factory DECAY 40
        p.setPlain(29,20,99);   // retain LFD +7 while DECAY changes
        if(std::abs(p.normalized(64)-106.0f/198.0f)>0.002f)
            throw std::runtime_error("LFD display was reset by a DECAY change");
        std::cout<<"LFD value preservation across DECAY change PASS\n";
    }
    const auto baseline=render(argv[1]);
    if(baseline.peak>=0.999f) throw std::runtime_error("default HALL level clipped");
    struct Case { const char* name; int index; float value,max; };
    // Stable V0.1 parameter 29 remains DECAY; V0.2's six append-only HALL
    // parameter identities remain available in V0.3.
    const Case cases[]={
        {"DECAY 40->80",29,80,99},
        {"LFD +6->+7",64,106,198},
        {"DIFFUSION 78->79",65,79,99},
        {"HFD 31->50",66,50,99},
        {"DETUNE RATE 26->50",67,50,99},
        {"DETUNE AMT 9->50",68,50,99},
        {"PRE-DELAY 30->250ms",69,250,500},
        {"INSERT MIX 35->75%",1,75,100}
    };
    bool failed=false;
    for(const auto& c:cases) {
        const auto altered=render(argv[1],c.index,c.value,c.max);
        const auto d=delta(baseline,altered);
        const bool pass=d>1e-6 && altered.peak<0.999f;
        std::cout<<c.name<<" rms_delta="<<d<<" peak="<<altered.peak<<" "<<(pass?"PASS":"FAIL")<<"\n";
        failed|=!pass;
    }
    const auto low_decay_only=render(argv[1],29,20,99);
    const auto low_decay_lfd=render(argv[1],29,20,99,64,106,198);
    const auto joint_delta=delta(low_decay_only,low_decay_lfd);
    std::cout<<"LFD at DECAY 20 (+6->+7) rms_delta="<<joint_delta<<" "
             <<(joint_delta>1e-6?"PASS":"FAIL")<<"\n";
    failed|=joint_delta<=1e-6;
    if(failed) throw std::runtime_error("one or more V0.3 control A/B checks did not change stable audio");
    std::cout<<"HALL_VST_V03_AUDIO_PASS actual native SDK VST2, deterministic stereo stimulus, finite unclipped output\n";
    return 0;
} catch(const std::exception&e) { std::cerr<<"HALL_VST_V03_AUDIO_FAIL "<<e.what()<<"\n"; return 1; }

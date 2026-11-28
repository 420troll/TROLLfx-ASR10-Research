// SPDX-License-Identifier: GPL-3.0-only
// Exact VST2 binary smoke test for the isolated HALL research candidate.
#include "mpc_vst2_abi.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <dlfcn.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int kRate=48000, kBlock=256;
struct Host { double rate=kRate; int block=kBlock; } host;
VstIntPtr hostCallback(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float) {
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
        fx=entry(hostCallback);
        if(!fx||fx->magic!=kEffectMagic||fx->numInputs!=2||fx->numOutputs!=2||!fx->processReplacing)
            throw std::runtime_error("invalid stereo VST2 effect");
        fx->dispatcher(fx,effOpen,0,0,nullptr,0);
        fx->dispatcher(fx,effSetSampleRate,0,0,nullptr,float(kRate));
        fx->dispatcher(fx,effSetBlockSize,0,kBlock,nullptr,0);
        fx->dispatcher(fx,effMainsChanged,0,1,nullptr,0);
    }
    ~Plugin(){if(fx){fx->dispatcher(fx,effMainsChanged,0,0,nullptr,0);fx->dispatcher(fx,effClose,0,0,nullptr,0);}if(so)dlclose(so);}
    std::string display(int index) const { char b[64]{};fx->dispatcher(fx,effGetParamDisplay,index,0,b,0);return b; }
};
struct Stats { double rms=0, delta_input=0; float peak=0; std::vector<float> audio; };
Stats render(const char* path,int decay,bool bypass,const std::vector<float>& input) {
    Plugin p(path);
    p.fx->setParameter(p.fx,1,1.0f); // wet 100%
    p.fx->setParameter(p.fx,4,bypass?1.0f:0.0f);
    p.fx->setParameter(p.fx,29,float(decay)/99.0f);
    std::array<float,kBlock> il{},ir{},ol{},orr{};
    for(int warm=0;warm<64;++warm) {
        il.fill(0);ir.fill(0);float* ins[]={il.data(),ir.data()};float* outs[]={ol.data(),orr.data()};
        p.fx->processReplacing(p.fx,ins,outs,kBlock);
    }
    Stats s;double power=0,delta=0;s.audio.reserve(input.size());
    for(std::size_t base=0;base<input.size()/2;base+=kBlock) {
        for(int i=0;i<kBlock;++i){il[i]=input[2*(base+i)];ir[i]=input[2*(base+i)+1];}
        float* ins[]={il.data(),ir.data()};float* outs[]={ol.data(),orr.data()};
        p.fx->processReplacing(p.fx,ins,outs,kBlock);
        for(int i=0;i<kBlock;++i)for(int ch=0;ch<2;++ch){
            const float y=ch?orr[i]:ol[i], x=ch?ir[i]:il[i];
            if(!std::isfinite(y))throw std::runtime_error("nonfinite output");
            power+=double(y)*y;delta+=std::abs(double(y)-x);s.peak=std::max(s.peak,std::abs(y));s.audio.push_back(y);
        }
    }
    s.rms=std::sqrt(power/s.audio.size());s.delta_input=delta/s.audio.size();
    if(s.rms<1e-6)throw std::runtime_error("silent HALL output");
    return s;
}
double rmsDifference(const std::vector<float>&a,const std::vector<float>&b){
    if(a.size()!=b.size())throw std::runtime_error("render length mismatch");
    double e=0;for(std::size_t i=0;i<a.size();++i){double d=double(a[i])-b[i];e+=d*d;}return std::sqrt(e/a.size());
}
}
int main(int argc,char**argv)try{
    if(argc!=2)throw std::runtime_error("usage: hall_vst_audio_ab PLUGIN.so");
    std::vector<float> input(48000*2);unsigned state=0x5510;
    for(std::size_t i=0;i<input.size()/2;++i){state=1664525*state+1013904223;float n=(float((state>>8)&0xffff)/32768.0f-1.0f)*0.025f;
      input[2*i]=0.12f*std::sin(2*3.141592653589793*440*i/kRate)+n;
      input[2*i+1]=0.10f*std::sin(2*3.141592653589793*660*i/kRate)-n;}
    auto low=render(argv[1],10,false,input), high=render(argv[1],90,false,input), dry=render(argv[1],10,true,input);
    const double decayDelta=rmsDifference(low.audio,high.audio),wetDelta=rmsDifference(low.audio,dry.audio);
    if(decayDelta<1e-6||wetDelta<1e-5)throw std::runtime_error("decay A/B or wet/bypass output difference too small");
    if(std::max({low.peak,high.peak,dry.peak})>=0.999f)throw std::runtime_error("output peak reached full scale");
    std::cout<<"HALL_VST_AUDIO_PASS variation=1 decay=10/90 rms="<<low.rms<<"/"<<high.rms
      <<" decay_rms_delta="<<decayDelta<<" wet_vs_bypass_rms_delta="<<wetDelta
      <<" peak="<<low.peak<<"/"<<high.peak<<"/"<<dry.peak<<"\n";
    return 0;
}catch(const std::exception&e){std::cerr<<"HALL_VST_AUDIO_FAIL "<<e.what()<<"\n";return 1;}

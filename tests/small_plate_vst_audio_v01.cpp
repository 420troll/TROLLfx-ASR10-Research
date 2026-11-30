// Focused ROM-17 SMALL PLATE exact-VST test: non-silent original DSP, captured decay A/B, Mix.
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
constexpr int rate=48000, block=256, frames=48000;
struct Host { int sample_rate=rate, block_size=block; } host;
VstIntPtr callback(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float) {
    if(op==audioMasterVersion)return 2400;
    if(op==audioMasterGetSampleRate)return host.sample_rate;
    if(op==audioMasterGetBlockSize)return host.block_size;
    return 0;
}
using Entry=AEffect*(*)(audioMasterCallback);
struct Result { std::vector<float> samples; double rms=0; float peak=0; };
Result render(const char* path,int decay,float mix) {
    void* handle=dlopen(path,RTLD_NOW|RTLD_LOCAL); if(!handle)throw std::runtime_error(dlerror());
    auto entry=reinterpret_cast<Entry>(dlsym(handle,"VSTPluginMain")); if(!entry)throw std::runtime_error("VSTPluginMain missing");
    auto* effect=entry(callback);
    if(!effect||effect->magic!=kEffectMagic||effect->numInputs!=2||effect->numOutputs!=2||effect->numParams!=2||!effect->processReplacing)
        throw std::runtime_error("SMALL PLATE must expose two stereo VST parameters");
    effect->dispatcher(effect,effOpen,0,0,nullptr,0);
    effect->dispatcher(effect,effSetSampleRate,0,0,nullptr,float(rate));
    effect->dispatcher(effect,effSetBlockSize,0,block,nullptr,0);
    effect->dispatcher(effect,effMainsChanged,0,1,nullptr,0);
    effect->setParameter(effect,0,decay?1.0f:0.0f);
    effect->setParameter(effect,1,mix);
    std::array<float,block> il{},ir{},ol{},orr{};
    Result result; result.samples.reserve(frames*2); double energy=0;
    for(int base=0;base<frames;base+=block) {
        for(int i=0;i<block;++i) {
            const int n=base+i;
            il[i]=n==0?0.75f:0.14f*std::sin(6.28318530718f*431.0f*n/rate);
            ir[i]=n==0?-0.45f:0.12f*std::sin(6.28318530718f*997.0f*n/rate);
        }
        float* in[]={il.data(),ir.data()}; float* out[]={ol.data(),orr.data()};
        effect->processReplacing(effect,in,out,block);
        for(int i=0;i<block;++i) for(int c=0;c<2;++c) {
            const float y=c?orr[i]:ol[i];
            if(!std::isfinite(y))throw std::runtime_error("non-finite output");
            result.peak=std::max(result.peak,std::abs(y)); energy+=double(y)*y; result.samples.push_back(y);
        }
    }
    result.rms=std::sqrt(energy/result.samples.size());
    effect->dispatcher(effect,effMainsChanged,0,0,nullptr,0); effect->dispatcher(effect,effClose,0,0,nullptr,0); dlclose(handle);
    return result;
}
double delta(const Result&a,const Result&b){double sum=0;for(std::size_t i=0;i<a.samples.size();++i){const double d=a.samples[i]-b.samples[i];sum+=d*d;}return std::sqrt(sum/a.samples.size());}
}
int main(int argc,char**argv)try{
    if(argc!=2)throw std::runtime_error("usage: small_plate_vst_audio_v01 PLUGIN.so");
    const auto captured_071=render(argv[1],0,1.0f);
    const auto captured_073=render(argv[1],1,1.0f);
    if(!(captured_071.rms>1e-6)||captured_071.peak>=0.999f||captured_073.peak>=0.999f)
        throw std::runtime_error("ROM-17 wet output silent or unsafe");
    const auto decay_delta=delta(captured_071,captured_073);
    if(decay_delta<=1e-8)throw std::runtime_error("captured DECAY A/B states did not change VST audio");
    const auto dry=render(argv[1],0,0.0f);
    const auto mix_delta=delta(captured_071,dry);
    if(mix_delta<=1e-6)throw std::runtime_error("Mix does not select the aligned dry path");
    std::cout<<"SMALL_PLATE_V01_AUDIO_PASS rms="<<captured_071.rms<<" peak="<<captured_071.peak
             <<" decay_071_073_delta="<<decay_delta<<" mix_delta="<<mix_delta<<"\n";
    return 0;
}catch(const std::exception&e){std::cerr<<"SMALL_PLATE_V01_AUDIO_FAIL "<<e.what()<<"\n";return 1;}

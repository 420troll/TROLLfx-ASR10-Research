// Focused ROM-17 VST regression: wet signal, full-range controls, Mix and live balance restoration.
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
struct StereoRms { double left=0.0; double right=0.0; };
Result render(const char* path,int changed=-1,float setting=0.0f,float mix=1.0f) {
    void* handle=dlopen(path,RTLD_NOW|RTLD_LOCAL); if(!handle)throw std::runtime_error(dlerror());
    auto entry=reinterpret_cast<Entry>(dlsym(handle,"VSTPluginMain")); if(!entry)throw std::runtime_error("VSTPluginMain missing");
    auto* effect=entry(callback);
    if(!effect||effect->magic!=kEffectMagic||effect->numInputs!=2||effect->numOutputs!=2||effect->numParams!=13||!effect->processReplacing)
        throw std::runtime_error("SMALL PLATE V0.3 must expose 13 stereo parameters");
    effect->dispatcher(effect,effOpen,0,0,nullptr,0);
    effect->dispatcher(effect,effSetSampleRate,0,0,nullptr,float(rate));
    effect->dispatcher(effect,effSetBlockSize,0,block,nullptr,0);
    effect->dispatcher(effect,effMainsChanged,0,1,nullptr,0);
    if(changed>=0) effect->setParameter(effect,changed,setting);
    effect->setParameter(effect,12,mix);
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

std::array<StereoRms,7> live_balance_sequence(const char* path) {
    void* handle=dlopen(path,RTLD_NOW|RTLD_LOCAL); if(!handle)throw std::runtime_error(dlerror());
    auto entry=reinterpret_cast<Entry>(dlsym(handle,"VSTPluginMain")); if(!entry)throw std::runtime_error("VSTPluginMain missing");
    auto* effect=entry(callback);
    if(!effect||effect->magic!=kEffectMagic||effect->numParams!=13||!effect->processReplacing)
        throw std::runtime_error("V0.3 balance sequence: incompatible plugin ABI");
    effect->dispatcher(effect,effOpen,0,0,nullptr,0);
    effect->dispatcher(effect,effSetSampleRate,0,0,nullptr,float(rate));
    effect->dispatcher(effect,effSetBlockSize,0,block,nullptr,0);
    effect->dispatcher(effect,effMainsChanged,0,1,nullptr,0);
    effect->setParameter(effect,12,1.0f);
    constexpr std::array<int,7> values{{0,-99,0,99,0,-99,99}};
    constexpr int stage_frames=frames/2;
    std::array<float,block> il{},ir{},ol{},orr{};
    std::array<StereoRms,values.size()> rms{};
    int absolute_frame=0;
    for(std::size_t stage=0;stage<values.size();++stage) {
        effect->setParameter(effect,11,float(values[stage]+99)/198.0f);
        double energy_l=0.0,energy_r=0.0; std::size_t count=0;
        for(int base=0;base<stage_frames;base+=block) {
            const int nframes=std::min(block,stage_frames-base);
            for(int i=0;i<nframes;++i) {
                const float x=0.20f*std::sin(6.28318530718f*431.0f*absolute_frame/rate);
                il[i]=x; ir[i]=x; ++absolute_frame;
            }
            float* in[]={il.data(),ir.data()}; float* out[]={ol.data(),orr.data()};
            effect->processReplacing(effect,in,out,nframes);
            for(int i=nframes/2;i<nframes;++i) {
                if(!std::isfinite(ol[i])||!std::isfinite(orr[i])) throw std::runtime_error("balance sequence produced non-finite audio");
                energy_l+=double(ol[i])*ol[i]; energy_r+=double(orr[i])*orr[i]; ++count;
            }
        }
        rms[stage]={std::sqrt(energy_l/count),std::sqrt(energy_r/count)};
        std::cout<<"BALANCE_SEQUENCE value="<<values[stage]<<" left_rms="<<rms[stage].left<<" right_rms="<<rms[stage].right<<"\n";
    }
    effect->dispatcher(effect,effMainsChanged,0,0,nullptr,0);
    effect->dispatcher(effect,effClose,0,0,nullptr,0); dlclose(handle);
    return rms;
}
}
int main(int argc,char**argv)try{
    if(argc!=2)throw std::runtime_error("usage: small_plate_vst_audio_v02 PLUGIN.so");
    const auto base=render(argv[1]);
    if(!(base.rms>1e-6)||base.peak>=0.999f)throw std::runtime_error("ROM-17 wet output silent or unsafe");
    struct Probe { const char* name; int index; float extreme; };
    constexpr Probe probes[]={{"Decay",0,1.0f},{"Pre-delay",1,1.0f},{"HF damping",2,1.0f},
      {"HF bandwidth",3,0.0f},{"Diffusion 1",4,0.0f},{"Diffusion 2",5,0.0f},
      {"Decay definition",6,0.0f},{"ER level 1",7,1.0f},{"ER level 2",8,1.0f},
      {"ER level 3",9,1.0f},{"ER level 4",10,1.0f},{"L/R balance",11,1.0f}};
    for(const auto&p:probes) {
        const auto changed=render(argv[1],p.index,p.extreme);
        const double d=delta(base,changed);
        std::cout<<p.name<<" delta="<<d<<"\n";
        if(!(changed.peak<0.999f)||d<=1e-9)throw std::runtime_error(std::string(p.name)+" did not produce safe measurable audio change");
    }
    const auto dry=render(argv[1],-1,0.0f,0.0f); const double md=delta(base,dry);
    if(md<=1e-6)throw std::runtime_error("Mix does not select the aligned dry path");
    const auto sequence=live_balance_sequence(argv[1]);
    if(!(sequence[0].left>1e-6&&sequence[0].right>1e-6)) throw std::runtime_error("balance center is missing a channel");
    if(!(sequence[1].left>sequence[1].right*1.25)) throw std::runtime_error("-99 did not pan the live output left");
    if(!(sequence[2].right>sequence[1].right*1.5&&sequence[2].right>1e-6)) throw std::runtime_error("return to 0 did not restore right-channel audio");
    if(!(sequence[3].right>sequence[3].left*1.25)) throw std::runtime_error("+99 did not pan the live output right");
    if(!(sequence[4].left>1e-6&&sequence[4].right>1e-6&&sequence[4].right>sequence[1].right*1.5)) throw std::runtime_error("second return to 0 failed to restore both channels");
    if(!(sequence[5].left>sequence[5].right*1.25)) throw std::runtime_error("second -99 did not pan left");
    if(!(sequence[6].right>sequence[6].left*1.25)) throw std::runtime_error("final +99 did not restore/pan right");
    std::cout<<"SMALL_PLATE_V03_AUDIO_PASS wet_rms="<<base.rms<<" wet_peak="<<base.peak<<" mix_delta="<<md<<" balance_sequence=PASS\n";
    return 0;
}catch(const std::exception&e){std::cerr<<"SMALL_PLATE_V03_AUDIO_FAIL "<<e.what()<<"\n";return 1;}

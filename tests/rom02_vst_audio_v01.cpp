// Focused ROM-02 44KHZ REVERB VST2 connectivity and audio safety test.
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
constexpr int rate=44100,block=256,frames=44100;
struct Host{int sample_rate=rate,block_size=block;}host;
VstIntPtr callback(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float){if(op==audioMasterVersion)return 2400;if(op==audioMasterGetSampleRate)return host.sample_rate;if(op==audioMasterGetBlockSize)return host.block_size;return 0;}
using Entry=AEffect*(*)(audioMasterCallback);
struct Render{std::vector<float>samples;double rms=0;float peak=0;};
Render render(const char*so,int changed=-1,int value=0){
 void*h=dlopen(so,RTLD_NOW|RTLD_LOCAL);if(!h)throw std::runtime_error(dlerror());
 auto entry=reinterpret_cast<Entry>(dlsym(h,"VSTPluginMain"));if(!entry)throw std::runtime_error("VSTPluginMain missing");
 AEffect*f=entry(callback);if(!f||f->magic!=kEffectMagic||f->numInputs!=2||f->numOutputs!=2||f->numParams!=9||!f->processReplacing)throw std::runtime_error("ROM-02 VST2 ABI must be stereo with nine parameters");
 f->dispatcher(f,effOpen,0,0,nullptr,0);f->dispatcher(f,effSetSampleRate,0,0,nullptr,float(rate));f->dispatcher(f,effSetBlockSize,0,block,nullptr,0);f->dispatcher(f,effMainsChanged,0,1,nullptr,0);
 f->setParameter(f,8,1.0f);
 if(changed>=0){float norm=changed==1?float(value+99)/198.0f:changed==7?float(value)/500.0f:changed==8?float(value)/100.0f:float(value)/99.0f;f->setParameter(f,changed,norm);}
 std::array<float,block>il{},ir{},ol{},orr{};Render r;r.samples.reserve(frames*2);double energy=0;std::uint32_t seed=0x44020003u;
 for(int base=0;base<frames;base+=block){for(int i=0;i<block;++i){seed=1664525u*seed+1013904223u;float n=(float((seed>>8)&65535u)/32768.0f-1.0f)*0.035f;float t=float(base+i)/rate;il[i]=0.12f*std::sin(6.28318530718f*330.0f*t)+n;ir[i]=0.10f*std::sin(6.28318530718f*550.0f*t)-n;}
  float*in[]={il.data(),ir.data()};float*out[]={ol.data(),orr.data()};f->processReplacing(f,in,out,block);
  for(int i=0;i<block;++i)for(int c=0;c<2;++c){float y=c?orr[i]:ol[i];if(!std::isfinite(y))throw std::runtime_error("nonfinite output");r.peak=std::max(r.peak,std::abs(y));energy+=double(y)*y;r.samples.push_back(y);}}
 r.rms=std::sqrt(energy/r.samples.size());f->dispatcher(f,effMainsChanged,0,0,nullptr,0);f->dispatcher(f,effClose,0,0,nullptr,0);dlclose(h);return r;
}
double delta(const Render&a,const Render&b){double e=0;for(std::size_t i=0;i<a.samples.size();++i){double d=a.samples[i]-b.samples[i];e+=d*d;}return std::sqrt(e/a.samples.size());}
}
int main(int argc,char**argv)try{
 if(argc!=2)throw std::runtime_error("usage: rom02_vst_audio_v01 PLUGIN.so");
 const auto base=render(argv[1]);if(!(base.rms>1e-6)||base.peak>=0.999f)throw std::runtime_error("ROM-02 wet output silent or unsafe");
 struct C{int p,v;const char*n;};
 constexpr std::array<C,16>cases{{{0,0,"DECAY min"},{0,99,"DECAY max"},{1,-99,"LFD min"},{1,99,"LFD max"},{2,0,"DIFFUSION min"},{2,99,"DIFFUSION max"},{3,0,"HFD min"},{3,99,"HFD max"},{4,0,"BANDWIDTH min"},{4,99,"BANDWIDTH max"},{5,0,"DETUNE RATE min"},{5,99,"DETUNE RATE max"},{6,0,"DETUNE AMT min"},{6,99,"DETUNE AMT max"},{7,0,"PRE-DELAY min"},{7,500,"PRE-DELAY max"}}};
 for(const auto&c:cases){const auto changed=render(argv[1],c.p,c.v);const auto d=delta(base,changed);std::cout<<c.n<<" delta="<<d<<" peak="<<changed.peak<<"\n";if(c.p==7&&c.v==0){if(d>1e-9)throw std::runtime_error("PRE-DELAY minimum should match the captured 0 ms startup value");}else if(d<=1e-9)throw std::runtime_error(std::string(c.n)+" did not affect output");if(changed.peak>=0.999f)throw std::runtime_error(std::string(c.n)+" output peak unsafe");}
 const auto dry=render(argv[1],8,0);if(delta(base,dry)<=1e-8)throw std::runtime_error("Mix did not affect audio");
 std::cout<<"ROM02_V01_AUDIO_PASS rms="<<base.rms<<" peak="<<base.peak<<" mix_delta="<<delta(base,dry)<<"\n";return 0;
}catch(const std::exception&e){std::cerr<<"ROM02_V01_AUDIO_FAIL "<<e.what()<<"\n";return 1;}

// Focused ROM-03 ROOM V0.2 stereo audio and parameter connectivity check.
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
constexpr int rate=48000, block=256, frames=48000;
struct H{int r=rate,b=block;} host;
VstIntPtr cb(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float){if(op==audioMasterVersion)return 2400;if(op==audioMasterGetSampleRate)return host.r;if(op==audioMasterGetBlockSize)return host.b;return 0;}
using Entry=AEffect*(*)(audioMasterCallback);
struct R{std::vector<float>x;double rms=0;float peak=0;};
R render(const char* so,int changed=-1,int value=0){
 void*h=dlopen(so,RTLD_NOW|RTLD_LOCAL);if(!h)throw std::runtime_error(dlerror());
 auto entry=reinterpret_cast<Entry>(dlsym(h,"VSTPluginMain"));if(!entry)throw std::runtime_error("entry missing");
 AEffect*f=entry(cb);if(!f||f->magic!=kEffectMagic||f->numInputs!=2||f->numOutputs!=2||f->numParams!=9||!f->processReplacing)throw std::runtime_error("ROOM ABI must be stereo, nine params");
 f->dispatcher(f,effOpen,0,0,nullptr,0);f->dispatcher(f,effSetSampleRate,0,0,nullptr,float(rate));f->dispatcher(f,effSetBlockSize,0,block,nullptr,0);f->dispatcher(f,effMainsChanged,0,1,nullptr,0);
 f->setParameter(f,8,1.0f); // wet-only for parameter response measurements
 if(changed>=0){float norm=0;
   if(changed==1)norm=float(value+99)/198.0f;
   else if(changed==7)norm=float(value)/500.0f;
   else norm=float(value)/99.0f;
   f->setParameter(f,changed,norm);
 }
 std::array<float,block> il{},ir{},ol{},orr{};R out;out.x.reserve(frames*2);double energy=0;std::uint32_t seed=0x29031026u;
 for(int base=0;base<frames;base+=block){for(int i=0;i<block;++i){seed=1664525u*seed+1013904223u;float n=(float((seed>>8)&65535u)/32768.0f-1.0f)*0.035f;float t=float(base+i)/rate;il[i]=0.12f*std::sin(6.28318530718f*330.0f*t)+n;ir[i]=0.10f*std::sin(6.28318530718f*550.0f*t)-n;}
 float*in[]={il.data(),ir.data()};float*outp[]={ol.data(),orr.data()};f->processReplacing(f,in,outp,block);
 for(int i=0;i<block;++i)for(int c=0;c<2;++c){float y=c?orr[i]:ol[i];if(!std::isfinite(y))throw std::runtime_error("nonfinite output");out.peak=std::max(out.peak,std::abs(y));energy+=double(y)*y;out.x.push_back(y);}}
 out.rms=std::sqrt(energy/out.x.size());f->dispatcher(f,effMainsChanged,0,0,nullptr,0);f->dispatcher(f,effClose,0,0,nullptr,0);dlclose(h);return out;
}
double delta(const R&a,const R&b){double e=0;for(std::size_t i=0;i<a.x.size();++i){double d=a.x[i]-b.x[i];e+=d*d;}return std::sqrt(e/a.x.size());}
}
int main(int argc,char**argv)try{
 if(argc!=2)throw std::runtime_error("usage: room_vst_audio_v02 PLUGIN.so");
 const auto base=render(argv[1]);if(!(base.rms>1e-6)||base.peak>=0.999f)throw std::runtime_error("ROOM wet output silent or unsafe");
 struct Case{int parameter,value;const char*name;};
 constexpr std::array<Case,16> cases{{
  {0,0,"DECAY min"},{0,99,"DECAY max"},{1,-99,"LFD min"},{1,99,"LFD max"},
  {2,0,"DIFFUSION min"},{2,99,"DIFFUSION max"},{3,0,"HFD min"},{3,99,"HFD max"},
  {4,0,"BANDWIDTH min"},{4,99,"BANDWIDTH max"},{5,0,"DETUNE RATE min"},{5,99,"DETUNE RATE max"},
  {6,0,"DETUNE AMT min"},{6,99,"DETUNE AMT max"},{7,0,"PRE-DELAY min"},{7,500,"PRE-DELAY max"}}};
 for(const auto&c:cases){const auto altered=render(argv[1],c.parameter,c.value);const auto d=delta(base,altered);std::cout<<c.name<<" delta="<<d<<" peak="<<altered.peak<<"\n";if(d<=1e-9)throw std::runtime_error(std::string(c.name)+" did not affect output");if(altered.peak>=0.999f)throw std::runtime_error(std::string(c.name)+" unsafe peak");}
 const auto dry=render(argv[1],8);if(delta(base,dry)<=1e-8)throw std::runtime_error("Mix parameter does not affect audio");
 std::cout<<"ROOM_V02_AUDIO_PASS rms="<<base.rms<<" peak="<<base.peak<<" mix_delta="<<delta(base,dry)<<"\n";return 0;
}catch(const std::exception&e){std::cerr<<"ROOM_V02_AUDIO_FAIL "<<e.what()<<"\n";return 1;}

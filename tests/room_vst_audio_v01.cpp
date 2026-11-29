// Focused audio/connectivity check for experimental ROM-03 ROOM VST2.
#include "mpc_vst2_abi.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <dlfcn.h>
#include <iostream>
#include <stdexcept>
#include <vector>
namespace {
constexpr int rate=48000, block=256, frames=48000;
struct H{int r=rate,b=block;} host;
VstIntPtr cb(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float){if(op==audioMasterVersion)return 2400;if(op==audioMasterGetSampleRate)return host.r;if(op==audioMasterGetBlockSize)return host.b;return 0;}
using Entry=AEffect*(*)(audioMasterCallback);
struct R{std::vector<float>x;double rms=0;float peak=0;};
R render(const char* so,float decay,float mix){
 void* h=dlopen(so,RTLD_NOW|RTLD_LOCAL);if(!h)throw std::runtime_error(dlerror());
 auto entry=reinterpret_cast<Entry>(dlsym(h,"VSTPluginMain"));if(!entry)throw std::runtime_error("entry missing");
 AEffect*f=entry(cb);if(!f||f->magic!=kEffectMagic||f->numInputs!=2||f->numOutputs!=2||f->numParams!=2||!f->processReplacing)throw std::runtime_error("ROOM ABI must be stereo, two params");
 f->dispatcher(f,effOpen,0,0,nullptr,0);f->dispatcher(f,effSetSampleRate,0,0,nullptr,float(rate));f->dispatcher(f,effSetBlockSize,0,block,nullptr,0);f->dispatcher(f,effMainsChanged,0,1,nullptr,0);
 f->setParameter(f,0,decay/99.0f);f->setParameter(f,1,mix/100.0f);
 std::array<float,block> il{},ir{},ol{},orr{};R out;out.x.reserve(frames*2);double energy=0;std::uint32_t seed=0x29031026u;
 for(int base=0;base<frames;base+=block){for(int i=0;i<block;++i){seed=1664525u*seed+1013904223u;float n=(float((seed>>8)&65535u)/32768.0f-1.0f)*0.035f;float t=float(base+i)/rate;il[i]=0.12f*std::sin(6.28318530718f*330.0f*t)+n;ir[i]=0.10f*std::sin(6.28318530718f*550.0f*t)-n;}
 float* in[]={il.data(),ir.data()};float*outp[]={ol.data(),orr.data()};f->processReplacing(f,in,outp,block);
 for(int i=0;i<block;++i)for(int c=0;c<2;++c){float y=c?orr[i]:ol[i];if(!std::isfinite(y))throw std::runtime_error("nonfinite sample");out.peak=std::max(out.peak,std::abs(y));energy+=double(y)*y;out.x.push_back(y);}}
 out.rms=std::sqrt(energy/out.x.size());f->dispatcher(f,effMainsChanged,0,0,nullptr,0);f->dispatcher(f,effClose,0,0,nullptr,0);dlclose(h);return out;
}
double delta(const R&a,const R&b){double e=0;for(std::size_t i=0;i<a.x.size();++i){double d=a.x[i]-b.x[i];e+=d*d;}return std::sqrt(e/a.x.size());}
}
int main(int argc,char**argv)try{if(argc!=2)throw std::runtime_error("usage: room_vst_audio_v01 PLUGIN.so");auto mid=render(argv[1],64,100);auto lo=render(argv[1],0,100);auto hi=render(argv[1],99,100);auto dry=render(argv[1],64,0);if(!(mid.rms>1e-6)||mid.peak>=0.999f)throw std::runtime_error("ROOM wet output silent or unsafe");double dl=delta(mid,lo),dh=delta(mid,hi),dm=delta(mid,dry);std::cout<<"ROM03 ROOM rms="<<mid.rms<<" peak="<<mid.peak<<" decay0_delta="<<dl<<" decay99_delta="<<dh<<" mix0_delta="<<dm<<"\n";if(dl<=1e-7||dh<=1e-7||dm<=1e-7)throw std::runtime_error("DECAY endpoint or Mix does not change audio");std::cout<<"ROOM_V01_AUDIO_PASS\n";return 0;}catch(const std::exception&e){std::cerr<<"ROOM_V01_AUDIO_FAIL "<<e.what()<<"\n";return 1;}

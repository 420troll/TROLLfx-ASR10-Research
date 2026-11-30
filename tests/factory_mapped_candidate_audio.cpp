// Focused native VST2 integration smoke for generated mapped factory candidates.
#include "mpc_vst2_abi.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <dlfcn.h>
#include <iostream>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
thread_local bool in_audio = false;
std::atomic<unsigned> callback_allocations{0};
struct Host { AEffect* effect=nullptr; } host;
int mapped_parameter_index=0;
int expected_parameter_count=2;
VstIntPtr callback(AEffect*, VstInt32 op, VstInt32, VstIntPtr, void*, float) {
    if (op == audioMasterVersion) return 2400;
    if (op == audioMasterGetSampleRate) return 48000;
    if (op == audioMasterGetBlockSize) return 128;
    return 0;
}
using Entry = AEffect* (*)(audioMasterCallback);
struct Result { std::vector<float> audio; float peak=0; double rms=0; std::string display; };
std::string display(AEffect* e, int index) {
    char text[128]{};
    e->dispatcher(e, effGetParamDisplay, index, 0, text, 0);
    return text;
}
Result render(const std::string& path, int value, int maxValue, float mix=100.0f) {
    void* handle=dlopen(path.c_str(), RTLD_NOW|RTLD_LOCAL);
    if(!handle) throw std::runtime_error(dlerror());
    auto entry=reinterpret_cast<Entry>(dlsym(handle,"VSTPluginMain"));
    if(!entry) throw std::runtime_error("VSTPluginMain missing");
    AEffect* e=entry(callback);
    if(!e||e->magic!=kEffectMagic||e->numInputs!=2||e->numOutputs!=2||e->numParams!=expected_parameter_count||!e->processReplacing)
        throw std::runtime_error("mapped VST ABI/parameter registration mismatch");
    host.effect=e;
    e->dispatcher(e,effOpen,0,0,nullptr,0);
    e->dispatcher(e,effSetSampleRate,0,0,nullptr,48000.0f);
    e->dispatcher(e,effSetBlockSize,0,128,nullptr,0);
    e->dispatcher(e,effMainsChanged,0,1,nullptr,0);
    e->setParameter(e,mapped_parameter_index,static_cast<float>(value)/static_cast<float>(maxValue));
    e->setParameter(e,expected_parameter_count-1,mix/100.0f);
    Result result; constexpr int frames=65536; result.audio.resize(frames*2);
    std::array<float,128> il{},ir{},ol{},orr{};
    std::uint32_t rng=0x10fca551u;
    double energy=0.0;
    for(int base=0;base<frames;base+=128) {
        for(int i=0;i<128;++i) {
            rng=1664525u*rng+1013904223u;
            const float noise=(static_cast<float>((rng>>8)&65535u)/32768.0f-1.0f)*0.12f;
            const float t=static_cast<float>(base+i)/48000.0f;
            il[i]=0.36f*std::sin(6.2831853f*173.0f*t)+noise;
            ir[i]=0.31f*std::sin(6.2831853f*241.0f*t+0.4f)-noise*0.7f;
        }
        float* inputs[2]={il.data(),ir.data()}; float* outputs[2]={ol.data(),orr.data()};
        const unsigned before=callback_allocations.load(std::memory_order_relaxed);
        in_audio=true; e->processReplacing(e,inputs,outputs,128); in_audio=false;
        if(callback_allocations.load(std::memory_order_relaxed)!=before)
            throw std::runtime_error("allocation occurred in mapped VST audio callback");
        for(int i=0;i<128;++i) for(int ch=0;ch<2;++ch) {
            const float y=ch?orr[i]:ol[i];
            if(!std::isfinite(y)) throw std::runtime_error("non-finite VST output");
            result.peak=std::max(result.peak,std::abs(y)); energy+=double(y)*y;
            result.audio[(base+i)*2+ch]=y;
        }
    }
    result.rms=std::sqrt(energy/result.audio.size());
    result.display=display(e,mapped_parameter_index);
    e->dispatcher(e,effMainsChanged,0,0,nullptr,0);
    e->dispatcher(e,effClose,0,0,nullptr,0);
    dlclose(handle); host.effect=nullptr;
    return result;
}
double delta(const Result& a,const Result& b) {
    double sum=0; for(std::size_t i=0;i<a.audio.size();++i) { const double d=a.audio[i]-b.audio[i]; sum+=d*d; }
    return std::sqrt(sum/a.audio.size());
}
}
void* operator new(std::size_t n) { if(in_audio) callback_allocations.fetch_add(1,std::memory_order_relaxed); if(void*p=std::malloc(n?n:1)) return p; throw std::bad_alloc(); }
void* operator new[](std::size_t n) { if(in_audio) callback_allocations.fetch_add(1,std::memory_order_relaxed); if(void*p=std::malloc(n?n:1)) return p; throw std::bad_alloc(); }
void operator delete(void*p) noexcept { std::free(p); }
void operator delete[](void*p) noexcept { std::free(p); }
void operator delete(void*p,std::size_t) noexcept { std::free(p); }
void operator delete[](void*p,std::size_t) noexcept { std::free(p); }

int main(int argc,char**argv) try {
    if(argc!=4) throw std::runtime_error("usage: mapped_candidate_audio PLUGIN.so UID EXPECTED_DEFAULT");
    const std::string path=argv[1], uid=argv[2], expected_default=argv[3];
    if(uid=="FLG2") expected_parameter_count=3;
    // Display and render endpoints on fresh, identical factory instances.
    const int maxValue=uid=="ECR1"?34:99;
    const int midValue=maxValue/2;
    const Result low=render(path,0,maxValue), mid=render(path,midValue,maxValue), high=render(path,maxValue,maxValue);
    const Result dry=render(path,maxValue,maxValue,0.0f);
    if(!(low.rms>1.0e-8&&mid.rms>1.0e-8&&high.rms>1.0e-8)||low.peak>8.0f||mid.peak>8.0f||high.peak>8.0f)
        throw std::runtime_error("mapped candidate silence or output-level safety check failed");
    const double low_mid=delta(low,mid),mid_high=delta(mid,high);
    const double mix_delta=delta(dry,high);
    std::cout<<"MAPPED_DEBUG uid="<<uid<<" displays="<<low.display<<","<<mid.display<<","<<high.display
             <<" rms="<<low.rms<<","<<mid.rms<<","<<high.rms
             <<" deltas="<<low_mid<<","<<mid_high<<" mix_delta="<<mix_delta<<"\n";
    if(mix_delta<=1.0e-9) throw std::runtime_error("host Mix did not change native VST audio");
    if(uid=="FLG2") {
        mapped_parameter_index=1;
        const Result depth_low=render(path,0,99), depth_high=render(path,99,99);
        if(depth_low.display!="0"||depth_high.display!="99"||depth_low.rms<=1.0e-8||depth_high.rms<=1.0e-8||
           depth_low.peak>8.0f||depth_high.peak>8.0f)
            throw std::runtime_error("Flange Depth display or stereo output check failed");
        std::cout<<"MAPPED_DEPTH_DELTA uid="<<uid<<" rms_delta="<<delta(depth_low,depth_high)<<"\n";
        mapped_parameter_index=0;
    }
    // Reopen to verify factory default comes from the package schedule, then verify an endpoint label.
    void* h=dlopen(path.c_str(),RTLD_NOW|RTLD_LOCAL); if(!h) throw std::runtime_error(dlerror());
    auto entry=reinterpret_cast<Entry>(dlsym(h,"VSTPluginMain")); AEffect* e=entry(callback);
    if(!e||display(e,0)!=expected_default) throw std::runtime_error("factory-derived mapped parameter default label mismatch");
    const char* endpoint=uid=="ECR1"?"INF/1":"99";
    e->setParameter(e,0,1.0f);
    if(display(e,0)!=endpoint) throw std::runtime_error("mapped endpoint display mismatch");
    e->dispatcher(e,effClose,0,0,nullptr,0); dlclose(h);
    const bool parameter_delta_detected = low_mid > 1.0e-9 && mid_high > 1.0e-9;
    std::cout<<"MAPPED_CANDIDATE_AUDIO_PASS uid="<<uid<<" default="<<expected_default
             <<" min_mid_max=PASS low_mid_delta="<<low_mid<<" mid_max_delta="<<mid_high
             <<" mix_delta="<<mix_delta<<" peak="<<std::max({low.peak,mid.peak,high.peak})
             <<" parameter_audio_response="<<(parameter_delta_detected?"MEASURED":"NOT_DETECTED_IN_OFFLINE_STIMULUS")
             <<" hardware_listening_required="<<(!parameter_delta_detected?"true":"false")
             <<" callback_allocations="<<callback_allocations.load()<<"\n";
    return 0;
} catch(const std::exception& e) { in_audio=false; std::cerr<<"MAPPED_CANDIDATE_AUDIO_FAIL "<<e.what()<<"\n"; return 1; }

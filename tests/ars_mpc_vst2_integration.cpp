// Binary-bound smoke/integration test for the ARS MPC Force VST2 frontend.
#include "mpc_vst2_abi.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <dlfcn.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <new>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
thread_local bool in_audio=false;
std::atomic<unsigned> audio_allocations{0};
struct Host { double rate=48000.0; int block=256; } host;
using Entry=AEffect*(*)(audioMasterCallback);
VstIntPtr host_callback(AEffect*,VstInt32 op,VstInt32,VstIntPtr,void*,float) {
    switch(op) {
      case audioMasterVersion:return 2400;
      case audioMasterGetSampleRate:return static_cast<VstIntPtr>(host.rate);
      case audioMasterGetBlockSize:return host.block;
      default:return 0;
    }
}
[[noreturn]] void fail(const std::string& why) { throw std::runtime_error(why); }
std::string param_name(AEffect* e,int index) {
    char text[128]{};e->dispatcher(e,effGetParamName,index,0,text,0);return text;
}
std::string param_display(AEffect* e,int index) {
    char text[128]{};e->dispatcher(e,effGetParamDisplay,index,0,text,0);return text;
}
struct Expected { std::string name; float value=0; };
struct Block { std::array<float,256> left{},right{}; };
class Plugin {
public:
    explicit Plugin(const std::filesystem::path& path) {
        library_=dlopen(path.c_str(),RTLD_NOW|RTLD_LOCAL);
        if(!library_)fail(dlerror());
        auto entry=reinterpret_cast<Entry>(dlsym(library_,"VSTPluginMain"));
        if(!entry)fail("VSTPluginMain export missing");
        effect_=entry(host_callback);
        if(!effect_||effect_->magic!=kEffectMagic||effect_->numInputs!=2||effect_->numOutputs!=2||
           effect_->numParams<=0||!effect_->processReplacing||!effect_->setParameter||!effect_->getParameter)
            fail("VST2 entry point or stereo ABI is invalid");
        effect_->dispatcher(effect_,effOpen,0,0,nullptr,0);
        effect_->dispatcher(effect_,effSetSampleRate,0,0,nullptr,float(host.rate));
        effect_->dispatcher(effect_,effSetBlockSize,0,host.block,nullptr,0);
        effect_->dispatcher(effect_,effMainsChanged,0,1,nullptr,0);
    }
    ~Plugin() {
        if(effect_) {
            effect_->dispatcher(effect_,effMainsChanged,0,0,nullptr,0);
            effect_->dispatcher(effect_,effClose,0,0,nullptr,0);
        }
        if(library_)dlclose(library_);
    }
    AEffect* get()const{return effect_;}
    void set(int index,float value){effect_->setParameter(effect_,index,value);}
    float get(int index)const{return effect_->getParameter(effect_,index);}
    void block(const std::vector<float>& input,std::size_t& cursor,Block& result) {
        std::array<float,256> il{},ir{};
        for(int i=0;i<host.block;++i) {
            il[i]=input[(cursor*2)%input.size()];ir[i]=input[(cursor*2+1)%input.size()];
            cursor=(cursor+1)%(input.size()/2);
        }
        float* in[2]={il.data(),ir.data()};float* out[2]={result.left.data(),result.right.data()};
        const auto before=audio_allocations.load(std::memory_order_relaxed);
        in_audio=true;effect_->processReplacing(effect_,in,out,host.block);in_audio=false;
        if(audio_allocations.load(std::memory_order_relaxed)!=before)fail("allocation in audio callback");
        for(int i=0;i<host.block;++i)
            if(!std::isfinite(result.left[i])||!std::isfinite(result.right[i]))fail("non-finite stereo output");
    }
private:
    void* library_=nullptr;AEffect* effect_=nullptr;
};
struct Metrics { double rms_l=0,rms_r=0,peak=0; std::vector<float> audio; };
Metrics render(Plugin& p,const std::vector<float>& input,std::size_t& cursor,int frames) {
    Metrics m;m.audio.reserve(std::size_t(frames)*2);double el=0,er=0;
    for(int base=0;base<frames;base+=host.block) {
        Block b;p.block(input,cursor,b);
        for(int i=0;i<host.block;++i) {
            const float l=b.left[i],r=b.right[i];el+=double(l)*l;er+=double(r)*r;
            m.peak=std::max(m.peak,double(std::max(std::abs(l),std::abs(r))));
            m.audio.push_back(l);m.audio.push_back(r);
        }
    }
    m.rms_l=std::sqrt(el/frames);m.rms_r=std::sqrt(er/frames);return m;
}
void settle(Plugin& p,const std::vector<float>& input,std::size_t& cursor) {
    Block b;
    for(int i=0;i<120;++i) {
        p.block(input,cursor,b);
        if((i%8)==7)std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}
double distance(const std::vector<float>& a,const std::vector<float>& b) {
    if(a.size()!=b.size())fail("audio comparison length mismatch");
    double sum=0;for(std::size_t i=0;i<a.size();++i){const double d=double(a[i])-b[i];sum+=d*d;}
    return std::sqrt(sum/a.size());
}
void save(const std::filesystem::path& path,const std::vector<float>& audio) {
    std::ofstream f(path,std::ios::binary);if(!f)fail("cannot write render");
    f.write(reinterpret_cast<const char*>(audio.data()),std::streamsize(audio.size()*sizeof(float)));
    if(!f)fail("failed writing render");
}
}
void* operator new(std::size_t n) { if(in_audio)audio_allocations.fetch_add(1,std::memory_order_relaxed);if(void*p=std::malloc(n?n:1))return p;throw std::bad_alloc(); }
void* operator new[](std::size_t n) { if(in_audio)audio_allocations.fetch_add(1,std::memory_order_relaxed);if(void*p=std::malloc(n?n:1))return p;throw std::bad_alloc(); }
void operator delete(void*p)noexcept{std::free(p);}void operator delete[](void*p)noexcept{std::free(p);}
void operator delete(void*p,std::size_t)noexcept{std::free(p);}void operator delete[](void*p,std::size_t)noexcept{std::free(p);}

int main(int argc,char** argv) try {
    if(argc!=5)fail("usage: ars_mpc_vst2_integration PLUGIN.so PARAMS.tsv STIMULUS.f32 RENDERS");
    const std::filesystem::path plugin_path=argv[1],expected_path=argv[2],stimulus_path=argv[3],render_dir=argv[4];
    std::ifstream expected_file(expected_path);if(!expected_file)fail("cannot read parameter expectations");
    std::vector<Expected> expected;std::string line;
    while(std::getline(expected_file,line)) {
        const auto first=line.find('\t'),second=line.find('\t',first+1);
        if(first==std::string::npos||second==std::string::npos)fail("malformed parameter expectation row");
        expected.push_back({line.substr(first+1,second-first-1),std::stof(line.substr(second+1))});
    }
    std::ifstream stim_file(stimulus_path,std::ios::binary|std::ios::ate);
    if(!stim_file)fail("cannot read deterministic stimulus");
    const auto stim_size=stim_file.tellg();if(stim_size<=0||stim_size%std::streamoff(sizeof(float)*2))fail("invalid stereo stimulus");
    std::vector<float> stimulus(std::size_t(stim_size)/sizeof(float));stim_file.seekg(0);stim_file.read(reinterpret_cast<char*>(stimulus.data()),stim_size);
    for(float x:stimulus)if(!std::isfinite(x))fail("invalid stimulus sample");
    std::filesystem::create_directories(render_dir);

    Plugin plugin(plugin_path);AEffect* e=plugin.get();
    if(e->numParams!=int(expected.size()))fail("parameter count differs from SDK parameter dump");
    std::map<std::string,int> indices;std::map<int,std::vector<int>> sends;int mappings=0,variations=0;
    for(int i=0;i<e->numParams;++i) {
        std::string name=param_name(e,i),want=expected[i].name.substr(0,31);
        if(name!=want)fail("parameter identity mismatch at index "+std::to_string(i)+": "+name+" != "+want);
        if(!indices.emplace(name,i).second)fail("duplicate VST parameter identity: "+name);
        if(i==0)continue;
        const auto sep=name.find('_');
        if(sep!=2||name.size()<4||name[0]<'0'||name[0]>'5'||name[1]<'0'||name[1]>'9')
            fail("unexpected non-effect parameter: "+name);
        const std::string key=name.substr(3);
        if(key=="variation")++variations;
        else if(key.rfind("send",0)==0)sends[std::stoi(name.substr(0,2))].push_back(i);
        else ++mappings;
        // Walk every exposed host control through both normalized endpoints,
        // then restore its exact SDK-reported default before audio playback.
        plugin.set(i,0.0f);if(std::abs(plugin.get(i))>1.0e-6f)fail("parameter minimum did not round-trip: "+name);
        plugin.set(i,1.0f);if(std::abs(plugin.get(i)-1.0f)>1.0e-6f)fail("parameter maximum did not round-trip: "+name);
        plugin.set(i,expected[i].value);
        if(std::abs(plugin.get(i)-expected[i].value)>1.0e-4f)fail("parameter default did not restore: "+name);
    }
    if(mappings!=682)fail("expected 682 effect parameter mappings, got "+std::to_string(mappings));
    if(param_name(e,0)!="Effect")fail("effect selector is not parameter zero");
    VstParameterProperties selector{};
    if(!e->dispatcher(e,effGetParameterProperties,0,0,&selector,0)||selector.maxInteger!=49)
        fail("effect selector does not expose 50 choices");
    for(const auto& pair:indices) {
        const auto& name=pair.first;
        if(name.find("Wet/Dry")!=std::string::npos||name.find("Wet Dry")!=std::string::npos||name=="Mix")
            fail("unexpected global Wet/Dry control: "+name);
    }
    // Dual Delay has two independent native sends. Confirm host edits do not alias.
    auto send1=indices.find("04_send1"),send2=indices.find("04_send2");
    if(send1==indices.end()||send2==indices.end()||send1->second==send2->second)
        fail("independent Dual Delay bus send controls are missing");
    plugin.set(send1->second,0.23f);plugin.set(send2->second,0.79f);
    if(std::abs(plugin.get(send1->second)-0.23f)>1.0e-4f||std::abs(plugin.get(send2->second)-0.79f)>1.0e-4f)
        fail("independent bus send parameters alias");

    // State chunk round-trip: selector, mapped control, and separate bus sends.
    auto mapped4=std::find_if(indices.begin(),indices.end(),[](const auto& x){return x.first.rfind("04_",0)==0&&x.first.find("send") == std::string::npos&&x.first!="04_variation";});
    if(mapped4==indices.end())fail("Dual Delay has no mapped control for state round-trip");
    plugin.set(0,3.0f/49.0f);plugin.set(mapped4->second,0.613f);plugin.set(send1->second,0.19f);plugin.set(send2->second,0.83f);
    void* chunk=nullptr;const auto bytes=e->dispatcher(e,effGetChunk,0,0,&chunk,0);
    if(bytes<=0||!chunk)fail("state chunk export failed");
    std::vector<std::uint8_t> state(static_cast<std::uint8_t*>(chunk),static_cast<std::uint8_t*>(chunk)+bytes);
    plugin.set(0,0);plugin.set(mapped4->second,0);plugin.set(send1->second,1);plugin.set(send2->second,0);
    if(!e->dispatcher(e,effSetChunk,0,VstIntPtr(state.size()),state.data(),0))fail("state chunk import failed");
    if(std::abs(plugin.get(0)-3.0f/49.0f)>1.0e-4f||std::abs(plugin.get(mapped4->second)-0.613f)>1.0e-4f||
       std::abs(plugin.get(send1->second)-0.19f)>1.0e-4f||std::abs(plugin.get(send2->second)-0.83f)>1.0e-4f)
        fail("state round-trip missed effect, mapped parameter, or independent sends");

    std::size_t cursor=0;std::vector<float> prior;double min_switch_delta=1.0e9;std::uint64_t processed=0;std::uint64_t non_silent=0;
    std::vector<Metrics> slot_metrics;slot_metrics.reserve(50);
    for(int slot=1;slot<=50;++slot) {
        plugin.set(0,float(slot-1)/49.0f);settle(plugin,stimulus,cursor);
        Metrics current;
        for(int attempt=0;attempt<8;++attempt) {
            current=render(plugin,stimulus,cursor,8192);processed+=8192;
            if(current.rms_l>0&&current.rms_r>0)break;
            settle(plugin,stimulus,cursor);
        }
        if(current.rms_l<=0||current.rms_r<=0)fail("effect slot "+std::to_string(slot)+" produced silent stereo output");
        if(current.peak>16.0)fail("effect slot "+std::to_string(slot)+" exceeded the numerical output guard");
        for(float sample:current.audio)if(sample!=0.0f)++non_silent;
        if(!prior.empty()) {
            const double change=distance(prior,current.audio);min_switch_delta=std::min(min_switch_delta,change);
            if(change<1.0e-8)fail("effect selection did not change output at slot "+std::to_string(slot));
        }
        prior=current.audio;
        const auto path=render_dir/("slot-"+(slot<10?std::string("0"):std::string())+std::to_string(slot)+".f32");
        save(path,current.audio);slot_metrics.push_back(std::move(current));
    }
    // Exercise each dual-delay bus independently in the signal path.
    plugin.set(0,3.0f/49.0f);plugin.set(send1->second,1.0f);plugin.set(send2->second,0.0f);settle(plugin,stimulus,cursor);
    auto bus1=render(plugin,stimulus,cursor,8192);processed+=8192;
    plugin.set(send1->second,0.0f);plugin.set(send2->second,1.0f);settle(plugin,stimulus,cursor);
    auto bus2=render(plugin,stimulus,cursor,8192);processed+=8192;
    if(bus1.rms_l<=0||bus1.rms_r<=0||bus2.rms_l<=0||bus2.rms_r<=0||distance(bus1.audio,bus2.audio)<1.0e-8)
        fail("Dual Delay bus sends did not mix independently");
    save(render_dir/"bus1-only.f32",bus1.audio);save(render_dir/"bus2-only.f32",bus2.audio);
    if(audio_allocations.load()!=0)fail("audio callback allocation counter is nonzero");
    for(int slot=1;slot<=50;++slot) {
        const auto& m=slot_metrics[slot-1];
        std::cout<<"SLOT "<<slot<<" PASS frames=8192 rms_l="<<m.rms_l<<" rms_r="<<m.rms_r<<" peak="<<m.peak<<"\n";
    }
    std::cout<<"ARS_MPC_NATIVE_PASS parameters="<<e->numParams<<" mapped_controls="<<mappings
             <<" variations="<<variations<<" slots=50 switching=PASS state=PASS dual_delay_buses=PASS"
             <<" processed_dsp_frames="<<processed<<" non_silent_output_frames="<<non_silent
             <<" callback_allocations="<<audio_allocations.load()<<" minimum_switch_delta="<<min_switch_delta<<"\n";
    return 0;
} catch(const std::exception& e) {
    in_audio=false;std::cerr<<"ARS_MPC_NATIVE_FAIL "<<e.what()<<"\n";return 1;
}

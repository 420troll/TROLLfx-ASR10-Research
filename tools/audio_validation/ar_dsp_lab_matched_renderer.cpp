// Research-only adapter differential: validated FactoryRuntime versus direct
// checkpoint execution and the isolated MAME-derived ES5510 reference.
#include "trollfx/es5510_factory_runtime.hpp"
#include "factory_runtime_audio_adapter.h"
#include "es5510.h"
#include "mame_es5510_standalone.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace trollfx::es5510;

namespace {
struct Event { std::uint64_t frame, id, cycles; std::uint8_t gpr; std::uint32_t value; };
std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> out; std::size_t at=0;
    for (;;) { auto end=s.find(',',at); out.push_back(s.substr(at,end==std::string::npos?end:end-at));
        if(end==std::string::npos) break;
        at=end+1; }
    return out;
}
std::vector<Event> read_schedule(const std::string& path) {
    std::ifstream f(path); std::string line;
    if(!std::getline(f,line)) throw std::runtime_error("missing captured firmware schedule header");
    if(!line.empty()&&line.back()=='\r') line.pop_back();
    if(line!="relative_dsp_frame,event_id,cpu_cycles,gpr,value24")
        throw std::runtime_error("invalid captured firmware schedule header");
    std::vector<Event> out; std::uint64_t last_frame=0,last_id=0; bool first=true;
    while(std::getline(f,line)) {
        if(!line.empty()&&line.back()=='\r') line.pop_back();
        if(line.empty()) continue;
        const auto c=split(line); if(c.size()!=5) throw std::runtime_error("bad firmware schedule row");
        Event e{std::stoull(c[0]),std::stoull(c[1]),std::stoull(c[2]),
                static_cast<std::uint8_t>(std::stoul(c[3],nullptr,16)),
                static_cast<std::uint32_t>(std::stoul(c[4],nullptr,16))};
        if(e.gpr>=0xc0||e.value>0xffffffu||(!first&&(e.frame<last_frame||e.id<=last_id)))
            throw std::runtime_error("firmware writes are invalid or out of CPU event order");
        first=false;last_frame=e.frame;last_id=e.id;out.push_back(e);
    }
    if(!f.eof()) throw std::runtime_error("failed while reading firmware schedule");
    return out;
}
void host_write(ES5510& dsp,const Event& e) {
    dsp.set_host_context(e.cycles,0);
    dsp.host_w(0,(e.value>>16)&255);dsp.host_w(1,(e.value>>8)&255);
    dsp.host_w(2,e.value&255);dsp.host_w(0xa0,e.gpr);
}
std::int16_t mame_lane(const trollfx::esp::MameES5510& dsp,unsigned lane) {
    static constexpr std::uint8_t regs[8]={235,234,237,236,239,238,241,240};
    const std::uint32_t word=dsp.registerValue(regs[lane]);
    return static_cast<std::int16_t>((word>>8)&0xffffu);
}
std::array<std::int16_t,2> fixture_input(std::uint64_t n,double rate) {
    // Deterministic, bounded multitone with an asymmetric first-frame marker.
    const double t=static_cast<double>(n)/rate;
    long l=std::lround(5400.0*std::sin(2.0*3.14159265358979323846*431.0*t));
    long r=std::lround(4700.0*std::sin(2.0*3.14159265358979323846*997.0*t));
    if(n==0){l+=8500;r-=6100;}
    return {static_cast<std::int16_t>(std::clamp<long>(l,-32768,32767)),
            static_cast<std::int16_t>(std::clamp<long>(r,-32768,32767))};
}
float normalized(std::int16_t x) { return static_cast<float>(x)/32768.0f; }
std::uint32_t capture_reg(ES5510& dsp,unsigned reg) { return dsp.register_value(static_cast<std::uint8_t>(reg)); }
}

int main(int argc,char**argv) try {
    if(argc!=11) throw std::runtime_error("usage: MATCH slot name words program_sha checkpoint checkpoint_sha rate schedule.csv frames private_trace_prefix");
    const auto slot=static_cast<EffectSlot>(std::stoul(argv[1]));
    const auto words=static_cast<std::uint32_t>(std::stoul(argv[3]));
    const std::string program_sha=argv[4],checkpoint=argv[5],checkpoint_sha=argv[6];
    const double rate=std::stod(argv[7]); const auto frames=std::stoull(argv[9]);
    if(!frames||rate<8000||rate>192000||program_sha.size()!=64||checkpoint_sha.size()!=64)
        throw std::runtime_error("invalid target, clock, identity or frame count");
    const auto events=read_schedule(argv[8]);
    if(events.size()>EffectRegistry::kMaxFirmwareEvents||(!events.empty()&&events.back().frame>=frames))
        throw std::runtime_error("firmware schedule exceeds selected replay window");

    EffectDescriptor d;d.slot=slot;d.factory_name=argv[2];d.active_program_words=words;d.end_word=words-1;
    d.program_sha256=program_sha;d.factory_reference_rate_hz=rate;d.routing={0x48,2,1,true};
    d.run_checkpoint_path=checkpoint;d.run_checkpoint_sha256=checkpoint_sha;
    for(const auto&e:events)d.firmware_event_schedule.push_back({e.frame,e.gpr,e.value});
    ValidatedEffectPackage package;package.descriptor=d;
    // The wrapper calls the fail-closed importer and passes only an eligible
    // descriptor whose checkpoint, program, route, reset and schedule hashes match.
    package.validation_receipt_valid=package.initialization_state_valid=package.program_identity_valid=
        package.pipeline_reset_valid=package.routing_valid=true;
    EffectRegistry registry;std::string error;
    if(!registry.register_validated(std::move(package),&error))throw std::runtime_error("registry rejected package: "+error);
    const auto* validated=registry.find(slot);

    FILE*f=std::fopen(checkpoint.c_str(),"rb");if(!f)throw std::runtime_error("cannot open RUN checkpoint");
    ES5510 direct;if(!direct.load_capture_after_pipeline_reset(f)){std::fclose(f);throw std::runtime_error("direct DSP rejected checkpoint");}std::fclose(f);
    f=std::fopen(checkpoint.c_str(),"rb");if(!f)throw std::runtime_error("cannot reopen RUN checkpoint");
    trollfx::esp::MameES5510 reference;
    if(!reference.prepare()||!reference.loadCaptureAfterPipelineReset(f)){std::fclose(f);throw std::runtime_error("reference DSP rejected checkpoint");}std::fclose(f);
    FactoryRuntime runtime;
    if(!runtime.loadEffect(*validated,RateMode::FactoryReference))throw std::runtime_error(runtime.getStatus().message);

    std::uint32_t initial_diff_regs=0,initial_first=0;
    for(unsigned r=0;r<256;++r)if(capture_reg(direct,r)!=reference.registerValue(static_cast<std::uint8_t>(r))){if(!initial_diff_regs)initial_first=r;++initial_diff_regs;}
    std::uint64_t event_index=0,applied=0,mame_applied=0,register_diff_frames=0,register_diff_pairs=0;
    std::uint64_t first_diff_frame=UINT64_MAX;unsigned first_diff_reg=0;std::uint32_t first_direct=0,first_reference=0;
    std::uint64_t serial_diff_samples=0;double serial_sq=0;std::uint32_t serial_peak=0;
    std::vector<std::array<std::int16_t,2>> direct_out(frames);
    for(std::uint64_t frame=0;frame<frames;++frame){
        while(event_index<events.size()&&events[event_index].frame==frame){
            host_write(direct,events[event_index]);reference.setRegister(events[event_index].gpr,events[event_index].value);
            ++event_index;++applied;++mame_applied;
        }
        const auto in=fixture_input(frame,rate);direct.ser_w(4,in[0]);direct.ser_w(5,in[1]);
        std::array<std::int16_t,8> lanes{};lanes[4]=in[0];lanes[5]=in[1];
        direct.run_frame();reference.runFrameWithSerialState(lanes);
        direct_out[frame]={direct.ser_r(2),direct.ser_r(3)};
        bool differs=false;
        for(unsigned reg=0;reg<256;++reg){const auto a=capture_reg(direct,reg),b=reference.registerValue(static_cast<std::uint8_t>(reg));
            if(a!=b){differs=true;++register_diff_pairs;if(first_diff_frame==UINT64_MAX){first_diff_frame=frame;first_diff_reg=reg;first_direct=a;first_reference=b;}}}
        if(differs)++register_diff_frames;
        const auto ml=mame_lane(reference,2),mr=mame_lane(reference,3);
        for(unsigned ch=0;ch<2;++ch){const int delta=int(direct_out[frame][ch])-int(ch?mr:ml);if(delta){++serial_diff_samples;serial_sq+=double(delta)*delta;serial_peak=std::max(serial_peak,static_cast<std::uint32_t>(std::abs(delta)));}}
    }
    if(event_index!=events.size())throw std::runtime_error("not all ordered CPU writes fit in the replay window");

    // Capture only the one-frame instruction window at the first direct/MAME
    // divergence. Both files are explicitly placed in the private output area.
    if(first_diff_frame!=UINT64_MAX){
        FILE*direct_file=std::fopen((std::string(argv[10])+".direct.csv").c_str(),"wb");
        FILE*mame_file=std::fopen((std::string(argv[10])+".mame.csv").c_str(),"wb");
        if(!direct_file||!mame_file)throw std::runtime_error("cannot open private divergence trace outputs");
        FILE*cp=std::fopen(checkpoint.c_str(),"rb");ES5510 traced_direct;
        if(!cp||!traced_direct.load_capture_after_pipeline_reset(cp)){if(cp)std::fclose(cp);throw std::runtime_error("direct trace replay could not load checkpoint");}std::fclose(cp);
        cp=std::fopen(checkpoint.c_str(),"rb");trollfx::esp::MameES5510 traced_mame;
        if(!cp||!traced_mame.prepare()||!traced_mame.loadCaptureAfterPipelineReset(cp)){if(cp)std::fclose(cp);throw std::runtime_error("MAME trace replay could not load checkpoint");}std::fclose(cp);
        std::size_t trace_event=0;
        for(std::uint64_t frame=0;frame<=first_diff_frame;++frame){
            while(trace_event<events.size()&&events[trace_event].frame==frame){host_write(traced_direct,events[trace_event]);traced_mame.setRegister(events[trace_event].gpr,events[trace_event].value);++trace_event;}
            const auto in=fixture_input(frame,rate);traced_direct.ser_w(4,in[0]);traced_direct.ser_w(5,in[1]);
            std::array<std::int16_t,8> serial{};serial[4]=in[0];serial[5]=in[1];
            if(frame==first_diff_frame){traced_direct.set_diagnostic_trace(direct_file);traced_mame.setDiagnosticTrace(mame_file);}
            traced_direct.run_frame();traced_mame.runFrameWithSerialState(serial);
            if(frame==first_diff_frame){traced_direct.set_diagnostic_trace(nullptr);traced_mame.setDiagnosticTrace(nullptr);break;}
        }
        std::fclose(direct_file);std::fclose(mame_file);
    }

    // Runtime takes the exact same fixture and processes at the factory rate.
    // Its documented two-frame adapter latency is removed for comparison.
    constexpr std::size_t latency=2;
    std::vector<float> input(2*(frames+latency)),output(input.size());
    for(std::uint64_t i=0;i<frames+latency;++i){const auto x=fixture_input(i,rate);input[2*i]=normalized(x[0]);input[2*i+1]=normalized(x[1]);}
    const std::size_t block=256;
    for(std::size_t off=0;off<frames+latency;off+=block){const auto n=std::min(block,static_cast<std::size_t>(frames+latency)-off);
        if(!runtime.processStereo(input.data()+2*off,output.data()+2*off,n,rate))throw std::runtime_error(runtime.getStatus().message);}
    const auto rs=runtime.getStatus();double runtime_sq=0;std::uint64_t runtime_diff_samples=0;float runtime_peak=0;
    for(std::uint64_t i=0;i<frames;++i)for(unsigned ch=0;ch<2;++ch){const float candidate=output[2*(i+latency)+ch];const float expected=normalized(direct_out[i][ch]);
        const float delta=candidate-expected;runtime_sq+=double(delta)*delta;runtime_peak=std::max(runtime_peak,std::abs(delta));if(delta!=0.0f)++runtime_diff_samples;}

    // Exercise the existing production audio-host registry adapter at 48 kHz
    // host rate, using the same package/checkpoint/schedule and 48 kHz fixture.
    FactoryRuntime reference48;
    if(!reference48.loadEffect(*validated,RateMode::FactoryReference))throw std::runtime_error(reference48.getStatus().message);
    trollfx::audio::RegistryFactoryRuntimeProcessor host_adapter(registry);
    host_adapter.prepare(static_cast<trollfx::audio::Effect>(slot-1),static_cast<std::uint32_t>(std::lround(rate)));
    const std::uint64_t host_frames=static_cast<std::uint64_t>(std::ceil((frames+latency)*48000.0/rate))+1;
    std::vector<float> host_input(2*host_frames),reference48_out(2*host_frames),adapter_out(2*host_frames);
    for(std::uint64_t i=0;i<host_frames;++i){const auto x=fixture_input(i,48000.0);host_input[2*i]=normalized(x[0]);host_input[2*i+1]=normalized(x[1]);}
    for(std::size_t off=0;off<host_frames;off+=block){const auto n=std::min(block,static_cast<std::size_t>(host_frames)-off);
        if(!reference48.processStereo(host_input.data()+2*off,reference48_out.data()+2*off,n,48000.0))throw std::runtime_error(reference48.getStatus().message);
        host_adapter.process(host_input.data()+2*off,adapter_out.data()+2*off,n);}
    const auto rs48=reference48.getStatus();std::uint64_t host_adapter_diff_samples=0;double host_adapter_sq=0;float host_adapter_peak=0;
    for(std::size_t i=0;i<adapter_out.size();++i){const float delta=adapter_out[i]-reference48_out[i];if(delta!=0.0f)++host_adapter_diff_samples;host_adapter_sq+=double(delta)*delta;host_adapter_peak=std::max(host_adapter_peak,std::abs(delta));}

    const auto schedule_complete=rs.initialization_schedule_complete&&rs.firmware_writes_pending==0;
    std::cout.precision(12);
    std::cout<<"{\"slot\":"<<unsigned(slot)<<",\"name\":\""<<argv[2]<<"\",\"frames\":"<<frames
       <<",\"sample_rate_hz\":"<<rate<<",\"input\":\"fixed asymmetric 431/997 Hz PCM16 multitone; frame-zero marker\""
       <<",\"routing\":\"SER2 L/R input -> SER1 L/R output\",\"initial_direct_vs_mame_register_differences\":"<<initial_diff_regs
       <<",\"initial_first_differing_register\":"<<(initial_diff_regs?std::to_string(initial_first):"null")
       <<",\"ordered_firmware_events\":"<<events.size()<<",\"direct_events_applied\":"<<applied<<",\"mame_events_applied\":"<<mame_applied
       <<",\"runtime_events_applied\":"<<rs.scheduled_writes_applied<<",\"runtime_events_pending\":"<<rs.firmware_writes_pending
       <<",\"runtime_initialization_complete\":"<<(schedule_complete?"true":"false")
       <<",\"direct_vs_mame_register_diff_frames\":"<<register_diff_frames<<",\"direct_vs_mame_register_diff_pairs\":"<<register_diff_pairs
       <<",\"first_direct_vs_mame_divergence\":";
    if(first_diff_frame==UINT64_MAX)std::cout<<"null";else std::cout<<"{\"frame\":"<<first_diff_frame<<",\"register\":"<<first_diff_reg<<",\"direct\":"<<first_direct<<",\"mame\":"<<first_reference<<"}";
    std::cout<<",\"direct_vs_mame_serial_diff_samples\":"<<serial_diff_samples<<",\"direct_vs_mame_serial_rms_lsb\":"<<std::sqrt(serial_sq/(2.0*frames))
       <<",\"direct_vs_mame_serial_peak_lsb\":"<<serial_peak<<",\"runtime_vs_direct_aligned_latency_frames\":"<<latency
       <<",\"runtime_vs_direct_nonzero_float_differences\":"<<runtime_diff_samples<<",\"runtime_vs_direct_rms_float\":"<<std::sqrt(runtime_sq/(2.0*frames))
       <<",\"runtime_vs_direct_peak_float\":"<<runtime_peak<<",\"runtime_dsp_frames\":"<<rs.processed_dsp_frames<<",\"host_adapter_host_frames\":"<<host_frames<<",\"host_adapter_48k_dsp_frames\":"<<rs48.processed_dsp_frames<<",\"host_rate_direct_runtime_scheduled_writes_applied\":"<<rs48.scheduled_writes_applied<<",\"registry_host_adapter_nonzero_differences\":"<<host_adapter_diff_samples<<",\"registry_host_adapter_rms_float\":"<<std::sqrt(host_adapter_sq/adapter_out.size())<<",\"registry_host_adapter_peak_float\":"<<host_adapter_peak<<",\"registry_host_adapter_latency_frames\":"<<host_adapter.latency_frames()<<"}\n";
    if(!schedule_complete||rs.scheduled_writes_applied!=events.size()||rs.processed_dsp_frames!=frames+latency)return 3;
    return 0;
} catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}

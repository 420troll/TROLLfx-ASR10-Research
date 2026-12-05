// SPDX-License-Identifier: GPL-3.0-only
// Host-neutral selection pilot; use the original runtime and validated assets.
// No file I/O, allocation, ownership destruction or locks in process().
#pragma once
#include "trollfx/fx_unit_registry.hpp"
#include "trollfx/fx_unit_routing.hpp"
#include "trollfx/factory_raw_variations.hpp"
#include "trollfx/original_parameter_conversion.hpp"
#include "trollfx/fx_unit_switch.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
namespace trollfx::es5510::fx_unit {
enum class StageResult {Queued,Busy,InvalidPackage,PrepareFailed};
enum class InputPolicy {FactoryInput,LegacySplit,EffectDefault};
class Controller final {
    struct Prepared {
        const Definition* definition;
        FactoryProgramController engine;
        std::array<std::array<float,32>,2> pad{};
        std::size_t pad_delay=0,pad_pos=0;
        void align(float* const* out,std::size_t frames) noexcept {
            if(!pad_delay)return;
            for(std::size_t i=0;i<frames;++i){
                for(unsigned c=0;c<2;++c){const auto v=out[c][i];out[c][i]=pad[c][pad_pos];pad[c][pad_pos]=v;}
                pad_pos=(pad_pos+1)%pad_delay;
            }
        }
        Prepared(const Definition& d,const std::uint8_t* ports,std::size_t count)
            :definition(&d),engine(d.mappings,d.mapping_count,ports,count){}
    };
public:
    static constexpr unsigned kLatency=32;
    // Control thread only. Caller validates provenance using FactoryPackageProvider.
    // Stage at current host rate; the wrapper must coordinate sample-rate changes
    // while processing is stopped. All package/checkpoint work happens here.
    StageResult stage(const ValidatedEffectPackage& package,double host_rate,
                      InputPolicy policy=InputPolicy::FactoryInput) {
        if(!mailbox_.can_stage())return StageResult::Busy;
        const auto& d=package.descriptor;
        const auto* def=find(d.slot);
        if(!def||!validate(*def)||d.factory_variation!=1||
           !std::isfinite(host_rate)||host_rate<8000.0||host_rate>192000.0||
           d.routing.input_port>3||d.routing.output_port>3||
           d.routing.input_port==d.routing.output_port)
            return StageResult::InvalidPackage;
        std::array<std::uint8_t,4> ports{};
        std::size_t count=0;
        const bool hall=d.slot==1;
        const auto route = policy == InputPolicy::EffectDefault ? insert_route(d.slot) :
            (policy == InputPolicy::FactoryInput ? InsertRoute::PackageSingle : InsertRoute::LegacySplit);
        if(hall||route==InsertRoute::PackageSingle)ports[count++]=d.routing.input_port;
        else if(route==InsertRoute::Bus1Verified) {
            // Primary processing path measured in original OS; ROM07/08 all variations, others VAR1.
            // Reject incompatible packages rather than writing to an output lane.
            if(d.routing.output_port!=kMainOutputSerial ||
               (d.routing.host_serial_mode & (1u<<(kBus1Serial+2))))
                return StageResult::InvalidPackage;
            ports[count++]=kBus1Serial;
        } else {
            // Explicit compatibility option, not proof of original bus topology.
            for(std::uint8_t p=0;p<4;++p)
                if(p!=d.routing.output_port&&!(d.routing.host_serial_mode&(1u<<(p+2))))
                    ports[count++]=p;
            if(!count||std::find(ports.begin(),ports.begin()+count,d.routing.input_port)==ports.begin()+count)
                return StageResult::InvalidPackage;
        }
        try {
            auto next=std::make_unique<Prepared>(*def,ports.data(),count);
            if(!std::isfinite(d.factory_reference_rate_hz)||d.factory_reference_rate_hz<8000.0)return StageResult::InvalidPackage;
            const double engine_rate=hall?48000.0:d.factory_reference_rate_hz;
            const auto latency=std::ceil(host_rate/engine_rate)+1.0;
            if(latency>kLatency)return StageResult::InvalidPackage;
            next->pad_delay=kLatency-static_cast<unsigned>(latency);
            if(policy==InputPolicy::EffectDefault && !hall) next->engine.enableProductionRouting();
            if(!(hall?next->engine.prepareHallCompatibility(package,host_rate):
                      next->engine.prepare(package,host_rate)))return StageResult::PrepareFailed;
            if(policy!=InputPolicy::EffectDefault)
                for(std::size_t i=0;i<count;++i)
                    if(!next->engine.setInputBusLevel(i,100/int(count)))return StageResult::PrepareFailed;
            return mailbox_.stage(std::move(next))?StageResult::Queued:StageResult::Busy;
        } catch(...) {return StageResult::PrepareFailed;}
    }
    // Control thread: reclaim the old engine after the audio thread has switched.
    bool collect_retired() noexcept {return mailbox_.collect();}
    bool can_stage() const noexcept {return mailbox_.can_stage();}
    unsigned active_slot() const noexcept {return active_slot_.load(std::memory_order_acquire);}
    // Audio thread only; a stale-slot edit is rejected, never reinterpreted.
    bool set_parameter(EffectSlot slot,std::string_view id,int value) noexcept {
        auto* a=mailbox_.active();
        if(!a||a->definition->slot!=slot||!a->definition->find(id))return false;
        return a->engine.setParameter(id,value);
    }
    bool set_raw_parameter(EffectSlot slot,std::string_view id,int raw) noexcept {
        auto* a=mailbox_.active();
        return a&&a->definition->slot==slot&&a->engine.setRawParameter(id,raw);
    }
    // Recall verified raw aliases where available, otherwise mapped display
    // targets. This does not restore unobserved hidden factory DSP state.
    bool recall_variation(EffectSlot slot,std::size_t variation) noexcept {
        auto* a=mailbox_.active();
        if(!a||a->definition->slot!=slot||variation>=a->definition->variation_count)return false;
        for(std::size_t i=0;i<a->definition->mapping_count;++i){
            int v=0, raw=0;
            const auto& m=a->definition->mappings[i];
            if(!a->definition->default_value(variation,i,v))return false;
            if(m.original_raw_domain && factory_raw_variations::lookup(slot,variation,m.id,raw)){
                if(!original_parameter::valid_raw(raw,m.minimum<0) ||
                   original_parameter::display(raw)!=v)return false;
            }
        }
        for(std::size_t i=0;i<a->definition->mapping_count;++i){
            int v=0,raw=0;a->definition->default_value(variation,i,v);
            const auto& m=a->definition->mappings[i];
            if(m.original_raw_domain && factory_raw_variations::lookup(slot,variation,m.id,raw)){
                if(!a->engine.setRawParameter(m.id,raw))return false;
            }else if(!a->engine.setParameter(m.id,v))return false;
        }
        return true;
    }
    // Audio thread only. Logical bus numbering survives package route changes.
    bool set_send(EffectSlot slot,unsigned bus,int percent) noexcept {
        auto* a=mailbox_.active();
        return a&&a->definition->slot==slot&&a->engine.setProductionSend(bus,percent);
    }
    void set_mix(float percent) noexcept {
        if(!std::isfinite(percent))return;
        mix_=std::clamp(percent,0.f,100.f);
        // Host insert mix is applied once, after the complete factory output.
    }
    void set_bypass(bool enabled) noexcept { bypass_target_=enabled?1.f:0.f; }
    // Audio thread only. Short fade-out/fade-in; old DSP memory is not reused.
    // Align every selected path to the fixed reported host latency.
    void process(const float* const* in,float* const* out,std::size_t frames) noexcept {
        process(in,out,frames,[](EffectSlot) noexcept {});
    }
    template<class OnActivate>
    void process(const float* const* in,float* const* out,std::size_t frames,OnActivate&& on_activate) noexcept {
        if(!out||!out[0]||!out[1])return;
        std::size_t pos=0;
        while(pos<frames){
            if(!remaining_&&fade_==Fade::Out){activate();on_activate(static_cast<EffectSlot>(active_slot()));}
            if(!remaining_&&fade_==Fade::In)fade_=Fade::Steady;
            if(fade_==Fade::Steady&&mailbox_.ready()){
                // Fade the currently audible path, including initial dry fallback.
                fade_=Fade::Out;remaining_=kFadeFrames;
            }
            const auto n=fade_==Fade::Steady?frames-pos:std::min(frames-pos,remaining_);
            const float* x[2]{in&&in[0]?in[0]+pos:nullptr,in&&in[1]?in[1]+pos:nullptr};
            float* y[2]{out[0]+pos,out[1]+pos};
            // Capture input before processing, including in-place host buffers.
            // Bound temporary storage to the fixed latency, with no allocations.
            for(std::size_t offset=0;offset<n;){
                const auto chunk=std::min<std::size_t>(kLatency,n-offset);
                std::array<std::array<float,kLatency>,2> delayed{};
                for(std::size_t i=0;i<chunk;++i){
                    for(unsigned c=0;c<2;++c){
                        const float v=x[c]?x[c][offset+i]:0.f;
                        delayed[c][i]=dry_[c][dry_pos_];
                        dry_[c][dry_pos_]=std::isfinite(v)?v:0.f;
                    }
                    dry_pos_=(dry_pos_+1)%kLatency;
                }
                const float* cx[2]{x[0]?x[0]+offset:nullptr,x[1]?x[1]+offset:nullptr};
                float* cy[2]{y[0]+offset,y[1]+offset};
                if(auto* a=mailbox_.active()){a->engine.process(cx,cy,chunk);a->align(cy,chunk);}
                else for(std::size_t i=0;i<chunk;++i)
                    for(unsigned c=0;c<2;++c)cy[c][i]=delayed[c][i];
                for(std::size_t i=0;i<chunk;++i){
                    if(bypass_amount_<bypass_target_)bypass_amount_=std::min(bypass_target_,bypass_amount_+1.f/64.f);
                    else if(bypass_amount_>bypass_target_)bypass_amount_=std::max(bypass_target_,bypass_amount_-1.f/64.f);
                    const auto j=offset+i;
                    const float gain=fade_==Fade::Steady?1.f:fade_==Fade::Out?
                        float(remaining_-j-1)/kFadeFrames:float(kFadeFrames-(remaining_-j-1))/kFadeFrames;
                    for(unsigned c=0;c<2;++c){
                        const float blend=mix_*.01f;
                        const float processed=cy[c][i];
                        const float wet=(blend==1.f?processed:blend==0.f?delayed[c][i]:processed*blend+delayed[c][i]*(1.f-blend))*gain;
                        cy[c][i]=bypass_amount_==1.f?delayed[c][i]:
                            wet*(1.f-bypass_amount_)+delayed[c][i]*bypass_amount_;
                    }
                }
                offset+=chunk;
            }
            if(fade_!=Fade::Steady)remaining_-=n;
            pos+=n;
        }
    }
private:

    enum class Fade {Steady,Out,In};
    static constexpr std::size_t kFadeFrames=64;
    void activate() noexcept {
        if(mailbox_.activate()){
            auto* a=mailbox_.active();
            a->engine.setMix(100.f);
            active_slot_.store(a->definition->slot,std::memory_order_release);
        }
        fade_=Fade::In;remaining_=kFadeFrames;
    }
    SwitchMailbox<Prepared> mailbox_;
    std::atomic<unsigned> active_slot_{0};
    Fade fade_=Fade::Steady;
    std::size_t remaining_=0;
    float mix_=100.f;
    float bypass_target_=0.f,bypass_amount_=0.f;
    std::array<std::array<float,kLatency>,2> dry_{};
    std::size_t dry_pos_=0;
};
} // namespace trollfx::es5510::fx_unit

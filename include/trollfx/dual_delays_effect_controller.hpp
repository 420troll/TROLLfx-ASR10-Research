// Host-independent ROM04 V0.7 parity candidate.
// Preserves original internal Mix, route, write order and 256-frame chunks.
#pragma once
#include "trollfx/effect_controller.hpp"
#include "trollfx/rom04_v07_mappings.hpp"
#include <atomic>
#include <cmath>
#include <utility>
namespace trollfx::es5510 {
class DualDelaysEffectController final : public EffectController {
    FactoryRuntime runtime_;
    std::array<std::atomic<int>,4> targets_{};
    std::array<int,4> observed_{{-1,-1,-1,-1}};
    std::atomic<bool> bypass_{false};
    double rate_=44100.;
    bool ready_=false;
    bool startup_=true;
    static bool valid(const ValidatedEffectPackage& p,double rate) noexcept {
        return p.descriptor.slot==4 && p.descriptor.routing.output_port==1 &&
               p.descriptor.factory_variation==1 &&
               std::isfinite(rate) && rate>=8000. && rate<=192000.;
    }
    void initialize(double rate) noexcept {
        rate_=rate; observed_.fill(-1); startup_=true;
    }
    void apply() noexcept {
        const auto status=runtime_.getRealtimeStatus();
        if(!status.initialization_schedule_complete) return;
        for(std::size_t i=0;i<targets_.size();++i) {
            const int v=targets_[i].load(std::memory_order_relaxed);
            if(!startup_ && observed_[i]==v) continue;
            const auto raw=i<2?rom04_v07::delay(v):
                i==2?rom04_v07::feedback(v):rom04_v07::mix(v);
            if(runtime_.setRegister(rom04_v07::registers[i],raw,status.processed_dsp_frames))
                observed_[i]=v;
        }
        startup_=false;
    }
public:
    DualDelaysEffectController() {
        for(std::size_t i=0;i<targets_.size();++i)
            targets_[i].store(rom04_v07::defaults[i],std::memory_order_relaxed);
    }
    bool prepare(const ValidatedEffectPackage& p,double rate) override {
        ready_=false;
        if(!valid(p,rate)) return false;
        auto insert=p; insert.descriptor.routing.input_port=0;
        ready_=runtime_.loadEffect(insert,RateMode::FactoryReference);
        initialize(rate); return ready_;
    }
    bool prepare(const ValidatedEffectPackage& p,
                 std::shared_ptr<const es5510_capture::State> checkpoint,double rate) override {
        ready_=false;
        if(!valid(p,rate)) return false;
        auto insert=p; insert.descriptor.routing.input_port=0;
        ready_=runtime_.loadEffect(insert,std::move(checkpoint),RateMode::FactoryReference);
        initialize(rate); return ready_;
    }
    bool setParameter(std::string_view id,std::int32_t value) noexcept override {
        if(id=="bypass") {
            if(value!=0 && value!=1) return false;
            bypass_.store(value!=0,std::memory_order_relaxed); return true;
        }
        constexpr std::array<std::string_view,4> ids{{"delay_time_l","delay_time_r","feedback","mix"}};
        for(std::size_t i=0;i<ids.size();++i) {
            if(id!=ids[i]) continue;
            if(value<0 || value>rom04_v07::maxima[i]) return false;
            targets_[i].store(value,std::memory_order_relaxed); return true;
        }
        return false;
    }
    // Host convenience percent maps to the original integer 0..99 DSP Mix.
    // Wrappers must not add a second wet/dry crossfade.
    void setMix(float wet_percent) noexcept override {
        if(std::isfinite(wet_percent))
            targets_[3].store(static_cast<int>(std::lround(std::clamp(wet_percent,0.f,100.f)*0.99f)),
                             std::memory_order_relaxed);
    }
    bool reset() noexcept override {
        ready_=ready_ && runtime_.reset();
        initialize(rate_); return ready_;
    }
    void process(const float* const* inputs,float* const* outputs,std::size_t frames) noexcept override {
        if(!outputs || !outputs[0] || !outputs[1]) return;
        if(ready_) apply();
        const bool bypass=bypass_.load(std::memory_order_relaxed);
        const float* left=inputs?inputs[0]:nullptr;
        const float* right=inputs && inputs[1]?inputs[1]:left;
        std::array<float,512> in{},out{};
        for(std::size_t base=0;base<frames;) {
            const auto n=std::min<std::size_t>(256,frames-base);
            for(std::size_t i=0;i<n;++i) {
                in[2*i]=left?left[base+i]:0.f;
                in[2*i+1]=right?right[base+i]:0.f;
            }
            const bool processed=ready_ && runtime_.processStereo(in.data(),out.data(),n,rate_);
            for(std::size_t i=0;i<n;++i) {
                // Explicit bypass stays dry. Failure without bypass is silent,
                // unlike V0.7's implicit dry fallback.
                outputs[0][base+i]=bypass?in[2*i]:(processed?out[2*i]:0.f);
                outputs[1][base+i]=bypass?in[2*i+1]:(processed?out[2*i+1]:0.f);
            }
            base+=n;
        }
    }
    RuntimeRealtimeStatus getRealtimeStatus() const noexcept override {
        return runtime_.getRealtimeStatus();
    }
};
}

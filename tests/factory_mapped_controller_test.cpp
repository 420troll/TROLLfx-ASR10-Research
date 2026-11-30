#include "FactoryPackageProvider.h"
#include "FactoryMappedParameters.hpp"
#include "trollfx/factory_program_controller.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

FactoryPackageProvider make_factory_provider();
int main() try {
    auto provider=make_factory_provider();
    if(!provider.package()) throw std::runtime_error("validated package unavailable");
    trollfx::es5510::FactoryProgramController controller(
        generated_factory_mapping::kMappings.data(),generated_factory_mapping::kMappings.size());
    if(!controller.prepare(*provider.package(),48000.0)) throw std::runtime_error("controller prepare failed");
    controller.setMix(100.0f);
    constexpr std::size_t n=256;
    std::array<float,n> il{},ir{},ol{},orr{};
    const float* inputs[2]={il.data(),ir.data()}; float* outputs[2]={ol.data(),orr.data()};
    std::uint32_t rng=0x5510u;
    auto pump=[&](){
        for(std::size_t i=0;i<n;++i){rng=1664525u*rng+1013904223u; const float x=(float((rng>>8)&65535u)/32768.f-1.f)*0.3f; il[i]=x;ir[i]=-x*0.73f;}
        controller.process(inputs,outputs,n);
    };
    for(int i=0;i<32;++i)pump();
    const auto maximum=generated_factory_mapping::kMappings[0].maximum;
    if(!controller.setParameter(generated_factory_mapping::kMappings[0].id,maximum)) throw std::runtime_error("mapped setter rejected maximum");
    for(int i=0;i<256;++i)pump();
    auto status=controller.getRealtimeStatus();
    if(status.parameter_write_generation==0||status.parameter_write_applied_generation!=status.parameter_write_generation||status.parameter_writes_pending!=0)
        throw std::runtime_error("mapped ordered write group did not reach applied generation");
    const auto& mapping=generated_factory_mapping::kMappings[0];
    const std::array<std::int32_t,4> edit_sequence{{mapping.minimum,
        mapping.minimum+(mapping.maximum-mapping.minimum)/2,mapping.maximum,mapping.minimum}};
    for(const auto value:edit_sequence){
        const auto previous_generation=status.parameter_write_generation;
        if(!controller.setParameter(mapping.id,value))throw std::runtime_error("repeated mapped edit rejected");
        for(int i=0;i<256;++i)pump();
        status=controller.getRealtimeStatus();
        if(status.parameter_write_generation<=previous_generation||
           status.parameter_write_applied_generation!=status.parameter_write_generation||
           status.parameter_writes_pending!=0)
            throw std::runtime_error("repeated mapped edit did not apply without reset");
    }
    for(float x:ol)if(!std::isfinite(x))throw std::runtime_error("nonfinite output");
    if(status.processed_dsp_frames==0)throw std::runtime_error("DSP frame clock did not advance");
    if(!controller.reset())throw std::runtime_error("controller reset failed");
    for(int i=0;i<256;++i)pump();
    status=controller.getRealtimeStatus();
    if(status.parameter_write_generation==0||status.parameter_write_applied_generation!=status.parameter_write_generation||status.parameter_writes_pending!=0)
        throw std::runtime_error("non-default mapped value was not restored after reset gen="+
            std::to_string(status.parameter_write_generation)+" applied="+
            std::to_string(status.parameter_write_applied_generation)+" pending="+
            std::to_string(status.parameter_writes_pending)+" frames="+
            std::to_string(status.processed_dsp_frames));
    std::printf("MAPPED_CONTROLLER_PASS slot=%u generation=%llu applied=%llu pending=%u frames=%llu repeated_edits=PASS reset_restore=PASS\n",
        unsigned(provider.package()->descriptor.slot),static_cast<unsigned long long>(status.parameter_write_generation),
        static_cast<unsigned long long>(status.parameter_write_applied_generation),status.parameter_writes_pending,
        static_cast<unsigned long long>(status.processed_dsp_frames));
    return 0;
} catch(const std::exception& e) {std::fprintf(stderr,"MAPPED_CONTROLLER_FAIL %s\n",e.what());return 1;}

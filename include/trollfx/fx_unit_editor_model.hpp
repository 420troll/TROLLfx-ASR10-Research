// SPDX-License-Identifier: GPL-3.0-only
// Host-independent editor layout and stable pilot parameter IDs.
#pragma once
#include "trollfx/fx_unit_registry.hpp"
#include "trollfx/fx_unit_routing.hpp"
#include "trollfx/original_decay_display.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
namespace trollfx::es5510::fx_unit::editor {
inline constexpr EffectSlot kSlotsRaw[] = {
#define TROLLFX_COLLECTION_SLOT(slot,name) static_cast<EffectSlot>(slot),
#include "trollfx/fx_unit_collection_slots.inc"
#undef TROLLFX_COLLECTION_SLOT
};
inline constexpr auto kSlots=[]() constexpr {
    std::array<EffectSlot,sizeof(kSlotsRaw)/sizeof(kSlotsRaw[0])> slots{};
    for(unsigned i=0;i<slots.size();++i)slots[i]=kSlotsRaw[i];
    return slots;
}();
static_assert(kSlots.size()==50);
inline constexpr unsigned kWidth=800,kHeight=560,kColumns=4,kRows=3,kPageSize=kColumns*kRows;
inline constexpr unsigned kSelect=0,kMix=1,kBypass=2,kActive=3,kLoad=4;
// The current catalog marks every factory variation family provisional or
// unresolved. Enable a slot only after full factory-state verification.
constexpr bool factory_variations_verified(EffectSlot) noexcept {return false;}
// ROM07's four complete LCD rows are observed; hidden DSP state is not.
// Captured mapped settings are available; these are not complete hidden factory states.
constexpr bool display_presets_available(EffectSlot slot) noexcept {return slot!=2 && slot>=1 && slot<=50;}
constexpr unsigned variation_id(EffectSlot slot) noexcept{return 1000+64*slot;}
constexpr unsigned control_id(EffectSlot slot,unsigned index) noexcept{return variation_id(slot)+1+index;}
constexpr unsigned send_id(EffectSlot slot,unsigned bus) noexcept {return variation_id(slot)+40+bus;}
constexpr bool bus_enabled(EffectSlot slot,unsigned bus) noexcept {
    if(bus>=3)return false;
    const auto route=insert_route(slot);
    if(route==InsertRoute::DualDelay)return bus<2;
    return route==InsertRoute::ThreeBus || (route==InsertRoute::Bus1Verified?bus==0:bus==1);
}
inline std::string_view bus_description(EffectSlot slot,unsigned bus) noexcept {
    if(!bus_enabled(slot,bus))return "Not used in this version";
    if(slot==1)return "Hall reverb input";
    if(slot==4||slot==5)return bus==0?"Long stereo delay":"Secondary stereo delay";
    if(slot==44||slot==47)return "Capture input (key unverified)";
    if(slot>=6&&slot<=9){
        if(bus==1)return "Reverb path";
        if(bus==2)return "Dry signal";
        constexpr std::string_view paths[]{"Chorus path","Phaser path","Flanger path","Rotary path"};
        return paths[slot-6];
    }
    if(slot==10)return bus==0?"Chorus + reverb":bus==1?"Reverb path":"Delay path";
    if(slot==25)return "Multitap mix input";
    if(slot==39&&bus==2)return "Dry signal";
    // Do not claim a dry path or serial chain without isolated evidence.
    return "Factory mix input";
}
// UI-only metadata: never change registration order or DSP IDs.
inline std::string display_label(EffectSlot slot,const FactoryMappedParameter& m) {
    const auto id=m.id;
    if(id=="lf_decay"||id=="low_freq_decay")return "Low Frequency Decay";
    if(id=="hf_damping"||id=="hi_freq_damping")return "High Frequency Damping";
    if(id=="hf_bandwidth")return "High Frequency Bandwidth";
    if(id=="detune_amt"||id=="reverb_detune_amount")return "Detune Amount";
    if(id=="detune_rate"||id=="reverb_detune_rate")return "Detune Rate";
    if(id=="diffusion")return "Diffusion";
    if(id=="early_level")return "Early Reflection Level";
    if(slot==7||slot==8){
        const std::string prefix=slot==7?"Phaser ":"Flanger ";
        if(id=="center")return prefix+"Center";
        if(id=="phase_rate"||id=="flange_rate")return prefix+"Rate";
        if(id=="width")return prefix+"Width";
        if(id=="feedback")return prefix+"Feedback";
        if(id=="depth")return prefix+"Depth";
    }
    if(slot==4||slot==5){
        if(id=="bus1")return "Bus 1 Delay Mix";
        if(id=="feedback")return "Bus 1 Feedback";
        if(id=="delay_l")return "Bus 1 Delay Time Left";
        if(id=="delay_r")return "Bus 1 Delay Time Right";
        if(id=="bus2")return "Bus 2 Delay Mix";
        if(id=="feedback2")return "Bus 2 Feedback";
        if(id=="delay2_l")return "Bus 2 Delay Time Left";
        if(id=="delay2_r")return "Bus 2 Delay Time Right";
    }
    if(id=="bus1"||id=="bus1_mix")return "Bus 1 Mix";
    if(id=="bus2"||id=="bus2_mix")return "Bus 2 Mix";
    if(id=="bus3"||id=="bus3_mix")return "Bus 3 Mix";
    if(id=="lf")return "Low Frequency Decay";
    if(id=="hf_damp"||id=="damp")return "High Frequency Damping";
    if(id=="predelay")return "Pre-Delay";
    if(id=="delay_l"||id=="dly_time_l"||id=="ddl_time_l_ms")return "Delay Time Left";
    if(id=="delay_r"||id=="dly_time_r"||id=="ddl_time_r_ms")return "Delay Time Right";
    if(id=="dist_in")return "Distortion Input Gain";
    if(id=="dist_out")return "Distortion Output Gain";
    if(id=="comp")return "Compressor Threshold";
    if(id=="phase_fb")return "Phaser Feedback";
    if(id=="det_amt")return "Detune Amount";
    if(id=="det_rate")return "Detune Rate";
    // Expand stable semantic IDs without guessing display units.
    std::string out;
    bool first=true;
    for(char c:id){
        if(c=='_'){out+=' ';first=true;continue;}
        if(first&&c>='a'&&c<='z')c=char(c-'a'+'A');
        out+=c;first=false;
    }
    return out;
}
constexpr unsigned display_index(const Definition& d,unsigned position) noexcept {
    // Put the entire modulation group first, followed by reverb and routing.
    if((d.slot==7&&d.mapping_count==15)||(d.slot==8&&d.mapping_count==15)){
        const unsigned modulation=unsigned(d.mapping_count)-10;
        if(position<modulation)return 10+position;
        if(position<modulation+8)return 2+position-modulation;
        return position-modulation-8;
    }
    return position;
}
constexpr unsigned page_count(const Definition& d) noexcept{return unsigned((d.mapping_count+kPageSize-1)/kPageSize);}
inline int discrete(double n,unsigned count) noexcept {
    if(!std::isfinite(n)||count<2)return 0;
    return int(std::llround(std::clamp(n,0.0,1.0)*double(count-1)));
}
inline int native_value(const FactoryMappedParameter& m,double n) noexcept {
    return int(std::llround(m.minimum+std::clamp(n,0.0,1.0)*double(m.maximum-m.minimum)));
}
inline double normalized(const FactoryMappedParameter& m,int value) noexcept {
    return m.maximum==m.minimum?0.0:double(std::clamp(value,m.minimum,m.maximum)-m.minimum)/double(m.maximum-m.minimum);
}
// Original discrete choices, shared with the DSP mapping. Do not make up
// intermediate guitar cutoff settings. Native Hz values remain in state.
inline bool guitar_cutoff(EffectSlot slot,const FactoryMappedParameter& m) noexcept {
    return (slot==28||slot==29||slot==30)&&m.id=="lowpass";
}
inline int native_value(EffectSlot slot,const FactoryMappedParameter& m,double n) noexcept {
    if(m.id=="decay")if(const auto* t=original_decay::table(slot))return (*t)[discrete(n,128)];
    if(guitar_cutoff(slot,m))
        return filter_revision::kGuitarCutoffHz[discrete(n,filter_revision::kGuitarCutoffHz.size())];
    return native_value(m,n);
}
inline double normalized(EffectSlot slot,const FactoryMappedParameter& m,int value) noexcept {
    if(m.id=="decay")if(const auto* t=original_decay::table(slot))return double(original_decay::nearest(*t,value))/127.0;
    if(guitar_cutoff(slot,m)){
        const auto& hz=filter_revision::kGuitarCutoffHz;
        std::size_t best=0;
        for(std::size_t i=1;i<hz.size();++i)
            if(std::abs(value-hz[i])<std::abs(value-hz[best]))best=i;
        return double(best)/double(hz.size()-1);
    }
    return normalized(m,value);
}
// Shared stepped UI policy for keyboard/wheel and future Force frontend.
inline double step_normalized(EffectSlot slot,const FactoryMappedParameter& m,double n,int direction) noexcept {
    if(!direction)return std::clamp(n,0.0,1.0);
    const int step=direction>0?1:-1;
    if(m.id=="decay"&&original_decay::table(slot))
        return double(std::clamp(discrete(n,128)+step,0,127))/127.0;
    if(guitar_cutoff(slot,m)){
        const auto count=filter_revision::kGuitarCutoffHz.size();
        return double(std::clamp(discrete(n,count)+step,0,int(count)-1))/double(count-1);
    }
    return normalized(slot,m,native_value(slot,m,n)+step);
}
struct Page {
    const Definition* definition=nullptr;
    unsigned page=0;
    constexpr unsigned count()const noexcept {
        if(!definition||page>=page_count(*definition))return 0;
        const auto remaining=definition->mapping_count-page*kPageSize;
        return unsigned(remaining<kPageSize?remaining:kPageSize);
    }
    constexpr const FactoryMappedParameter* control(unsigned local)const noexcept {
        return local<count()?definition->mappings+display_index(*definition,page*kPageSize+local):nullptr;
    }
    constexpr unsigned id(unsigned local)const noexcept {
        return control(local)?control_id(definition->slot,display_index(*definition,page*kPageSize+local)):0;
    }
};
}

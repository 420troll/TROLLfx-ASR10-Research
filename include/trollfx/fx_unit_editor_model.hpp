// SPDX-License-Identifier: GPL-3.0-only
// Host-independent editor layout and stable pilot parameter IDs.
#pragma once
#include "trollfx/fx_unit_registry.hpp"
#include <algorithm>
#include <array>
#include <cmath>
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
inline constexpr unsigned kWidth=800,kHeight=480,kColumns=4,kRows=3,kPageSize=kColumns*kRows;
inline constexpr unsigned kSelect=0,kMix=1,kBypass=2,kActive=3,kLoad=4;
constexpr unsigned variation_id(EffectSlot slot) noexcept{return 1000+64*slot;}
constexpr unsigned control_id(EffectSlot slot,unsigned index) noexcept{return variation_id(slot)+1+index;}
constexpr unsigned page_count(const Definition& d) noexcept{return unsigned((d.mapping_count+kPageSize-1)/kPageSize);}
inline int discrete(double n,unsigned count) noexcept {
    if(!std::isfinite(n)||count<2)return 0;
    return int(std::llround(std::clamp(n,0.0,1.0)*double(count-1)));
}
inline int native_value(const FactoryMappedParameter& m,double n) noexcept {
    return int(std::llround(m.minimum+std::clamp(n,0.0,1.0)*double(m.maximum-m.minimum)));
}
inline double normalized(const FactoryMappedParameter& m,int value) noexcept {
    return double(std::clamp(value,m.minimum,m.maximum)-m.minimum)/double(m.maximum-m.minimum);
}
// Original discrete choices, shared with the DSP mapping. Do not make up
// intermediate guitar cutoff settings. Native Hz values remain in state.
inline bool guitar_cutoff(EffectSlot slot,const FactoryMappedParameter& m) noexcept {
    return (slot==28||slot==29||slot==30)&&m.id=="lowpass";
}
inline int native_value(EffectSlot slot,const FactoryMappedParameter& m,double n) noexcept {
    if(guitar_cutoff(slot,m))
        return filter_revision::kGuitarCutoffHz[discrete(n,filter_revision::kGuitarCutoffHz.size())];
    return native_value(m,n);
}
inline double normalized(EffectSlot slot,const FactoryMappedParameter& m,int value) noexcept {
    if(guitar_cutoff(slot,m)){
        const auto& hz=filter_revision::kGuitarCutoffHz;
        std::size_t best=0;
        for(std::size_t i=1;i<hz.size();++i)
            if(std::abs(value-hz[i])<std::abs(value-hz[best]))best=i;
        return double(best)/double(hz.size()-1);
    }
    return normalized(m,value);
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
        return local<count()?definition->mappings+page*kPageSize+local:nullptr;
    }
    constexpr unsigned id(unsigned local)const noexcept {
        return control(local)?control_id(definition->slot,page*kPageSize+local):0;
    }
};
}

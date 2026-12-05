#pragma once
#include "trollfx/factory_raw_variations.hpp"
#include "trollfx/original_parameter_conversion.hpp"
#include "trollfx/fx_unit_registry.hpp"
namespace trollfx::es5510::fx_unit {
inline constexpr int presetRaw(EffectSlot slot,unsigned variation,const FactoryMappedParameter& m,int value) noexcept {
    if(!m.original_raw_domain)return INT32_MIN;
    int raw=0;
    if(factory_raw_variations::lookup(slot,variation,m.id,raw)&&
       original_parameter::valid_raw(raw,m.minimum<0)&&original_parameter::display(raw)==value)return raw;
    if(variation==0&&original_parameter::valid_raw(m.factory_raw,m.minimum<0)&&
       original_parameter::display(m.factory_raw)==value)return m.factory_raw;
    return original_parameter::assign_display(0,value,m.minimum<0);
}
inline constexpr bool valid_bank_raw(const FactoryMappedParameter& m,int value,int raw) noexcept {
    return m.original_raw_domain?original_parameter::valid_raw(raw,m.minimum<0)&&original_parameter::display(raw)==value:raw==INT32_MIN;
}
}

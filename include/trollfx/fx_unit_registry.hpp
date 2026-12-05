// SPDX-License-Identifier: GPL-3.0-only
// Unified collection registry: references the existing immutable native mappings.
// Source baseline 5f851f5. Original coefficient fidelity is not asserted here.
#pragma once
#include "trollfx/pc_batch01_handlers.hpp"
#include "trollfx/pc_batch02_handlers.hpp"
#include "trollfx/pc_batch03_handlers.hpp"
#include "trollfx/pc_batch04_handlers.hpp"
#include "trollfx/pc_batch05_handlers.hpp"
#include "trollfx/pc_batch06_handlers.hpp"
#include "trollfx/rom07_factory_mapped_handlers.hpp"
#include "trollfx/rom08_factory_mapped_handlers.hpp"
#include "trollfx/rom35_factory_mapped_handlers.hpp"
#include "trollfx/rom42_factory_mapped_handlers.hpp"
#include "trollfx/rom10_factory_mapped_handlers.hpp"
#include "trollfx/rom10_decay_feedback_preview.hpp"
#include "trollfx/rom10_variation_modulation.hpp"
#include <array>
#include <cstddef>
#include <string_view>
namespace trollfx::es5510::fx_unit {
namespace rom10_adapter {
// Existing desktop ROM10 mapping order and variation rows, kept together.
inline constexpr std::array<FactoryMappedParameter,15> kMappings{{
    {"hi_freq_damping", "R HF Damp", "", 0, 99, 1, nullptr, 0,
        &trollfx::es5510::rom10::encode_hi_freq_damping},
    {"reverb_detune_rate", "R Det Rate", "", 0, 99, 36, nullptr, 0,
        &trollfx::es5510::rom10::encode_reverb_detune_rate},
    {"reverb_detune_amount", "R Det Amt", "", 0, 99, 12, nullptr, 0,
        &trollfx::es5510::rom10::encode_reverb_detune_amount},
    {"chorus_rate", "C Rate", "", 0, 99, 10, nullptr, 0,
        &trollfx::es5510::rom10::encode_chorus_rate},
    {"chorus_amount", "C Amt", "", 0, 99, 28, nullptr, 0,
        &trollfx::es5510::rom10::encode_chorus_amount},
    {"bus1_rev_after_chor", "B1 R Mix", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_bus1_reverb_after_chorus},
    {"bus2_reverb_mix", "B2 R Mix", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_bus2_reverb_mix},
    {"bus3_ddl_mix", "B3 D Mix", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_bus3_ddl_mix},
    {"chorus_mix", "C Mix", "", 0, 99, 50, nullptr, 0,
        &trollfx::es5510::rom10::encode_chorus_mix},
    {"ddl_time_l_ms", "D Time L", "ms", 0, 1500, 100, nullptr, 0,
        &trollfx::es5510::rom10::encode_ddl_time_l},
    {"ddl_time_r_ms", "D Time R", "ms", 0, 1500, 200, nullptr, 0,
        &trollfx::es5510::rom10::encode_ddl_time_r},
    {"chorus_feedback", "C FB", "", -99, 99, 0, nullptr, 0,
        nullptr, &trollfx::es5510::rom10::encode_chorus_feedback_transition},
    {"reverb_decay_time", "R Decay", "", 0, 99, 24, nullptr, 0,
        nullptr, nullptr, &trollfx::es5510::rom10::encode_decay_pair, "low_freq_decay"},
    {"low_freq_decay", "R LF Decay", "", -99, 99, 5, nullptr, 0,
        nullptr, nullptr, &trollfx::es5510::rom10::encode_lf_pair, "reverb_decay_time"},
    {"ddl_feedback", "D FB", "", 0, 99, 25, nullptr, 0,
        &trollfx::es5510::rom10::encode_ddl_feedback_target},
}};
using rom10::kVariationNames;
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=rom10::kVariationDefaults.size())return 0;
    for(std::size_t i=0;i<kMappings.size();++i)
        if(kMappings[i].id==id)return rom10::kVariationDefaults[v][i];
    return 0;
}
}
namespace secondary_delay {
// Collection-only extension. Do not change the approved standalone mappings.
// Exact time handler operands: 5f87606; observed right-channel writes: df37f02.
// Original OS bounds, table B pointer and captured directional sweeps verified 467ff450.
using batch06::Write;
constexpr std::uint32_t time_word(int ms,unsigned rate,unsigned offset) noexcept {
    return ((static_cast<std::uint32_t>(ms)*rate+offset+1u)&0xffffu)<<8;
}
template<unsigned R,unsigned Rate,unsigned Offset>
inline bool time(int ms,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!batch06::domain(ms,w,cap,n,1,0,150))return false;
    w[0]={R,time_word(ms,Rate,Offset)};n=1;return true;
}
inline bool mix(int raw,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!batch06::domain(raw,w,cap,n,2,0,127))return false;
    const auto q=static_cast<unsigned>(raw);
    w[0]={0x7a,unsigned(rom10::kMixTableB[q])<<8};
    w[1]={0x7b,unsigned(rom10::kMixTableB[127-q])<<8};n=2;return true;
}
inline bool feedback(int raw,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!batch06::domain(raw,w,cap,n,1,0,127))return false;
    w[0]={0x07,batch06::neg24(static_cast<unsigned>(raw)*0x010101u)};n=1;return true;
}
template<unsigned Rate,unsigned Offset>
constexpr std::array<FactoryMappedParameter,8> extend(const std::array<FactoryMappedParameter,4>& primary) noexcept {
    return {{primary[0],primary[1],primary[2],primary[3],
        {"bus2","Bus 2 Delay Mix","",0,99,23,nullptr,0,&mix,nullptr,nullptr,{},true,30},
        {"feedback2","Bus 2 Feedback","",0,99,25,nullptr,0,&feedback,nullptr,nullptr,{},true,32},
        {"delay2_l","Bus 2 Delay Time Left","ms",0,150,50,nullptr,0,&time<0x0f,Rate,Offset>},
        {"delay2_r","Bus 2 Delay Time Right","ms",0,150,60,nullptr,0,&time<0x10,Rate,Offset>}
    }};
}
inline constexpr auto k04=extend<30,0xea61>(batch06::rom04::kMappings);
inline constexpr auto k05=extend<44,0xdf71>(batch06::rom05::kMappings);
template<unsigned Slot>
inline constexpr int defaults(std::size_t v,std::string_view id) noexcept {
    if(id=="bus2")return 23;
    if(id=="feedback2")return 25;
    if(id=="delay2_l")return 50;
    if(id=="delay2_r")return v==1?150:60;
    return Slot==4?batch06::rom04::variationDefault(v,id):batch06::rom05::variationDefault(v,id);
}
static_assert(time_word(50,30,0xea61)==0xf03e00 && time_word(51,30,0xea61)==0xf05c00);
static_assert(time_word(60,30,0xea61)==0xf16a00 && time_word(61,30,0xea61)==0xf18800);
static_assert(time_word(50,44,0xdf71)==0xe80a00 && time_word(51,44,0xdf71)==0xe83600);
static_assert(time_word(60,44,0xdf71)==0xe9c200 && time_word(61,44,0xdf71)==0xe9ee00);
static_assert(time_word(0,30,0xea61)==0xea6200 && time_word(150,30,0xea61)==0xfbf600);
static_assert(time_word(0,44,0xdf71)==0xdf7200 && time_word(150,44,0xdf71)==0xf93a00);
}
struct Definition {
    EffectSlot slot;
    std::string_view name;
    const FactoryMappedParameter* mappings;
    std::size_t mapping_count;
    const char* const* variation_names;
    std::size_t variation_count;
    int (*variation_default)(std::size_t,std::string_view) noexcept;
    constexpr const FactoryMappedParameter* find(std::string_view id) const noexcept {
        for(std::size_t i=0;i<mapping_count;++i)
            if(mappings[i].id==id)return mappings+i;
        return nullptr;
    }
    constexpr bool default_value(std::size_t variation,std::size_t index,int& value) const noexcept {
        if(variation>=variation_count||index>=mapping_count)return false;
        const auto& m=mappings[index];
        const int v=variation_default(variation,m.id);
        if(v<m.minimum||v>m.maximum)return false;
        value=v;return true;
    }
};
template<std::size_t N,std::size_t V>
constexpr Definition define(EffectSlot slot,std::string_view name,
    const std::array<FactoryMappedParameter,N>& mappings,
    const std::array<const char*,V>& names,
    int (*defaults)(std::size_t,std::string_view) noexcept) noexcept {
    return {slot,name,mappings.data(),N,names.data(),V,defaults};
}
inline constexpr std::array<Definition,50> kDefinitions{{
    define(1,"HALL REVERB",batch06::rom01::kMappings,batch06::rom01::kVariationNames,&batch06::rom01::variationDefault),
    define(2,"44KHZ REVERB",batch06::rom02::kMappings,batch06::rom02::kVariationNames,&batch06::rom02::variationDefault),
    define(3,"ROOM REVERB",batch06::rom03::kMappings,batch06::rom03::kVariationNames,&batch06::rom03::variationDefault),
    define(4,"DUAL DELAYS",secondary_delay::k04,batch06::rom04::kVariationNames,&secondary_delay::defaults<4>),
    define(5,"44KHZ DELAYS",secondary_delay::k05,batch06::rom05::kVariationNames,&secondary_delay::defaults<5>),
    define(6,"CHORUS+REVRB",batch01::rom06::kMappings,batch01::rom06::kVariationNames,&batch01::rom06::variationDefault),
    define(7,"PHASER+REVRB",rom07::kMappings,rom07::kVariationNames,&rom07::variationDefault),
    define(8,"FLANGER+REV",rom08::kMappings,rom08::kVariationNames,&rom08::variationDefault),
    define(9,"ROT.SPKR+REV",batch05::rom09::kMappings,batch05::rom09::kVariationNames,&batch05::rom09::variationDefault),
    define(10,"CHOR+REV+DDL",rom10_adapter::kMappings,rom10_adapter::kVariationNames,&rom10_adapter::variationDefault),
    define(11,"CMP+DIST+REV",batch06::rom11::kMappings,batch06::rom11::kVariationNames,&batch06::rom11::variationDefault),
    define(12,"DIST+CHO+REV",batch06::rom12::kMappings,batch06::rom12::kVariationNames,&batch06::rom12::variationDefault),
    define(13,"WAH+DIST+REV",batch06::rom13::kMappings,batch06::rom13::kVariationNames,&batch06::rom13::variationDefault),
    define(14,"SMALL ROOM",batch02::rom14::kMappings,batch02::rom14::kVariationNames,&batch02::rom14::variationDefault),
    define(15,"LARGE ROOM",batch02::rom15::kMappings,batch02::rom15::kVariationNames,&batch02::rom15::variationDefault),
    define(16,"HALL REVERB2",batch02::rom16::kMappings,batch02::rom16::kVariationNames,&batch02::rom16::variationDefault),
    define(17,"SMALL PLATE",batch06::rom17::kMappings,batch06::rom17::kVariationNames,&batch06::rom17::variationDefault),
    define(18,"LARGE PLATE",batch02::rom18::kMappings,batch02::rom18::kVariationNames,&batch02::rom18::variationDefault),
    define(19,"REVRSE REVRB",batch02::rom19::kMappings,batch02::rom19::kVariationNames,&batch02::rom19::variationDefault),
    define(20,"REVRSE REVB2",batch03::rom20::kMappings,batch03::rom20::kVariationNames,&batch03::rom20::variationDefault),
    define(21,"GATED REVERB",batch03::rom21::kMappings,batch03::rom21::kVariationNames,&batch03::rom21::variationDefault),
    define(22,"NLIN REVRB 1",batch03::rom22::kMappings,batch03::rom22::kVariationNames,&batch03::rom22::variationDefault),
    define(23,"NLIN REVRB 2",batch03::rom23::kMappings,batch03::rom23::kVariationNames,&batch03::rom23::variationDefault),
    define(24,"NLIN REVRB 3",batch03::rom24::kMappings,batch03::rom24::kVariationNames,&batch03::rom24::variationDefault),
    define(25,"MULTITAP DDL",batch01::rom25::kMappings,batch01::rom25::kVariationNames,&batch01::rom25::variationDefault),
    define(26,"EQ+DELAY LFO",batch05::rom26::kMappings,batch05::rom26::kVariationNames,&batch05::rom26::variationDefault),
    define(27,"VCF+DISTORT",batch06::rom27::kMappings,batch06::rom27::kVariationNames,&batch06::rom27::variationDefault),
    define(28,"GUITAR AMP1",batch04::rom28::kMappings,batch04::rom28::kVariationNames,&batch04::rom28::variationDefault),
    define(29,"GUITAR AMP2",batch04::rom29::kMappings,batch04::rom29::kVariationNames,&batch04::rom29::variationDefault),
    define(30,"GUITAR AMP3",batch04::rom30::kMappings,batch04::rom30::kVariationNames,&batch04::rom30::variationDefault),
    define(31,"SPKR CABINET",batch06::rom31::kMappings,batch06::rom31::kVariationNames,&batch06::rom31::variationDefault),
    define(32,"TUNABLE SPKR",batch06::rom32::kMappings,batch06::rom32::kVariationNames,&batch06::rom32::variationDefault),
    define(33,"EQ+CHOR+DDL",batch01::rom33::kMappings,batch01::rom33::kVariationNames,&batch01::rom33::variationDefault),
    define(34,"EQ+VIBR+DDL",batch01::rom34::kMappings,batch01::rom34::kVariationNames,&batch01::rom34::variationDefault),
    define(35,"EQ+FLNGR+DDL",rom35::kMappings,rom35::kVariationNames,&rom35::variationDefault),
    define(36,"EQ+TREM+DDL",batch01::rom36::kMappings,batch01::rom36::kVariationNames,&batch01::rom36::variationDefault),
    define(37,"PHASER+DDL",batch05::rom37::kMappings,batch05::rom37::kVariationNames,&batch05::rom37::variationDefault),
    define(38,"8-VOICE CHOR",batch05::rom38::kMappings,batch05::rom38::kVariationNames,&batch05::rom38::variationDefault),
    define(39,"PITCH SHIFT",batch05::rom39::kMappings,batch05::rom39::kVariationNames,&batch05::rom39::variationDefault),
    define(40,"PITCH+DDL",batch05::rom40::kMappings,batch05::rom40::kVariationNames,&batch05::rom40::variationDefault),
    define(41,"FAST PITCHSH",batch05::rom41::kMappings,batch05::rom41::kVariationNames,&batch05::rom41::variationDefault),
    define(42,"EQ+CMPRESSOR",rom42::kMappings,rom42::kVariationNames,&rom42::variationDefault),
    define(43,"EXPANDER",batch04::rom43::kMappings,batch04::rom43::kVariationNames,&batch04::rom43::variationDefault),
    define(44,"KEYED EXPNDR",batch04::rom44::kMappings,batch04::rom44::kVariationNames,&batch04::rom44::variationDefault),
    define(45,"INVRS EXPNDR",batch04::rom45::kMappings,batch04::rom45::kVariationNames,&batch04::rom45::variationDefault),
    define(46,"DE-ESSER",batch04::rom46::kMappings,batch04::rom46::kVariationNames,&batch04::rom46::variationDefault),
    define(47,"DUCKER",batch04::rom47::kMappings,batch04::rom47::kVariationNames,&batch04::rom47::variationDefault),
    define(48,"RUMBLE FILTR",batch04::rom48::kMappings,batch04::rom48::kVariationNames,&batch04::rom48::variationDefault),
    define(49,"PARAM EQ",batch04::rom49::kMappings,batch04::rom49::kVariationNames,&batch04::rom49::variationDefault),
    define(50,"VAN DER POL",batch06::rom50::kMappings,batch06::rom50::kVariationNames,&batch06::rom50::variationDefault)
}};
inline constexpr const Definition* find(EffectSlot slot) noexcept {
    return slot>=1&&slot<=kDefinitions.size()?&kDefinitions[slot-1]:nullptr;
}
// For control-thread checks and tests; no allocations or runtime loads.
inline constexpr bool validate(const Definition& d) noexcept {
    if(d.name.empty()||!d.mappings||!d.mapping_count||!d.variation_names||
       !d.variation_count||!d.variation_default)return false;
    for(std::size_t i=0;i<d.mapping_count;++i){
        const auto& m=d.mappings[i];
        if(m.id.empty()||m.label.empty()||m.minimum>=m.maximum||
           m.default_value<m.minimum||m.default_value>m.maximum)return false;
        for(std::size_t j=0;j<i;++j)if(d.mappings[j].id==m.id)return false;
        if(m.coupled_encoder){
            const auto* peer=d.find(m.coupled_peer_id);
            if(!peer||peer==&m||!peer->coupled_encoder||peer->coupled_peer_id!=m.id)return false;
        }
        for(std::size_t v=0;v<d.variation_count;++v){
            int value=0;
            if(!d.default_value(v,i,value)||(!v&&value!=m.default_value))return false;
        }
    }
    return true;
}
inline constexpr std::size_t mapping_count() noexcept {
    std::size_t count=0;
    for(const auto& d:kDefinitions)count+=d.mapping_count;
    return count;
}
static_assert(kDefinitions.size()==50);
static_assert(mapping_count()==682);
} // namespace trollfx::es5510::fx_unit

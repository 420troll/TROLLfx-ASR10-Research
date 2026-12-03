// SPDX-License-Identifier: GPL-3.0-only
// ROM07 PHASER+REVRB. Reuse shared selector-0B rate table and observed common
// reverb handlers; use ROM07-specific register destinations for phaser and diffusion.
// Rate, raw bus mixes and Phase Depth have original firmware evidence.
// Other encoders retain their individual provisional/verified status.
#pragma once
#include "trollfx/rom08_factory_mapped_handlers.hpp"
#include <algorithm>
namespace trollfx::es5510::rom07 {
using Write=ParameterPoint::RegisterWrite;
using rom08::domain;
using rom08::floor_raw;
using rom08::near_raw;
using rom08::neg24;
using rom08::mix;
using rom08::rate;
using rom08::complement;
// ROM07 observed 9 -> 0x600 and 10 -> 0x680; ROM08 helper
// gives 0x680 and 0x700 instead. Preserve the observed ROM07 offset.
inline bool detune(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;
    w[0]={0x6d,unsigned(v+3)*128u};n=1;return true;
}
using rom08::early;
inline bool decay(int v,int lf,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,5)||lf< -99||lf>99)return false;
    const auto r=floor_raw(v),a=r<<16;
    // Listening candidate: apply the Hall-style combined coefficient bound.
    // ROM07 packed register and adjacent points observed; full-domain limit not yet verified.
    const int offset=lf<0?-int(near_raw(unsigned(-lf))):int(near_raw(unsigned(lf)));
    const auto l=unsigned(std::clamp(offset,-int(r),127-int(r)))&255u;
    w[0]={0x6e,a}; w[1]={0x6c,(l<<16)|r}; w[2]={0x00,a};
    w[3]={0x05,neg24(a)}; w[4]={0x06,0x7fffffu-r*r*512u};n=5;return true;
}
inline bool lf_decay(int v,int d,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return decay(d,v,w,cap,n);
}
inline bool diffuse(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,3))return false;
    const auto r=near_raw(v),a=r<<16;
    w[0]={0x07,a}; w[1]={0x08,neg24(a)};
    w[2]={0x0b,0x7fffffu-r*r*512u};n=3;return true;
}
template<unsigned Gpr>
inline bool scalar(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;
    w[0]={Gpr,floor_raw(v)<<16};n=1;return true;
}
inline bool feedback(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,-99))return false;
    const auto magnitude=floor_raw(unsigned(v<0?-v:v));
    const auto raw=v<0?-int(magnitude):int(magnitude);
    w[0]={0x86,(unsigned(raw)&255u)<<16};n=1;return true;
}
// Phase Depth: full 0..99 bidirectional original OS sweep, c3ad147.
// Raw 0..127 -> GPR88 byte replication, factory raw127 in all variations.
// Descriptor ordinal 0x0D is observed; actual dispatch entry remains unresolved.
inline bool raw_depth(int q,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return rom08::raw_scalar<0x88,false,true>(q,w,cap,n);
}
// Compatibility display helper: host absolute selection chooses lowest alias.
inline bool depth(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v<0||v>99){n=0;return false;}
    return raw_depth(original_parameter::raw_interval(v).lo,w,cap,n);
}
static_assert(original_parameter::repeated_byte(127)==0x7f7f7fu);
inline constexpr std::array<FactoryMappedParameter,15> kMappings{{
    {"bus1_mix","Bus 1 Reverb Mix","",0,99,25,nullptr,0,&rom08::raw_mix<0x7c,0x7d>,nullptr,nullptr,{},true,32},
    {"bus2_mix","Bus 2 Reverb Mix","",0,99,25,nullptr,0,&rom08::raw_mix<0x7a,0x7b>,nullptr,nullptr,{},true,32},
    {"decay","Decay","",0,99,39,nullptr,0,nullptr,nullptr,&decay,"lf_decay"},
    {"lf_decay","LF Decay","",-99,99,0,nullptr,0,nullptr,nullptr,&lf_decay,"decay"},
    {"diffusion","Diffuse","",0,99,50,nullptr,0,&diffuse},
    {"hf_damping","High Frequency Damping","",0,99,8,nullptr,0,&rom08::raw_complement<0x01,0x02>,nullptr,nullptr,{},true,10},
    {"hf_bandwidth","High Frequency Bandwidth","",0,99,86,nullptr,0,&rom08::raw_complement<0x04,0x03>,nullptr,nullptr,{},true,110},
    {"detune_rate","Det Rate","",0,99,36,nullptr,0,&rate<0x6a>},
    {"detune_amt","Detune Amount","",0,99,9,nullptr,0,&rom08::raw_detune,nullptr,nullptr,{},true,12},
    {"early_level","Early Lev","",0,99,19,nullptr,0,&early},
    {"center","Phaser Center","",0,99,0,nullptr,0,&rom08::raw_scalar<0x8c>,nullptr,nullptr,{},true,0},
    {"phase_rate","P Rate","",0,99,20,nullptr,0,&rate<0x8e>},
    {"width","Phaser Width","",0,99,75,nullptr,0,&rom08::raw_scalar<0x8d>,nullptr,nullptr,{},true,96},
    {"feedback","Feedback","",-99,99,50,nullptr,0,&feedback},
    {"depth","Phaser Depth","",0,99,99,nullptr,0,&raw_depth,nullptr,nullptr,{},true,127}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"Medium Phase","Bright Phase","Deep Phase","Fast Phase"}};
inline constexpr std::array<std::array<int,15>,4> kVariationDefaults{{
    {{25,25,39,0,50,8,86,36,9,19,0,20,75,50,99}},
    {{25,25,39,0,50,8,86,36,9,19,25,22,5,78,99}},
    {{25,25,39,0,50,8,86,36,9,19,75,18,12,0,99}},
    {{25,25,39,0,50,8,86,36,9,19,0,50,40,0,99}},
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];
    return 0;
}
static_assert(floor_raw(39)==50 && floor_raw(40)==51);
static_assert(floor_raw(75)==96 && floor_raw(76)==97);
static_assert(floor_raw(50)==64 && floor_raw(51)==65);
}

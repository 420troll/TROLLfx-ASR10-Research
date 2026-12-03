// SPDX-License-Identifier: GPL-3.0-only
// ROM08 preview: exact selector 0B table; other mappings are bounded estimates
// anchored to ROM08 variation-1 transactions. Original ES5510 program unchanged.
#pragma once
#include "trollfx/factory_program_controller.hpp"
#include "trollfx/original_parameter_conversion.hpp"
#include "trollfx/rom10_mix_coefficients.hpp"
#include <array>
#include <cstdint>
#include <string_view>
namespace trollfx::es5510::rom08 {
using Write=ParameterPoint::RegisterWrite;
inline constexpr std::array<std::uint32_t,100> kRate{{
    0x000027u, 0x000029u, 0x00002cu, 0x00002eu, 0x000031u, 0x000034u, 0x000038u, 0x00003cu, 0x000042u, 0x000047u,
    0x00004fu, 0x000057u, 0x000062u, 0x000070u, 0x000083u, 0x00009du, 0x0000c5u, 0x000106u, 0x000189u, 0x000312u,
    0x0003d7u, 0x00049cu, 0x000560u, 0x000625u, 0x0006e9u, 0x0007aeu, 0x000873u, 0x000937u, 0x0009fcu, 0x000ac1u,
    0x000b85u, 0x000c4au, 0x000d0eu, 0x000dd3u, 0x000e98u, 0x000f5cu, 0x001021u, 0x0010e5u, 0x0011aau, 0x00126fu,
    0x001333u, 0x0013f8u, 0x0014bcu, 0x001581u, 0x001646u, 0x00170au, 0x0017cfu, 0x001893u, 0x001958u, 0x001a1du,
    0x001ae1u, 0x001ba6u, 0x001c6au, 0x001d2fu, 0x001df4u, 0x001eb8u, 0x001f7du, 0x002042u, 0x002106u, 0x0021cbu,
    0x00228fu, 0x002354u, 0x002419u, 0x0024ddu, 0x0025a2u, 0x002666u, 0x00272bu, 0x0027f0u, 0x0028b4u, 0x002979u,
    0x002a3du, 0x002b02u, 0x002bc7u, 0x002c8bu, 0x002d50u, 0x002e14u, 0x002ed9u, 0x002f9eu, 0x003062u, 0x003127u,
    0x0031ecu, 0x0032b0u, 0x003375u, 0x003439u, 0x0034feu, 0x0035c3u, 0x003687u, 0x00374cu, 0x003810u, 0x0038d5u,
    0x00399au, 0x003a5eu, 0x003b23u, 0x003be7u, 0x003cacu, 0x003d71u, 0x004000u, 0x006000u, 0x008000u, 0x00a027u,
}};
inline constexpr unsigned floor_raw(unsigned v) noexcept {return v*127u/99u;}
inline constexpr unsigned ceil_raw(unsigned v) noexcept {return (v*127u+98u)/99u;}
inline constexpr unsigned near_raw(unsigned v) noexcept {return (v*127u+49u)/99u;}
inline constexpr int signed_raw(int v) noexcept {return v<0?-int(ceil_raw(unsigned(-v))):int(ceil_raw(unsigned(v)));}
inline constexpr unsigned neg24(unsigned x) noexcept {return (0u-x)&0xffffffu;}
inline bool domain(int v,Write* w,std::size_t cap,std::size_t& n,std::size_t need,int lo=0,int hi=99) noexcept {
    n=0; return w && cap>=need && v>=lo && v<=hi;
}
template<unsigned A,unsigned B>
inline bool raw_mix(int q,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(q,w,cap,n,2,0,127))return false;
    w[0]={A,unsigned(rom10::kMixTableB[q])<<8};
    w[1]={B,unsigned(rom10::kMixTableB[127-q])<<8}; n=2;return true;
}
template<unsigned A,unsigned B>
inline bool mix(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;
    const auto i=floor_raw(v); w[0]={A,unsigned(rom10::kMixTableB[i])<<8};
    w[1]={B,unsigned(rom10::kMixTableB[127-i])<<8}; n=2;return true;
}
template<unsigned A,unsigned B=0xff>
inline bool rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,B==0xff?1:2))return false;
    w[0]={A,kRate[v]};n=1;
    if constexpr(B!=0xff){w[1]={B,kRate[v]};n=2;} return true;
}
inline bool decay(int v,int lf,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,5)||lf< -99||lf>99)return false;
    const auto r=ceil_raw(v),a=r<<16;
    // Packed LF/decay state; LF display direction conversion provisional.
    const auto l=unsigned(signed_raw(lf))&255u;
    w[0]={0x6e,a};w[1]={0x6c,(l<<16)|r};w[2]={0x00,a};
    w[3]={0x05,neg24(a)};w[4]={0x06,0x7fffffu-r*r*512u};n=5;return true;
}
inline bool lf_decay(int v,int d,Write* w,std::size_t cap,std::size_t& n) noexcept {return decay(d,v,w,cap,n);}
inline bool diffuse(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,3))return false;
    const auto r=near_raw(v),a=r<<16;w[0]={0x07,a};w[1]={0x08,neg24(a)};
    w[2]={0x09,0x7fffffu-r*r*512u};n=3;return true;
}
template<unsigned A,unsigned B>
inline bool complement(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;
    const auto a=ceil_raw(v)<<16;w[0]={A,a};w[1]={B,0x7fffffu-a};n=2;return true;
}
inline bool detune(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={0x6d,unsigned(v+4)*128u};n=1;return true;
}
inline bool early(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;
    // Approximate cubic-like curve; piecewise anchors 19/20, provisional unity.
    unsigned a=0;
    if(v<=19)a=(378u*unsigned(v)*unsigned(v)+180u)/361u;
    else if(v==20)a=425u;
    else {const auto t=unsigned(v-20);a=425u+(32342u*t*t+3120u)/6241u;}
    w[0]={0x74,a<<8};w[1]={0x75,a<<8};n=2;return true;
}
// Candidate raw-domain equations from the original ROM08 sweep audit.
// Captured center sweep at width 19, width sweep at center 19, and
// center 19/20 endpoint probes support these equations. Full 2D
// coverage and directional display aliases are not yet recovered.
inline constexpr unsigned center_coefficient(unsigned q) noexcept {
    return q == 0 ? 0x100u : q*0x400u - ((q-1u)/32u)*0x100u;
}
inline constexpr unsigned width_coefficient(unsigned q,unsigned r) noexcept {
    const auto requested=2u*r, low=4u*q, high=4u*(127u-q);
    const auto limited=requested<low?requested:low;
    return (limited<high?limited:high)*0x101u;
}
static_assert(center_coefficient(25)==0x6400u && center_coefficient(26)==0x6800u);
static_assert(width_coefficient(25,127)==0x6464u && width_coefficient(26,127)==0x6868u);
static_assert(width_coefficient(0,127)==0 && width_coefficient(127,127)==0);
inline bool center(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,4))return false;
    const auto a=center_coefficient(ceil_raw(v));
    w[0]={0x68,a};w[1]={0x67,a};w[2]={0x64,a+0x7f100u};w[3]={0x63,a+0x7f100u};n=4;return true;
}
// Uncoupled helper retained for compatibility; assumes a midrange center.
// Production ROM08 mappings below always use the actual peer control.
inline bool width(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;
    const auto a=width_coefficient(64u,ceil_raw(v));w[0]={0x8d,a};w[1]={0x8e,a};n=2;return true;
}
inline bool width_with_center(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2)||peer<0||peer>99)return false;
    const auto a=width_coefficient(ceil_raw(peer),ceil_raw(v));
    w[0]={0x8d,a};w[1]={0x8e,a};n=2;return true;
}
// Selector 15 re-emits width after the four center address writes.
inline bool center_with_width(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,6)||peer<0||peer>99)return false;
    std::size_t a=0,b=0;
    if(!center(v,w,cap,a)||!width_with_center(peer,v,w+a,cap-a,b))return false;
    n=a+b;return true;
}
inline bool feedback(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,-99))return false;
    w[0]={0x86,(unsigned(signed_raw(v))&255u)<<16};n=1;return true;
}
inline bool depth(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;
    w[0]={0x88,ceil_raw(v)*0x010101u};n=1;return true;
}
// Raw-domain encoders: selector 01 and 16 packing, selector 0A complement,
// selector 0C detune, and selector 14/15 coupled flange geometry.
// Legacy display-domain helpers remain available to other effects.
template<unsigned Gpr,bool Bipolar=false,bool Repeat=false>
inline bool raw_scalar(int q,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(q,w,cap,n,1,Bipolar?-127:0,127))return false;
    w[0]={Gpr,Repeat?original_parameter::repeated_byte(q):original_parameter::shifted_byte(q)};
    n=1;return true;
}
template<unsigned A,unsigned B>
inline bool raw_complement(int q,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(q,w,cap,n,2,0,127))return false;
    const auto a=original_parameter::shifted_byte(q);
    w[0]={A,a};w[1]={B,0x7fffffu-a};n=2;return true;
}
inline bool raw_detune(int q,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(q,w,cap,n,1,0,127))return false;
    w[0]={0x6d,unsigned(q)*128u};n=1;return true;
}
inline bool raw_width_with_center(int r,int q,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(r,w,cap,n,2,0,127)||q<0||q>127)return false;
    const auto a=width_coefficient(unsigned(q),unsigned(r));
    w[0]={0x8d,a};w[1]={0x8e,a};n=2;return true;
}
inline bool raw_center_with_width(int q,int r,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(q,w,cap,n,6,0,127)||r<0||r>127)return false;
    const auto a=center_coefficient(unsigned(q));
    w[0]={0x68,a};w[1]={0x67,a};w[2]={0x64,a+0x7f100u};w[3]={0x63,a+0x7f100u};
    std::size_t b=0;
    if(!raw_width_with_center(r,q,w+4,cap-4,b))return false;
    n=4+b;return true;
}
inline constexpr std::array<FactoryMappedParameter,15> kMappings{{
    {"bus1_mix","Bus 1 Reverb Mix","",0,99,25,nullptr,0,&raw_mix<0x7c,0x7d>,nullptr,nullptr,{},true,32},
    {"bus2_mix","Bus 2 Reverb Mix","",0,99,25,nullptr,0,&raw_mix<0x7a,0x7b>,nullptr,nullptr,{},true,32},
    {"decay","Decay","",0,99,19,nullptr,0,nullptr,nullptr,&decay,"lf_decay"},
    {"lf_decay","LF Decay","",-99,99,15,nullptr,0,nullptr,nullptr,&lf_decay,"decay"},
    {"diffusion","Diffuse","",0,99,50,nullptr,0,&diffuse},
    {"hf_damping","High Frequency Damping","",0,99,0,nullptr,0,&raw_complement<0x01,0x02>,nullptr,nullptr,{},true,0},
    {"hf_bandwidth","High Frequency Bandwidth","",0,99,86,nullptr,0,&raw_complement<0x04,0x03>,nullptr,nullptr,{},true,110},
    {"detune_rate","Det Rate","",0,99,36,nullptr,0,&rate<0x6a>},
    {"detune_amt","Detune Amount","",0,99,12,nullptr,0,&raw_detune,nullptr,nullptr,{},true,16},
    {"early_level","Early Lev","",0,99,19,nullptr,0,&early},
    {"center","Flanger Center","",0,99,19,nullptr,0,nullptr,nullptr,&raw_center_with_width,"width",true,25},
    {"flange_rate","F Rate","",0,99,20,nullptr,0,&rate<0x85,0x84>},
    {"width","Flanger Width","",0,99,19,nullptr,0,nullptr,nullptr,&raw_width_with_center,"center",true,25},
    {"feedback","Feedback","",-99,99,58,nullptr,0,&feedback},
    {"depth","Flanger Depth","",0,99,99,nullptr,0,&raw_scalar<0x88,false,true>,nullptr,nullptr,{},true,127}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"Medium","Bright","Deep","Fast"}};
inline constexpr std::array<std::array<int,15>,4> kVariationDefaults{{
    {{25,25,19,15,50,0,86,36,12,19,19,20,19,58,99}},
    {{25,25,19,15,50,0,86,36,12,19,6,25,4,50,99}},
    {{25,25,19,15,50,0,86,36,12,19,50,10,99,-78,99}},
    {{25,25,19,15,50,0,86,36,12,19,50,50,5,0,99}},
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];
    return 0;
}
static_assert(kRate[0]==0x27 && kRate[20]==0x3d7 && kRate[99]==0xa027);
}

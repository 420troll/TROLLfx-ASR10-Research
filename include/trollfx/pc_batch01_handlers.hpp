// SPDX-License-Identifier: GPL-3.0-only
// Shared listening-preview arithmetic. Not a claim of original firmware equivalence.
#pragma once
#include "trollfx/rom35_factory_mapped_handlers.hpp"
#include "trollfx/rom08_factory_mapped_handlers.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>
namespace trollfx::es5510::batch01 {
using Write=ParameterPoint::RegisterWrite;
using rom08::domain;
using rom08::neg24;
using rom08::near_raw;
using rom08::ceil_raw;
template<unsigned A,unsigned B>
inline bool busmix(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;
    // Near raw index fits 25/26, 39/40 and 50/51; 83/84 use captured inverse indices.
    unsigned i=near_raw(v);
    if(v==50)i=64; if(v==51)i=65;
    if(v==83)i=107; if(v==84)i=108;
    w[0]={A,unsigned(rom10::kMixTableB[i])<<8};
    w[1]={B,unsigned(rom10::kMixTableB[127-i])<<8};n=2;return true;
}
template<unsigned A,unsigned B>
inline bool panmix(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;
    const auto i=near_raw(v);
    w[0]={A,unsigned(rom10::kMixTableA[i])<<8};
    w[1]={B,unsigned(rom10::kMixTableA[127-i])<<8};n=2;return true;
}
template<unsigned A,unsigned B>
inline bool pan(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2,-99,99))return false;
    // User listening feedback: reverse the display-to-pan direction for ROM25.
    // This helper is used only by ROM25 T1/T3 Pan, not bus or chorus mix.
    const auto i=unsigned((99-v)*127+99)/198u;
    w[0]={A,unsigned(rom10::kMixTableA[i])<<8};
    w[1]={B,unsigned(rom10::kMixTableA[127-i])<<8};n=2;return true;
}
template<unsigned Gpr,unsigned Offset,int Max=1500>
inline bool delay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,0,Max))return false;
    w[0]={Gpr,(unsigned(v)*30u+Offset)<<8};n=1;return true;
}
template<unsigned Gpr,int Min=-99>
inline bool regen(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,Min,99))return false;
    // Selector 19: negative of repeated signed coefficient. Distinct from ROM35 selector 01.
    const auto raw=near_raw(unsigned(v<0?-v:v))*0x010101u;
    w[0]={Gpr,v<0?raw:neg24(raw)};n=1;return true;
}
template<unsigned Gpr>
inline bool sample_hold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!rom35::encode_sample_hold(v,w,cap,n))return false;
    w[0].gpr=Gpr;return true;
}
inline bool chor_width(int v,int center,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,3)||center<0||center>99)return false;
    const auto width=unsigned(32*v+30)<<8;
    const auto c=unsigned(0x567+(v-2+center-32)*31)<<8;
    w[0]={0x8d,width};w[1]={0x6a,c};w[2]={0x6b,(c+0xe31d00u)&0xffffffu};n=3;return true;
}
inline bool chor_center(int v,int width,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return chor_width(width,v,w,cap,n);
}
inline bool vibr_width(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={0x8d,unsigned(v*4+4)<<8};n=1;return true;
}
inline bool trem_depth(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={0x8d,near_raw(v)<<16};n=1;return true;
}
inline bool treble(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2,1,15))return false;
    // Signed interpolation through actual ROM35/42/33 observations; 15k extrapolated.
    constexpr int f[]={1,2,5,6,10,11,15};
    constexpr int a[]={0x677995,0x52d1d1,0x21b936,0x139d3c,0xdc8cf1-0x1000000,0xcd81d6-0x1000000,-0x7fffff};
    int i=0;while(i<5&&v>f[i+1])++i;
    const auto x=unsigned(a[i]+(a[i+1]-a[i])*(v-f[i])/(f[i+1]-f[i]))&0xffffffu;
    w[0]={0x67,x};w[1]={0x68,neg24(x)};n=2;return true;
}
inline bool rev_decay(int v,int lf,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,5)||lf< -99||lf>99)return false;
    const auto r=near_raw(v),a=r<<16;
    const auto l=unsigned(lf<0?-int(ceil_raw(unsigned(-lf))):int(ceil_raw(unsigned(lf))))&255u;
    w[0]={0x6e,a};w[1]={0x6c,(l<<16)|r};w[2]={0x71,a};w[3]={0x72,neg24(a)};w[4]={0x73,0x7fffffu-r*r*512u};n=5;return true;
}
inline bool rev_lf(int v,int d,Write* w,std::size_t cap,std::size_t& n) noexcept {return rev_decay(d,v,w,cap,n);}
inline bool rev_diffuse(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,3))return false;const auto r=near_raw(v),a=r<<16;
    w[0]={0x5a,a};w[1]={0x5b,neg24(a)};w[2]={0x5c,0x7fffffu-r*r*512u};n=3;return true;
}
inline bool rev_chor_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,3))return false;
    w[0]={0x90,unsigned(v+8)*0x7f7u/32u};
    w[1]={0x91,unsigned(0xc91+(v-24)*100)};
    w[2]={0x92,unsigned(0xb11+(v-24)*88)};n=3;return true;
}
inline bool rev_chor_amt(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={0x8d,unsigned(v+11)*128u};n=1;return true;
}
inline bool chor_feedback(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,-99,99))return false;
    const auto m=near_raw(unsigned(v<0?-v:v));
    w[0]={0x86,(unsigned(v<0?-int(m):int(m))&255u)<<16};n=1;return true;
}
inline bool tap_level(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;
    unsigned a=0;
    if(v<=40)a=(0xa77u*unsigned(v)*unsigned(v)+800u)/1600u;
    else if(v==41)a=0xb16;
    else a=0xb16u+(0x7fffu-0xb16u)*unsigned(v-41)/58u;
    w[0]={0x09,a<<8};n=1;return true;
}

namespace rom33 {
inline constexpr std::array<FactoryMappedParameter,16> kMappings{{
    {"bus1","B1 Mix","",0,99,99,nullptr,0,&busmix<0x7c,0x7d>},
    {"bus2","B2 Mix","",0,99,83,nullptr,0,&busmix<0x7a,0x7b>},
    {"rate","C Rate","",0,99,42,nullptr,0,&rom35::encode_rate},
    {"width","Width","",0,99,2,nullptr,0,nullptr,nullptr,&chor_width,"center"},
    {"center","Center","",0,99,32,nullptr,0,nullptr,nullptr,&chor_center,"width"},
    {"lr_lfo_phase","L/R LFO","",0,1,1,nullptr,0,&rom35::encode_phase},
    {"delay_l","D Time L","ms",0,1500,375,nullptr,0,&delay<0x3f,9>},
    {"delay_r","D Time R","ms",0,1500,250,nullptr,0,&delay<0x40,9>},
    {"feedback","D FB","",-99,99,48,nullptr,0,&regen<0x89>},
    {"echo_l","E Time L","ms",0,1500,1000,nullptr,0,&delay<0x42,9>},
    {"echo_r","E Time R","ms",0,1500,750,nullptr,0,&delay<0x43,9>},
    {"echo_level","Echo Lev","",0,99,0,nullptr,0,&rom35::encode_echo_level},
    {"bass_fc","Bass FC","Hz",0,1000,120,nullptr,0,&rom35::encode_bass_fc},
    {"bass_gain","Bass Gain","dB",-48,24,3,nullptr,0,&rom35::encode_eq_gain<false>},
    {"treble_fc","Treb FC","kHz",1,15,10,nullptr,0,&treble},
    {"treble_gain","Treb Gain","dB",-48,24,1,nullptr,0,&rom35::encode_eq_gain<true>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"Smooth","Slap","Organ","Wide"}};
inline constexpr std::array<std::array<int,16>,4> kVariationDefaults{{
    {{99,83,42,2,32,1,375,250,48,1000,750,0,120,3,10,1}},
    {{77,90,36,4,33,0,400,275,10,1000,750,0,75,0,10,0}},
    {{99,95,20,8,0,0,0,0,0,1000,750,0,120,0,10,0}},
    {{99,85,45,1,0,1,7,12,74,45,21,72,120,0,10,0}},
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom34 {
inline constexpr std::array<FactoryMappedParameter,15> kMappings{{
    {"bus1","B1 Mix","",0,99,50,nullptr,0,&busmix<0x7c,0x7d>},
    {"bus2","B2 Mix","",0,99,99,nullptr,0,&busmix<0x7a,0x7b>},
    {"rate","V Rate","",0,99,33,nullptr,0,&rom35::encode_rate},
    {"width","Width","",0,99,10,nullptr,0,&vibr_width},
    {"lr_lfo_phase","L/R LFO","",0,1,1,nullptr,0,&rom35::encode_phase},
    {"sample_hold","S/H Rate","",0,100,0,nullptr,0,&sample_hold<0x98>},
    {"delay_l","D Time L","ms",0,1500,251,nullptr,0,&delay<0x40,9>},
    {"delay_r","D Time R","ms",0,1500,500,nullptr,0,&delay<0x41,9>},
    {"feedback","D FB","",-99,99,0,nullptr,0,&regen<0x89>},
    {"echo_r","E Time R","ms",0,1500,1000,nullptr,0,&delay<0x47,9>},
    {"echo_level","Echo Lev","",0,99,0,nullptr,0,&rom35::encode_echo_level},
    {"bass_fc","Bass FC","Hz",0,1000,200,nullptr,0,&rom35::encode_bass_fc},
    {"bass_gain","Bass Gain","dB",-48,24,0,nullptr,0,&rom35::encode_eq_gain<false>},
    {"treble_fc","Treb FC","kHz",1,15,5,nullptr,0,&treble},
    {"treble_gain","Treb Gain","dB",-48,24,0,nullptr,0,&rom35::encode_eq_gain<true>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"Blue","Organ","Animator","Wild"}};
inline constexpr std::array<std::array<int,15>,4> kVariationDefaults{{
    {{50,99,33,10,1,0,251,500,0,1000,0,200,0,5,0}},
    {{99,99,89,2,1,0,251,500,0,1000,0,200,0,5,0}},
    {{99,90,28,11,0,0,10,11,0,1000,0,100,0,5,0}},
    {{50,50,67,99,0,71,678,1036,29,1000,0,100,0,12,9}},
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom36 {
inline constexpr std::array<FactoryMappedParameter,16> kMappings{{
    {"bus1","B1 Mix","",0,99,0,nullptr,0,&busmix<0x7c,0x7d>},
    {"bus2","B2 Mix","",0,99,50,nullptr,0,&busmix<0x7a,0x7b>},
    {"rate","T Rate","",0,99,70,nullptr,0,&rom35::encode_rate},
    {"depth","Depth","",0,99,50,nullptr,0,&trem_depth},
    {"lr_lfo_phase","L/R LFO","",0,1,0,nullptr,0,&rom35::encode_phase},
    {"sample_hold","S/H Rate","",0,100,0,nullptr,0,&sample_hold<0x99>},
    {"delay_l","D Time L","ms",0,1500,250,nullptr,0,&delay<0x40,9>},
    {"delay_r","D Time R","ms",0,1500,300,nullptr,0,&delay<0x41,9>},
    {"feedback","D FB","",-99,99,0,nullptr,0,&regen<0x89>},
    {"echo_l","E Time L","ms",0,1500,74,nullptr,0,&delay<0x46,9>},
    {"echo_r","E Time R","ms",0,1500,62,nullptr,0,&delay<0x47,9>},
    {"echo_level","Echo Lev","",0,99,70,nullptr,0,&rom35::encode_echo_level},
    {"bass_fc","Bass FC","Hz",0,1000,193,nullptr,0,&rom35::encode_bass_fc},
    {"bass_gain","Bass Gain","dB",-48,24,0,nullptr,0,&rom35::encode_eq_gain<false>},
    {"treble_fc","Treb FC","kHz",1,15,1,nullptr,0,&treble},
    {"treble_gain","Treb Gain","dB",-48,24,0,nullptr,0,&rom35::encode_eq_gain<true>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"Roads","Guitar","Solo","Film FX"}};
inline constexpr std::array<std::array<int,16>,4> kVariationDefaults{{
    {{0,50,70,50,0,0,250,300,0,74,62,70,193,0,1,0}},
    {{50,50,90,32,1,0,250,300,0,106,92,49,200,0,5,0}},
    {{50,50,77,12,0,0,200,400,23,125,117,31,193,-37,7,3}},
    {{50,50,77,50,0,41,538,760,45,125,217,31,193,-30,8,1}},
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom06 {
inline constexpr std::array<FactoryMappedParameter,14> kMappings{{
    {"bus1","B1 Mix","",0,99,25,nullptr,0,&busmix<0x7c,0x7d>},
    {"bus2","B2 Mix","",0,99,25,nullptr,0,&busmix<0x7a,0x7b>},
    {"decay","Decay","",0,99,24,nullptr,0,nullptr,nullptr,&rev_decay,"lf_decay"},
    {"lf_decay","LF Decay","",-99,99,5,nullptr,0,nullptr,nullptr,&rev_lf,"decay"},
    {"diffuse","Diffuse","",0,99,50,nullptr,0,&rev_diffuse},
    {"hf_damp","HF Damp","",0,99,1,nullptr,0,&rom08::complement<0x01,0x02>},
    {"hf_bw","HF BW","",0,99,86,nullptr,0,&rom08::complement<0x04,0x03>},
    {"det_rate","Det Rate","",0,99,36,nullptr,0,&rom08::rate<0x6a>},
    {"det_amt","Det Amt","",0,99,12,nullptr,0,&rom08::detune},
    {"early","Early Lev","",0,99,19,nullptr,0,&rom08::early},
    {"chor_rate","C Rate","",0,99,24,nullptr,0,&rev_chor_rate},
    {"chor_amt","C Amt","",0,99,39,nullptr,0,&rev_chor_amt},
    {"chor_mix","C Mix","",0,99,99,nullptr,0,&panmix<0x76,0x77>},
    {"feedback","C FB","",-99,99,9,nullptr,0,&chor_feedback}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"Warm","Ethereal","Wide","Wheel Mix"}};
inline constexpr std::array<std::array<int,14>,4> kVariationDefaults{{
    {{25,25,24,5,50,1,86,36,12,19,24,39,99,9}},
    {{99,25,24,5,50,1,86,36,12,19,24,39,99,9}},
    {{25,25,24,5,50,1,86,36,12,19,18,75,50,50}},
    {{25,25,24,5,50,1,86,36,12,19,28,25,0,0}},
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom25 {
inline constexpr std::array<FactoryMappedParameter,15> kMappings{{
    {"bus1","B1 Mix","",0,99,25,nullptr,0,&busmix<0x7c,0x7d>},
    {"bus2","B2 Mix","",0,99,39,nullptr,0,&busmix<0x7a,0x7b>},
    {"bus3","B3 Mix","",0,99,0,nullptr,0,&panmix<0x78,0x79>},
    {"time1","T1 Time","ms",0,2184,575,nullptr,0,&delay<0x1f,9,2184>},
    {"regen1","T1 Regen","",0,99,23,nullptr,0,&regen<0x1e,0>},
    {"level1","T1 Level","",0,99,40,nullptr,0,&tap_level},
    {"pan1","T1 Pan","",-99,99,0,nullptr,0,&pan<0x08,0x00>},
    {"time2","T2 Time","ms",0,2184,23,nullptr,0,&delay<0x03,8,2184>},
    {"regen2","T2 Regen","",0,99,10,nullptr,0,&regen<0x22,0>},
    {"time3","T3 Time","ms",0,2184,74,nullptr,0,&delay<0x04,8,2184>},
    {"regen3","T3 Regen","",0,99,11,nullptr,0,&regen<0x26,0>},
    {"pan3","T3 Pan","",-99,99,-99,nullptr,0,&pan<0x24,0x23>},
    {"time4","T4 Time","ms",0,2184,76,nullptr,0,&delay<0x05,8,2184>},
    {"regen4","T4 Regen","",0,99,1,nullptr,0,&regen<0x2a,0>},
    {"damping","Damping","",0,99,87,nullptr,0,&rom08::complement<0x0e,0x0f>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"Vocal","Multi Man","Four Across","Fast Across"}};
inline constexpr std::array<std::array<int,15>,4> kVariationDefaults{{
    {{25,39,0,575,23,40,0,23,10,74,11,-99,76,1,87}},
    {{25,39,0,750,20,76,0,125,5,500,50,99,375,0,0}},
    {{39,39,0,250,0,99,-99,500,0,750,0,30,1000,17,0}},
    {{39,39,0,125,0,99,-99,250,0,375,0,30,500,17,0}},
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}
}

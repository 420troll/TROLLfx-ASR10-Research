// SPDX-License-Identifier: GPL-3.0-only
// ROM42 original-program listening preview. Ratio table recovered from OS 3.53;
// time formula matches five observations, all other curves provisional.
#pragma once
#include "trollfx/rom35_factory_mapped_handlers.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>
namespace trollfx::es5510::rom42 {
using Write=ParameterPoint::RegisterWrite;
inline constexpr std::array<std::uint32_t,35> kRatio{{0x7fffffu,0x745c5cu,0x6aa9a9u,0x627575u,0x5b6d6du,0x555454u,0x4fffffu,0x4b4a4au,0x471b1bu,0x435d5du,0x3fffffu,0x3cf3f3u,0x3a2e2eu,0x37a6a6u,0x355454u,0x333232u,0x313a3au,0x2f6767u,0x2db6b6u,0x2c2222u,0x2aaaaau,0x1fffffu,0x199999u,0x155555u,0x124949u,0x0fffffu,0x0e3838u,0x0cccccu,0x088888u,0x066666u,0x051e1eu,0x044444u,0x03a8a8u,0x033333u,0x000000u}};
inline constexpr std::array<const char*,35> kRatioNames{{"1:1","1.1:1","1.2:1","1.3:1","1.4:1","1.5:1","1.6:1","1.7:1","1.8:1","1.9:1","2:1","2.1:1","2.2:1","2.3:1","2.4:1","2.5:1","2.6:1","2.7:1","2.8:1","2.9:1","3:1","4:1","5:1","6:1","7:1","8:1","9:1","10:1","15:1","20:1","25:1","30:1","35:1","40:1","INF:1"}};
inline constexpr std::array<int,110> kAttackUs{{50,100,200,300,400,500,600,700,800,900,1000,2000,3000,4000,5000,6000,7000,8000,9000,10000,11000,12000,13000,14000,15000,16000,17000,18000,19000,20000,21000,22000,23000,24000,25000,26000,27000,28000,29000,30000,31000,32000,33000,34000,35000,36000,37000,38000,39000,40000,41000,42000,43000,44000,45000,46000,47000,48000,49000,50000,51000,52000,53000,54000,55000,56000,57000,58000,59000,60000,61000,62000,63000,64000,65000,66000,67000,68000,69000,70000,71000,72000,73000,74000,75000,76000,77000,78000,79000,80000,81000,82000,83000,84000,85000,86000,87000,88000,89000,90000,91000,92000,93000,94000,95000,96000,97000,98000,99000,100000}};
inline constexpr std::array<int,46> kReleaseMs{{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,30,40,50,60,70,80,90,100,200,300,400,500,600,700,800,900,1000,2000,3000,4000,5000,6000,7000,8000,9000,10000}};
inline bool valid(int v,int lo,int hi,Write* w,std::size_t cap,std::size_t& n) noexcept {
    n=0;return w&&cap&&v>=lo&&v<=hi;
}
inline bool ratio(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!valid(v,0,34,w,cap,n))return false;
    w[0]={0x8b,kRatio[v]};n=1;return true;
}
// Q1.23 reciprocal smoothing coefficient candidate, exact at 10,11,12,100,200 ms.
// Saturate at zero for extremely short attack rather than unsigned underflow.
inline constexpr unsigned time_us(unsigned us) noexcept {
    if(!us)return 0;
    const auto delta=281000000u/us;
    return delta>=0x800000u?0u:0x800000u-delta;
}
inline bool attack(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!valid(v,0,int(kAttackUs.size())-1,w,cap,n))return false;
    w[0]={0x8c,time_us(kAttackUs[v])};n=1;return true;
}
template<unsigned Gpr>
inline bool release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!valid(v,0,int(kReleaseMs.size())-1,w,cap,n))return false;
    w[0]={Gpr,time_us(unsigned(kReleaseMs[v])*1000u)};n=1;return true;
}
static_assert(time_us(10000)==0x7f923c && time_us(11000)==0x7f9c37 &&
              time_us(12000)==0x7fa488 && time_us(100000)==0x7ff506 &&
              time_us(200000)==0x7ffa83);
inline bool gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!valid(v,-48,48,w,cap,n))return false;
    const auto a=v==0?0x8000u:v==1?0x8f00u:unsigned(std::llround(128.0*std::pow(10.0,v/20.0)))<<8;
    w[0]={0x8a,std::min(a,0x7fffffu)};n=1;return true;
}
inline bool threshold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!valid(v,-96,0,w,cap,n))return false;
    const auto a=v==-18?0x100a00u:v==-17?0x11fe00u:
        std::min(0x7fffffu,unsigned(std::llround((0x100a00u/256.0)*std::pow(10.0,(v+18)/20.0)))<<8);
    w[0]={0x89,a};n=1;return true;
}
template<unsigned Gpr>
inline bool gate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!valid(v,-96,0,w,cap,n))return false;
    const auto a=v==-75?0x5a9u:v==-74?0x65au:v==-50?0x65adu:v==-49?0x7215u:
        std::min(0x7fffffu,unsigned(std::llround(0x65adu*std::pow(10.0,(v+50)/20.0))));
    w[0]={Gpr,a};n=1;return true;
}
inline bool treble(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!valid(v,1,15,w,cap,n)||cap<2)return false;
    // Shared measured points at 1,2,5,6 kHz; interpolate 3/4,
    // bounded exponential continuation above 6 (unverified).
    constexpr unsigned a[]={0x677995u,0x52d1d1u,0x427448u,0x3212bfu,0x21b936u,0x139d3cu};
    const auto x=v<=6?a[v-1]:unsigned(std::llround(a[5]*std::pow(double(a[5])/a[4],v-6)));
    w[0]={0x67,x};w[1]={0x68,(0u-x)&0xffffffu};n=2;return true;
}
inline constexpr std::array<FactoryMappedParameter,12> kMappings{{
    {"comp_gain","C Gain","dB",-48,48,0,nullptr,0,&gain},
    {"ratio","Ratio","",0,34,21,nullptr,0,&ratio},
    {"threshold","Thresh","dB",-96,0,-18,nullptr,0,&threshold},
    {"attack","Attack","",0,int(kAttackUs.size())-1,19,nullptr,0,&attack},
    {"release","Release","",0,int(kReleaseMs.size())-1,27,nullptr,0,&release<0x8d>},
    {"gate_off","Gate Off","dB",-96,0,-75,nullptr,0,&gate<0x8e>},
    {"gate_on","Gate On","dB",-96,0,-50,nullptr,0,&gate<0x8f>},
    {"gate_release","G Rel","",0,int(kReleaseMs.size())-1,10,nullptr,0,&release<0xb0>},
    {"bass_fc","Bass FC","Hz",0,1000,200,nullptr,0,&rom35::encode_bass_fc},
    {"bass_gain","Bass Gain","dB",-48,24,0,nullptr,0,&rom35::encode_eq_gain<false>},
    {"treble_fc","Treb FC","kHz",1,15,5,nullptr,0,&treble},
    {"treble_gain","Treb Gain","dB",-48,24,0,nullptr,0,&rom35::encode_eq_gain<true>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"Vocal Comp","Bass Comp","Peak Limit","Limiter"}};
inline constexpr std::array<std::array<int,12>,4> kVariationDefaults{{
    {{0,21,-18,19,27,-75,-50,10,200,0,5,0}},
    {{5,27,-37,29,27,-75,-50,12,500,0,1,0}},
    {{1,34,-16,0,25,-75,-50,12,500,0,1,0}},
    {{0,29,-5,11,22,-75,-50,12,500,0,1,0}},
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];
    return 0;
}
static_assert(kRatio[21]==0x1fffff && kRatio[27]==0x0ccccc && kRatio[34]==0);
}

// SPDX-License-Identifier: GPL-3.0-only
// Batch04 listening candidates; original ES5510 programs, bounded preview mappings.
// Unverified destinations intentionally omitted. Original anchors override candidates.
#pragma once
#include "trollfx/pc_batch04_dynamics_handlers.hpp"
#include "trollfx/pc_batch01_handlers.hpp"
#include "trollfx/pc_filter_revision.hpp"
namespace trollfx::es5510::batch04 {
inline constexpr std::array<const char*,35> kRatioLabels{{"1/1","1.1/1","1.2/1","1.3/1","1.4/1","1.5/1","1.6/1","1.7/1","1.8/1","1.9/1","2/1","2.1/1","2.2/1","2.3/1","2.4/1","2.5/1","2.6/1","2.7/1","2.8/1","2.9/1","3/1","4/1","5/1","6/1","7/1","8/1","9/1","10/1","15/1","20/1","25/1","30/1","35/1","40/1","INF/1"}};
template<bool Expansion>
inline bool ratio_choice(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,0,34))return false;
    const auto c=kCompressorRatio[unsigned(v)];w[0]={0x8b,Expansion?c>>8:c};n=1;return true;
}
template<unsigned Gpr,int Max=10000>
inline bool release_ms(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,1,Max))return false;
    return dynamics_time_us<Gpr,1000,Max*1000>(v*1000,w,cap,n);
}
template<unsigned Gpr,bool Guitar,int Min,int Max>
inline bool pole(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,Min,Max))return false;
    const double hz=std::min(double(v),shared_eq::kRate*0.499);
    const double t=std::tan(shared_eq::kPi*hz/shared_eq::kRate);
    const double a=8388608.0*(Guitar?(1-t)/(1+t):2*t/(1+t));
    const auto c=unsigned(std::lround(std::clamp(a,0.0,8388607.0)));
    w[0]={Gpr,c};n=1;return true;
}
inline bool trim(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,-48,0))return false;
    // Gain scaled by 256 relative to signed EQ gain; preview 0 dB saturates.
    const auto c=shared_level::threshold(v);w[0]={0x69,c};n=1;return true;
}
inline bool bias(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={0x97,rom08::near_raw(v)<<16};n=1;return true;
}
inline bool mask_switch(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,0,1))return false;w[0]={0xaa,v?0x7fffffu:0u};n=1;return true;
}
inline bool treble_freq(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2,1,15))return false;
    const auto c=shared_eq::treble(v);
    w[0]={0x67,c};w[1]={0x68,shared_eq::negate(c)};n=2;return true;
}

namespace rom28 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 71: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x3d0000u};n=2;return true;
    case 70: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x3f0000u};n=2;return true;
    default:break;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_preamp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 13: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x70,0x023f00u};n=1;return true;
    case 12: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x70,0x020100u};n=1;return true;
    default:break;}
    return db_gain<0x70,0xff,-48,48>(v,w,cap,n);
}
inline bool encode_out_level(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 43: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x71,0x0c7000u};n=1;return true;
    case 42: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x71,0x0bbe00u};n=1;return true;
    default:break;}
    return nonlinear_level<0x71>(v,w,cap,n);
}
inline bool encode_tube_bias(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 11: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x97,0x0e0000u};n=1;return true;
    case 10: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x97,0x0d0000u};n=1;return true;
    default:break;}
    return bias(v,w,cap,n);
}
inline bool encode_pretrim(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -10: if(!domain(v,w,cap,n,1,-24,0))return false;w[0]={0x69,0x286100u};n=1;return true;
    case -11: if(!domain(v,w,cap,n,1,-24,0))return false;w[0]={0x69,0x23fd00u};n=1;return true;
    default:break;}
    return trim(v,w,cap,n);
}
inline bool encode_prehigh(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 175: if(!domain(v,w,cap,n,1,4,1000))return false;w[0]={0x9c,0x7b2227u};n=1;return true;
    case 150: if(!domain(v,w,cap,n,1,4,1000))return false;w[0]={0x9c,0x7beb6eu};n=1;return true;
    default:break;}
    return pole<0x9c,true,4,1000>(v,w,cap,n);
}
inline bool encode_Pre_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 228: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0x802a9cu};w[1]={0x5c,0x7fd564u};n=2;return true;
    case 227: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0x802a6cu};w[1]={0x5c,0x7fd594u};n=2;return true;
    default:break;}
    return eq_mid<0x5b,0x5c>(v,w,cap,n);
}
inline bool encode_Pre_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x008f00u};w[1]={0x5a,0xff7100u};n=2;return true;
    case 0: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x008000u};w[1]={0x5a,0xff8000u};n=2;return true;
    default:break;}
    return db_gain<0x59,0x5a,-48,24>(v,w,cap,n);
}
inline bool encode_Pre_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 3: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x400000u};w[1]={0x5e,0xc00000u};n=2;return true;
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x100000u};w[1]={0x5e,0xf00000u};n=2;return true;
    default:break;}
    return eq_q<0x5d,0x5e>(v,w,cap,n);
}
inline bool encode_gate_off(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -71: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8e,0x0008ffu};n=1;return true;
    case -72: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8e,0x000805u};n=1;return true;
    default:break;}
    return db_threshold<0x8e>(v,w,cap,n);
}
inline bool encode_gate_on(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -66: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x00100au};n=1;return true;
    case -67: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x000e42u};n=1;return true;
    default:break;}
    return db_threshold<0x8f>(v,w,cap,n);
}
inline bool encode_gate_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 4: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0xb0,0x7eed96u};n=1;return true;
    case 3: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0xb0,0x7e921eu};n=1;return true;
    default:break;}
    return release_ms<0xb0>(v,w,cap,n);
}
inline bool encode_highpass(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 31: if(!domain(v,w,cap,n,1,4,1000))return false;w[0]={0x9d,0x7f2727u};n=1;return true;
    case 26: if(!domain(v,w,cap,n,1,4,1000))return false;w[0]={0x9d,0x7f49cdu};n=1;return true;
    default:break;}
    return pole<0x9d,true,4,1000>(v,w,cap,n);
}
inline bool encode_EQ1_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 510: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x80be1eu};w[1]={0x62,0x7f41e2u};n=2;return true;
    case 509: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x80bd8eu};w[1]={0x62,0x7f4272u};n=2;return true;
    default:break;}
    return eq_mid<0x61,0x62>(v,w,cap,n);
}
inline bool encode_EQ1_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -2: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x0065adu};w[1]={0x60,0xff9a53u};n=2;return true;
    case -3: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x005a9eu};w[1]={0x60,0xffa562u};n=2;return true;
    default:break;}
    return db_gain<0x5f,0x60,-48,24>(v,w,cap,n);
}
inline bool encode_EQ1_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 5: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x720000u};w[1]={0x64,0x8e0000u};n=2;return true;
    case 4: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x700000u};w[1]={0x64,0x900000u};n=2;return true;
    default:break;}
    return eq_q<0x63,0x64>(v,w,cap,n);
}
inline bool encode_EQ2_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 6001: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0xa8,0xd9b602u};w[1]={0xa9,0x2649feu};n=2;return true;
    case 6000: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0xa8,0xd9af67u};w[1]={0xa9,0x265099u};n=2;return true;
    default:break;}
    return eq_mid<0xa8,0xa9>(v,w,cap,n);
}
inline bool encode_EQ2_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 5: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0xa6,0x00e400u};w[1]={0xa7,0xff1c00u};n=2;return true;
    case 4: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0xa6,0x00cb00u};w[1]={0xa7,0xff3500u};n=2;return true;
    default:break;}
    return db_gain<0xa6,0xa7,-48,24>(v,w,cap,n);
}
inline bool encode_EQ2_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 3: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0xaa,0x400000u};w[1]={0xab,0xc00000u};n=2;return true;
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0xaa,0x100000u};w[1]={0xab,0xf00000u};n=2;return true;
    default:break;}
    return eq_q<0xaa,0xab>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,20> kMappings{{
    {"bus2","B2 Mix","",0,99,70,nullptr,0,&encode_bus2},
    {"preamp","Preamp","dB",-48,48,12,nullptr,0,&encode_preamp},
    {"out_level","Out Level","",0,99,42,nullptr,0,&encode_out_level},
    {"tube_bias","Tube Bias","",0,99,10,nullptr,0,&encode_tube_bias},
    {"pretrim","Pre Trim","dB",-24,0,-11,nullptr,0,&encode_pretrim},
    {"prehigh","Pre High","Hz",4,1000,150,nullptr,0,&encode_prehigh},
    {"Pre_fc","Pre FC","Hz",0,9999,227,nullptr,0,&encode_Pre_fc},
    {"Pre_gain","Pre Gain","dB",-48,24,0,nullptr,0,&encode_Pre_gain},
    {"Pre_q","Pre Q","",1,18,2,nullptr,0,&encode_Pre_q},
    {"gate_off","Gate Off","dB",-96,0,-72,nullptr,0,&encode_gate_off},
    {"gate_on","Gate On","dB",-96,0,-67,nullptr,0,&encode_gate_on},
    {"gate_release","Gate Rel","ms",1,10000,3,nullptr,0,&encode_gate_release},
    {"highpass","High Pass","Hz",4,1000,26,nullptr,0,&encode_highpass},
    {"EQ1_fc","EQ1 FC","Hz",0,9999,509,nullptr,0,&encode_EQ1_fc},
    {"EQ1_gain","EQ1 Gain","dB",-48,24,-3,nullptr,0,&encode_EQ1_gain},
    {"EQ1_q","EQ1 Q","",1,18,4,nullptr,0,&encode_EQ1_q},
    {"EQ2_fc","EQ2 FC","Hz",0,9999,6000,nullptr,0,&encode_EQ2_fc},
    {"EQ2_gain","EQ2 Gain","dB",-48,24,4,nullptr,0,&encode_EQ2_gain},
    {"EQ2_q","EQ2 Q","",1,18,2,nullptr,0,&encode_EQ2_q},
    {"lowpass","Low Pass","Hz",2000,15000,4000,nullptr,0,&filter_revision::guitar_lowpass}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"POWER CHORDS","WOODSTOCK LEAD","MED CRUNCH","PUNCHY 12-INCH"}};
inline constexpr std::array<std::array<int,20>,4> kVariationDefaults{{
    {{70,12,42,10,-11,150,227,0,2,-72,-67,3,26,509,-3,4,6000,4,2,4000}},
    {{76,46,25,38,-10,100,3007,1,3,-63,-54,2,88,670,7,2,4271,6,1,3500}},
    {{69,-9,48,18,-3,125,5000,4,2,-74,-63,5,22,740,-2,1,3428,1,2,4500}},
    {{80,-5,68,0,-24,4,188,1,2,-73,-63,3,15,916,1,4,6223,1,2,6000}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom29 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 81: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x258000u};n=2;return true;
    case 80: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x270000u};n=2;return true;
    default:break;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_preamp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 6: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x70,0x010000u};n=1;return true;
    case 5: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x70,0x00e400u};n=1;return true;
    default:break;}
    return db_gain<0x70,0xff,-48,48>(v,w,cap,n);
}
inline bool encode_out_level(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 41: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x71,0x0b1600u};n=1;return true;
    case 40: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x71,0x0a7700u};n=1;return true;
    default:break;}
    return nonlinear_level<0x71>(v,w,cap,n);
}
inline bool encode_tube_bias(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 7: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x97,0x090000u};n=1;return true;
    case 6: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x97,0x080000u};n=1;return true;
    default:break;}
    return bias(v,w,cap,n);
}
inline bool encode_pretrim(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return trim(v,w,cap,n);
}
inline bool encode_prehigh(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 700: if(!domain(v,w,cap,n,1,4,1000))return false;w[0]={0x9c,0x6b6ee7u};n=1;return true;
    case 600: if(!domain(v,w,cap,n,1,4,1000))return false;w[0]={0x9c,0x6ee76bu};n=1;return true;
    default:break;}
    return pole<0x9c,true,4,1000>(v,w,cap,n);
}
inline bool encode_Pre_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 9059: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0x2ae025u};w[1]={0x5c,0xd51fdbu};n=2;return true;
    case 9058: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0x2ad9a5u};w[1]={0x5c,0xd5265bu};n=2;return true;
    default:break;}
    return eq_mid<0x5b,0x5c>(v,w,cap,n);
}
inline bool encode_Pre_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 0: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x008000u};w[1]={0x5a,0xff8000u};n=2;return true;
    case -1: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x007215u};w[1]={0x5a,0xff8debu};n=2;return true;
    default:break;}
    return db_gain<0x59,0x5a,-48,24>(v,w,cap,n);
}
inline bool encode_Pre_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 7: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x760000u};w[1]={0x5e,0x8a0000u};n=2;return true;
    case 6: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x740000u};w[1]={0x5e,0x8c0000u};n=2;return true;
    default:break;}
    return eq_q<0x5d,0x5e>(v,w,cap,n);
}
inline bool encode_gate_off(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -52: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8e,0x0050c3u};n=1;return true;
    case -53: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8e,0x0047fbu};n=1;return true;
    default:break;}
    return db_threshold<0x8e>(v,w,cap,n);
}
inline bool encode_gate_on(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -55: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x00390au};n=1;return true;
    case -56: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x0032d6u};n=1;return true;
    default:break;}
    return db_threshold<0x8f>(v,w,cap,n);
}
inline bool encode_gate_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 400: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0xb0,0x7ffd42u};n=1;return true;
    case 300: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0xb0,0x7ffc58u};n=1;return true;
    default:break;}
    return release_ms<0xb0>(v,w,cap,n);
}
inline bool encode_highpass(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 5: if(!domain(v,w,cap,n,1,4,1000))return false;w[0]={0x9d,0x7fdaceu};n=1;return true;
    case 4: if(!domain(v,w,cap,n,1,4,1000))return false;w[0]={0x9d,0x7fe00du};n=1;return true;
    default:break;}
    return pole<0x9d,true,4,1000>(v,w,cap,n);
}
inline bool encode_EQ1_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 965: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x82adfcu};w[1]={0x62,0x7d5204u};n=2;return true;
    case 964: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x82acafu};w[1]={0x62,0x7d5351u};n=2;return true;
    default:break;}
    return eq_mid<0x61,0x62>(v,w,cap,n);
}
inline bool encode_EQ1_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 12: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x020100u};w[1]={0x60,0xfdff00u};n=2;return true;
    case 11: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x01c800u};w[1]={0x60,0xfe3800u};n=2;return true;
    default:break;}
    return db_gain<0x5f,0x60,-48,24>(v,w,cap,n);
}
inline bool encode_EQ1_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x100000u};w[1]={0x64,0xf00000u};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x040000u};w[1]={0x64,0xfc0000u};n=2;return true;
    default:break;}
    return eq_q<0x63,0x64>(v,w,cap,n);
}
inline bool encode_EQ2_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 5295: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0xa8,0xc800dcu};w[1]={0xa9,0x37ff24u};n=2;return true;
    case 5294: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0xa8,0xc7faacu};w[1]={0xa9,0x380554u};n=2;return true;
    default:break;}
    return eq_mid<0xa8,0xa9>(v,w,cap,n);
}
inline bool encode_EQ2_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 7: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0xa6,0x011f00u};w[1]={0xa7,0xfee100u};n=2;return true;
    case 6: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0xa6,0x010000u};w[1]={0xa7,0xff0000u};n=2;return true;
    default:break;}
    return db_gain<0xa6,0xa7,-48,24>(v,w,cap,n);
}
inline bool encode_EQ2_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0xaa,0x100000u};w[1]={0xab,0xf00000u};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0xaa,0x040000u};w[1]={0xab,0xfc0000u};n=2;return true;
    default:break;}
    return eq_q<0xaa,0xab>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,20> kMappings{{
    {"bus2","B2 Mix","",0,99,80,nullptr,0,&encode_bus2},
    {"preamp","Preamp","dB",-48,48,5,nullptr,0,&encode_preamp},
    {"out_level","Out Level","",0,99,40,nullptr,0,&encode_out_level},
    {"tube_bias","Tube Bias","",0,99,6,nullptr,0,&encode_tube_bias},
    {"pretrim","Pre Trim","dB",-24,0,0,nullptr,0,&encode_pretrim},
    {"prehigh","Pre High","Hz",4,1000,600,nullptr,0,&encode_prehigh},
    {"Pre_fc","Pre FC","Hz",0,9999,9058,nullptr,0,&encode_Pre_fc},
    {"Pre_gain","Pre Gain","dB",-48,24,-1,nullptr,0,&encode_Pre_gain},
    {"Pre_q","Pre Q","",1,18,6,nullptr,0,&encode_Pre_q},
    {"gate_off","Gate Off","dB",-96,0,-53,nullptr,0,&encode_gate_off},
    {"gate_on","Gate On","dB",-96,0,-56,nullptr,0,&encode_gate_on},
    {"gate_release","Gate Rel","ms",1,10000,300,nullptr,0,&encode_gate_release},
    {"highpass","High Pass","Hz",4,1000,4,nullptr,0,&encode_highpass},
    {"EQ1_fc","EQ1 FC","Hz",0,9999,964,nullptr,0,&encode_EQ1_fc},
    {"EQ1_gain","EQ1 Gain","dB",-48,24,11,nullptr,0,&encode_EQ1_gain},
    {"EQ1_q","EQ1 Q","",1,18,1,nullptr,0,&encode_EQ1_q},
    {"EQ2_fc","EQ2 FC","Hz",0,9999,5294,nullptr,0,&encode_EQ2_fc},
    {"EQ2_gain","EQ2 Gain","dB",-48,24,6,nullptr,0,&encode_EQ2_gain},
    {"EQ2_q","EQ2 Q","",1,18,1,nullptr,0,&encode_EQ2_q},
    {"lowpass","Low Pass","Hz",2000,15000,5000,nullptr,0,&filter_revision::guitar_lowpass}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"COUNTRIFIED","TEXAS DIRT","OL BLUESY","SINGING SOLO"}};
inline constexpr std::array<std::array<int,20>,4> kVariationDefaults{{
    {{80,5,40,6,0,600,9058,-1,6,-53,-56,300,4,964,11,1,5294,6,1,5000}},
    {{70,-8,82,8,-10,88,2661,8,6,-96,-96,70,88,100,8,7,3733,8,4,3500}},
    {{85,12,44,10,0,100,400,6,4,-72,-60,1,13,110,-2,5,2500,7,3,4500}},
    {{90,48,36,31,-2,125,898,24,4,-72,-55,2,13,9999,11,5,2500,5,3,4500}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom30 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 56: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x670000u};n=2;return true;
    case 55: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x6a0000u};n=2;return true;
    default:break;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_preamp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 6: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x70,0x010000u};n=1;return true;
    case 5: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x70,0x00e400u};n=1;return true;
    default:break;}
    return db_gain<0x70,0xff,-48,48>(v,w,cap,n);
}
inline bool encode_out_level(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 82: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x71,0x43f400u};n=1;return true;
    case 81: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x71,0x420600u};n=1;return true;
    default:break;}
    return nonlinear_level<0x71>(v,w,cap,n);
}
inline bool encode_pretrim(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return trim(v,w,cap,n);
}
inline bool encode_Pre_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 7090: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0xf68a77u};w[1]={0x5c,0x097589u};n=2;return true;
    case 7089: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0xf68392u};w[1]={0x5c,0x097c6eu};n=2;return true;
    default:break;}
    return eq_mid<0x5b,0x5c>(v,w,cap,n);
}
inline bool encode_Pre_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -24: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x000805u};w[1]={0x5a,0xfff7fbu};n=2;return true;
    case -25: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x000721u};w[1]={0x5a,0xfff8dfu};n=2;return true;
    default:break;}
    return db_gain<0x59,0x5a,-48,24>(v,w,cap,n);
}
inline bool encode_Pre_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x100000u};w[1]={0x5e,0xf00000u};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x040000u};w[1]={0x5e,0xfc0000u};n=2;return true;
    default:break;}
    return eq_q<0x5d,0x5e>(v,w,cap,n);
}
inline bool encode_ratio(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,0,34))return false;w[0]={0x8b,0x00745cu};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,0,34))return false;w[0]={0x8b,0x007fffu};n=1;return true;
    default:break;}
    return ratio_choice<true>(v,w,cap,n);
}
inline bool encode_threshold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -2: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x89,0x65ad00u};n=1;return true;
    case -3: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x89,0x5a9e00u};n=1;return true;
    default:break;}
    return db_threshold<0x89>(v,w,cap,n);
}
inline bool encode_gate_off(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -69: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8e,0x000b53u};n=1;return true;
    case -70: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8e,0x000a18u};n=1;return true;
    default:break;}
    return db_threshold<0x8e>(v,w,cap,n);
}
inline bool encode_gate_on(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -59: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x0023fdu};n=1;return true;
    case -60: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x002014u};n=1;return true;
    default:break;}
    return db_threshold<0x8f>(v,w,cap,n);
}
inline bool encode_gate_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 9: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0xb0,0x7f860au};n=1;return true;
    case 8: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0xb0,0x7f76cbu};n=1;return true;
    default:break;}
    return release_ms<0xb0>(v,w,cap,n);
}
inline bool encode_highpass(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 88: if(!domain(v,w,cap,n,1,4,1000))return false;w[0]={0x9d,0x7d96cbu};n=1;return true;
    case 74: if(!domain(v,w,cap,n,1,4,1000))return false;w[0]={0x9d,0x7df9dau};n=1;return true;
    default:break;}
    return pole<0x9d,true,4,1000>(v,w,cap,n);
}
inline bool encode_EQ1_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1112: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x838d4du};w[1]={0x62,0x7c72b3u};n=2;return true;
    case 1111: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x838ba3u};w[1]={0x62,0x7c745du};n=2;return true;
    default:break;}
    return eq_mid<0x61,0x62>(v,w,cap,n);
}
inline bool encode_EQ1_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x00a100u};w[1]={0x60,0xff5f00u};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x008f00u};w[1]={0x60,0xff7100u};n=2;return true;
    default:break;}
    return db_gain<0x5f,0x60,-48,24>(v,w,cap,n);
}
inline bool encode_EQ1_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 6: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x740000u};w[1]={0x64,0x8c0000u};n=2;return true;
    case 5: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x720000u};w[1]={0x64,0x8e0000u};n=2;return true;
    default:break;}
    return eq_q<0x63,0x64>(v,w,cap,n);
}
inline bool encode_EQ2_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2401: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0xa8,0x902211u};w[1]={0xa9,0x6fddefu};n=2;return true;
    case 2400: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0xa8,0x901eabu};w[1]={0xa9,0x6fe155u};n=2;return true;
    default:break;}
    return eq_mid<0xa8,0xa9>(v,w,cap,n);
}
inline bool encode_EQ2_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 13: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0xa6,0x023f00u};w[1]={0xa7,0xfdc100u};n=2;return true;
    case 12: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0xa6,0x020100u};w[1]={0xa7,0xfdff00u};n=2;return true;
    default:break;}
    return db_gain<0xa6,0xa7,-48,24>(v,w,cap,n);
}
inline bool encode_EQ2_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 3: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0xaa,0x400000u};w[1]={0xab,0xc00000u};n=2;return true;
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0xaa,0x100000u};w[1]={0xab,0xf00000u};n=2;return true;
    default:break;}
    return eq_q<0xaa,0xab>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,20> kMappings{{
    {"bus2","B2 Mix","",0,99,55,nullptr,0,&encode_bus2},
    {"preamp","Preamp","dB",-48,48,5,nullptr,0,&encode_preamp},
    {"out_level","Out Level","",0,99,81,nullptr,0,&encode_out_level},
    {"pretrim","Pre Trim","dB",-24,0,0,nullptr,0,&encode_pretrim},
    {"Pre_fc","Pre FC","Hz",0,9999,7089,nullptr,0,&encode_Pre_fc},
    {"Pre_gain","Pre Gain","dB",-48,24,-25,nullptr,0,&encode_Pre_gain},
    {"Pre_q","Pre Q","",1,18,1,nullptr,0,&encode_Pre_q},
    {"ratio","Ratio","",0,34,0,nullptr,0,&encode_ratio},
    {"threshold","Threshold","dB",-96,0,-3,nullptr,0,&encode_threshold},
    {"gate_off","Gate Off","dB",-96,0,-70,nullptr,0,&encode_gate_off},
    {"gate_on","Gate On","dB",-96,0,-60,nullptr,0,&encode_gate_on},
    {"gate_release","Gate Rel","ms",1,10000,8,nullptr,0,&encode_gate_release},
    {"highpass","High Pass","Hz",4,1000,74,nullptr,0,&encode_highpass},
    {"EQ1_fc","EQ1 FC","Hz",0,9999,1111,nullptr,0,&encode_EQ1_fc},
    {"EQ1_gain","EQ1 Gain","dB",-48,24,1,nullptr,0,&encode_EQ1_gain},
    {"EQ1_q","EQ1 Q","",1,18,5,nullptr,0,&encode_EQ1_q},
    {"EQ2_fc","EQ2 FC","Hz",0,9999,2400,nullptr,0,&encode_EQ2_fc},
    {"EQ2_gain","EQ2 Gain","dB",-48,24,12,nullptr,0,&encode_EQ2_gain},
    {"EQ2_q","EQ2 Q","",1,18,2,nullptr,0,&encode_EQ2_q},
    {"lowpass","Low Pass","Hz",2000,15000,6000,nullptr,0,&filter_revision::guitar_lowpass}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"CLEAN AMP","LEAD SUSTAIN","VINTAGE TUBES","PRACTICE AMP"}};
inline constexpr std::array<std::array<int,20>,4> kVariationDefaults{{
    {{55,5,81,0,7089,-25,1,0,-3,-70,-60,8,74,1111,1,5,2400,12,2,6000}},
    {{60,39,37,0,601,1,1,1,-2,-79,-56,5,37,120,1,5,1822,5,2,4500}},
    {{88,23,24,0,2598,-4,1,1,-2,-76,-63,12,4,191,-2,5,1800,20,1,3500}},
    {{88,33,42,-17,2265,-7,2,1,-1,-69,-60,2,1000,307,-5,10,1822,17,1,6000}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom43 {
inline bool encode_threshold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -69: if(!domain(v,w,cap,n,2,-96,0))return false;w[0]={0x89,0x000b53u};w[1]={0x8e,0x058131u};n=2;return true;
    case -70: if(!domain(v,w,cap,n,2,-96,0))return false;w[0]={0x89,0x000a18u};w[1]={0x8e,0x062d23u};n=2;return true;
    default:break;}
    return expander_threshold(v,w,cap,n);
}
inline bool encode_attack(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 100: if(!domain(v,w,cap,n,1,50,100000))return false;w[0]={0x8c,0x551f70u};n=1;return true;
    case 50: if(!domain(v,w,cap,n,1,50,100000))return false;w[0]={0x8c,0x2a3ee0u};n=1;return true;
    default:break;}
    return dynamics_time_us<0x8c,50,100000>(v,w,cap,n);
}
inline bool encode_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 80: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7ff248u};n=1;return true;
    case 70: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7ff052u};n=1;return true;
    default:break;}
    return release_ms<0x8d>(v,w,cap,n);
}
inline bool encode_hold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x91,0x0234f7u};n=1;return true;
    case 1: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x91,0x0469eeu};n=1;return true;
    default:break;}
    return inverse_time_ms<0x91>(v,w,cap,n);
}
inline bool encode_eq_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0xa0,0x008f00u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0xa0,0x008000u};n=1;return true;
    default:break;}
    return db_gain<0xa0,0xff,-48,48>(v,w,cap,n);
}
inline bool encode_highpass(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1000: if(!domain(v,w,cap,n,1,4,8000))return false;w[0]={0x67,0x18866au};n=1;return true;
    case 850: if(!domain(v,w,cap,n,1,4,8000))return false;w[0]={0x67,0x14ebd6u};n=1;return true;
    default:break;}
    return filter_revision::detector_highpass<0x67>(v,w,cap,n);
}
inline bool encode_mask(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,0,1))return false;w[0]={0xaa,0x7fffffu};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,0,1))return false;w[0]={0xaa,0x000000u};n=1;return true;
    default:break;}
    return mask_switch(v,w,cap,n);
}
inline bool encode_trig_time(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x94,0x0234f7u};n=1;return true;
    case 1: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x94,0x0469eeu};n=1;return true;
    default:break;}
    return inverse_time_ms<0x94>(v,w,cap,n);
}
inline bool encode_mask_thresh(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -95: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x00008fu};n=1;return true;
    case -96: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x000080u};n=1;return true;
    default:break;}
    return db_threshold<0x8f>(v,w,cap,n);
}
inline bool encode_out_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x8a,0x008f00u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x8a,0x008000u};n=1;return true;
    default:break;}
    return db_gain<0x8a,0xff,-48,48>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,11> kMappings{{
    {"threshold","Threshold","dB",-96,0,-70,nullptr,0,&encode_threshold},
    {"attack","Attack","us",50,100000,50,nullptr,0,&encode_attack},
    {"release","Release","ms",1,10000,70,nullptr,0,&encode_release},
    {"hold","Hold","ms",1,10000,1,nullptr,0,&encode_hold},
    {"eq_gain","EQ Gain","dB",-48,48,0,nullptr,0,&encode_eq_gain},
    {"highpass","High Pass","Hz",4,8000,850,nullptr,0,&encode_highpass},
    {"mask","Trig Mask","",0,1,0,nullptr,0,&encode_mask},
    {"trig_time","Trig Time","ms",1,10000,1,nullptr,0,&encode_trig_time},
    {"mask_thresh","Mask Thrs","dB",-96,0,-96,nullptr,0,&encode_mask_thresh},
    {"out_gain","Out Gain","dB",-48,48,0,nullptr,0,&encode_out_gain},
    {"lowpass","Low Pass","Hz",100,15000,15000,nullptr,0,&filter_revision::detector_lowpass<0x57>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"NOISE GATE","MORE DYNAMICS","HYPER DYNAMICS","GUITAR EXPANDER"}};
inline constexpr std::array<std::array<int,11>,4> kVariationDefaults{{
    {{-70,50,70,1,0,850,0,1,-96,0,15000}},
    {{-20,50,700,1,0,4,0,1,-96,0,15000}},
    {{-20,1000,1,1,0,4,0,1,-96,0,15000}},
    {{-20,50,1000,1,0,4,0,1,0,0,15000}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom44 {
inline bool encode_threshold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -63: if(!domain(v,w,cap,n,2,-96,0))return false;w[0]={0x89,0x0016a7u};w[1]={0x8e,0x02c244u};n=2;return true;
    case -64: if(!domain(v,w,cap,n,2,-96,0))return false;w[0]={0x89,0x001430u};w[1]={0x8e,0x031872u};n=2;return true;
    default:break;}
    return expander_threshold(v,w,cap,n);
}
inline bool encode_attack(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 6000: if(!domain(v,w,cap,n,1,50,100000))return false;w[0]={0x8c,0x7f490fu};n=1;return true;
    case 5000: if(!domain(v,w,cap,n,1,50,100000))return false;w[0]={0x8c,0x7f2478u};n=1;return true;
    default:break;}
    return dynamics_time_us<0x8c,50,100000>(v,w,cap,n);
}
inline bool encode_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 50: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7fea0cu};n=1;return true;
    case 40: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7fe48fu};n=1;return true;
    default:break;}
    return release_ms<0x8d>(v,w,cap,n);
}
inline bool encode_hold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x91,0x0234f7u};n=1;return true;
    case 1: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x91,0x0469eeu};n=1;return true;
    default:break;}
    return inverse_time_ms<0x91>(v,w,cap,n);
}
inline bool encode_eq_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0xa0,0x008f00u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0xa0,0x008000u};n=1;return true;
    default:break;}
    return db_gain<0xa0,0xff,-48,48>(v,w,cap,n);
}
inline bool encode_highpass(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 5: if(!domain(v,w,cap,n,1,4,8000))return false;w[0]={0x67,0x002631u};n=1;return true;
    case 4: if(!domain(v,w,cap,n,1,4,8000))return false;w[0]={0x67,0x00201eu};n=1;return true;
    default:break;}
    return filter_revision::detector_highpass<0x67>(v,w,cap,n);
}
inline bool encode_lowpass(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1700: if(!domain(v,w,cap,n,1,100,15000))return false;w[0]={0x57,0x25ec9au};n=1;return true;
    case 1400: if(!domain(v,w,cap,n,1,100,15000))return false;w[0]={0x57,0x20d48au};n=1;return true;
    default:break;}
    return filter_revision::detector_lowpass<0x57>(v,w,cap,n);
}
inline bool encode_mask(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,0,1))return false;w[0]={0xaa,0x7fffffu};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,0,1))return false;w[0]={0xaa,0x000000u};n=1;return true;
    default:break;}
    return mask_switch(v,w,cap,n);
}
inline bool encode_trig_time(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x94,0x0234f7u};n=1;return true;
    case 1: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x94,0x0469eeu};n=1;return true;
    default:break;}
    return inverse_time_ms<0x94>(v,w,cap,n);
}
inline bool encode_mask_thresh(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -95: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x00008fu};n=1;return true;
    case -96: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x000080u};n=1;return true;
    default:break;}
    return db_threshold<0x8f>(v,w,cap,n);
}
inline bool encode_out_mix(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 52: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x72,0x5e5700u};w[1]={0x71,0x568100u};n=2;return true;
    case 51: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x72,0x5d4300u};w[1]={0x71,0x57aa00u};n=2;return true;
    default:break;}
    return batch01::panmix<0x72,0x71>(v,w,cap,n);
}
inline bool encode_out_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x8a,0x00a100u};n=1;return true;
    case 1: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x8a,0x008f00u};n=1;return true;
    default:break;}
    return db_gain<0x8a,0xff,-48,48>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,12> kMappings{{
    {"threshold","Threshold","dB",-96,0,-64,nullptr,0,&encode_threshold},
    {"attack","Attack","us",50,100000,5000,nullptr,0,&encode_attack},
    {"release","Release","ms",1,10000,40,nullptr,0,&encode_release},
    {"hold","Hold","ms",1,10000,1,nullptr,0,&encode_hold},
    {"eq_gain","EQ Gain","dB",-48,48,0,nullptr,0,&encode_eq_gain},
    {"highpass","High Pass","Hz",4,8000,4,nullptr,0,&encode_highpass},
    {"lowpass","Low Pass","Hz",100,15000,1400,nullptr,0,&encode_lowpass},
    {"mask","Trig Mask","",0,1,0,nullptr,0,&encode_mask},
    {"trig_time","Trig Time","ms",1,10000,1,nullptr,0,&encode_trig_time},
    {"mask_thresh","Mask Thrs","dB",-96,0,-96,nullptr,0,&encode_mask_thresh},
    {"out_mix","Out Mix","",0,99,51,nullptr,0,&encode_out_mix},
    {"out_gain","Out Gain","dB",-48,48,1,nullptr,0,&encode_out_gain}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"TRIGGER GATE","PAD SHAPER","NO MIX TRIGGER","NO MIX SHAPER"}};
inline constexpr std::array<std::array<int,12>,4> kVariationDefaults{{
    {{-64,5000,40,1,0,4,1400,0,1,-96,51,1}},
    {{-33,100000,50,1,0,4,100,0,1,-96,51,1}},
    {{-66,5000,1,1,0,4,100,0,1,-96,0,1}},
    {{-32,100000,50,1,0,4,100,0,1,-96,0,1}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom45 {
inline bool encode_ratio(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 24: if(!domain(v,w,cap,n,1,0,34))return false;w[0]={0x8b,0x001249u};n=1;return true;
    default:break;}
    return ratio_choice<true>(v,w,cap,n);
}
inline bool encode_threshold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -37: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x89,0x01c800u};n=1;return true;
    case -38: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x89,0x019600u};n=1;return true;
    default:break;}
    return db_threshold<0x89>(v,w,cap,n);
}
inline bool encode_attack(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 30000: if(!domain(v,w,cap,n,1,50,100000))return false;w[0]={0x8c,0x7fdb6au};n=1;return true;
    case 20000: if(!domain(v,w,cap,n,1,50,100000))return false;w[0]={0x8c,0x7fc91eu};n=1;return true;
    default:break;}
    return dynamics_time_us<0x8c,50,100000>(v,w,cap,n);
}
inline bool encode_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7ddb2cu};n=1;return true;
    case 1: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7bb658u};n=1;return true;
    default:break;}
    return release_ms<0x8d>(v,w,cap,n);
}
inline bool encode_bass_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 501: if(!domain(v,w,cap,n,2,0,1000))return false;w[0]={0x57,0x7322feu};w[1]={0x58,0x8cdd02u};n=2;return true;
    case 500: if(!domain(v,w,cap,n,2,0,1000))return false;w[0]={0x57,0x732964u};w[1]={0x58,0x8cd69cu};n=2;return true;
    default:break;}
    return eq_bass<0x57,0x58>(v,w,cap,n);
}
inline bool encode_bass_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x56,0x008f00u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x56,0x008000u};n=1;return true;
    default:break;}
    return db_gain<0x56,0xff,-48,24>(v,w,cap,n);
}
inline bool encode_treble_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,15))return false;w[0]={0x67,0x52d1d1u};w[1]={0x68,0xad2e2fu};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,15))return false;w[0]={0x67,0x677995u};w[1]={0x68,0x98866bu};n=2;return true;
    default:break;}
    return treble_freq(v,w,cap,n);
}
inline bool encode_treble_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x65,0x008f00u};w[1]={0x66,0xff7100u};n=2;return true;
    case 0: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x65,0x008000u};w[1]={0x66,0xff8000u};n=2;return true;
    default:break;}
    return db_gain<0x65,0x66,-48,24>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,8> kMappings{{
    {"ratio","Ratio","",0,34,24,nullptr,0,&encode_ratio},
    {"threshold","Threshold","dB",-96,0,-38,nullptr,0,&encode_threshold},
    {"attack","Attack","us",50,100000,20000,nullptr,0,&encode_attack},
    {"release","Release","ms",1,10000,1,nullptr,0,&encode_release},
    {"bass_fc","Bass FC","Hz",0,1000,500,nullptr,0,&encode_bass_fc},
    {"bass_gain","Bass Gain","dB",-48,24,0,nullptr,0,&encode_bass_gain},
    {"treble_fc","Treble FC","kHz",1,15,1,nullptr,0,&encode_treble_fc},
    {"treble_gain","Treble Gain","dB",-48,24,0,nullptr,0,&encode_treble_gain}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"VOC SMOOTHER","REVERB SMOOTHER","GTR SMOOTHER","ULTRA SQUASH"}};
inline constexpr std::array<std::array<int,8>,4> kVariationDefaults{{
    {{24,-38,20000,1,500,0,1,0}},
    {{10,-13,8000,400,500,0,1,0}},
    {{10,-28,100000,1,500,0,1,0}},
    {{34,-24,14000,50,500,0,1,0}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom46 {
inline bool encode_out_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 0: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x8a,0x008000u};n=1;return true;
    default:break;}
    return db_gain<0x8a,0xff,-48,48>(v,w,cap,n);
}
inline bool encode_ratio(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 28: if(!domain(v,w,cap,n,1,0,34))return false;w[0]={0x8b,0x088888u};n=1;return true;
    case 27: if(!domain(v,w,cap,n,1,0,34))return false;w[0]={0x8b,0x0cccccu};n=1;return true;
    default:break;}
    return ratio_choice<false>(v,w,cap,n);
}
inline bool encode_threshold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -35: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x89,0x023f00u};n=1;return true;
    case -36: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x89,0x020100u};n=1;return true;
    default:break;}
    return db_threshold<0x89>(v,w,cap,n);
}
inline bool encode_attack(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 3000: if(!domain(v,w,cap,n,1,50,100000))return false;w[0]={0x8c,0x7e921eu};n=1;return true;
    case 2000: if(!domain(v,w,cap,n,1,50,100000))return false;w[0]={0x8c,0x7ddb2cu};n=1;return true;
    default:break;}
    return dynamics_time_us<0x8c,50,100000>(v,w,cap,n);
}
inline bool encode_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 8: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7f76cbu};n=1;return true;
    case 7: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7f6332u};n=1;return true;
    default:break;}
    return release_ms<0x8d>(v,w,cap,n);
}
inline bool encode_gate_off(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -64: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8e,0x001430u};n=1;return true;
    case -65: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8e,0x0011feu};n=1;return true;
    default:break;}
    return db_threshold<0x8e>(v,w,cap,n);
}
inline bool encode_gate_on(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -59: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x0023fdu};n=1;return true;
    case -60: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x002014u};n=1;return true;
    default:break;}
    return db_threshold<0x8f>(v,w,cap,n);
}
inline bool encode_bass_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return eq_bass<0x57,0x58>(v,w,cap,n);
}
inline bool encode_bass_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -47: if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x56,0x00008fu};n=1;return true;
    case -48: if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x56,0x000080u};n=1;return true;
    default:break;}
    return db_gain<0x56,0xff,-48,24>(v,w,cap,n);
}
inline bool encode_Mid1_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 3708: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0xa54a31u};w[1]={0x5c,0x5ab5cfu};n=2;return true;
    case 3707: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0xa5454fu};w[1]={0x5c,0x5abab1u};n=2;return true;
    default:break;}
    return eq_mid<0x5b,0x5c>(v,w,cap,n);
}
inline bool encode_Mid1_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -47: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x00008fu};w[1]={0x5a,0xffff71u};n=2;return true;
    case -48: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x000080u};w[1]={0x5a,0xffff80u};n=2;return true;
    default:break;}
    return db_gain<0x59,0x5a,-48,24>(v,w,cap,n);
}
inline bool encode_Mid1_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x100000u};w[1]={0x5e,0xf00000u};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x040000u};w[1]={0x5e,0xfc0000u};n=2;return true;
    default:break;}
    return eq_q<0x5d,0x5e>(v,w,cap,n);
}
inline bool encode_Mid2_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 5192: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0xc58361u};w[1]={0x62,0x3a7c9fu};n=2;return true;
    case 5191: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0xc57d30u};w[1]={0x62,0x3a82d0u};n=2;return true;
    default:break;}
    return eq_mid<0x61,0x62>(v,w,cap,n);
}
inline bool encode_Mid2_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x008f00u};w[1]={0x60,0xff7100u};n=2;return true;
    case 0: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x008000u};w[1]={0x60,0xff8000u};n=2;return true;
    default:break;}
    return db_gain<0x5f,0x60,-48,24>(v,w,cap,n);
}
inline bool encode_Mid2_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x100000u};w[1]={0x64,0xf00000u};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x040000u};w[1]={0x64,0xfc0000u};n=2;return true;
    default:break;}
    return eq_q<0x63,0x64>(v,w,cap,n);
}
inline bool encode_treble_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 13: if(!domain(v,w,cap,n,2,1,15))return false;w[0]={0x67,0xaae133u};w[1]={0x68,0x551ecdu};n=2;return true;
    case 12: if(!domain(v,w,cap,n,2,1,15))return false;w[0]={0x67,0xbd26c6u};w[1]={0x68,0x42d93au};n=2;return true;
    default:break;}
    return treble_freq(v,w,cap,n);
}
inline bool encode_treble_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return db_gain<0x65,0x66,-48,24>(v,w,cap,n);
}
inline bool encode_trim(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -5: if(!domain(v,w,cap,n,1,-48,0))return false;w[0]={0x69,0x47fb00u};n=1;return true;
    case -6: if(!domain(v,w,cap,n,1,-48,0))return false;w[0]={0x69,0x402800u};n=1;return true;
    default:break;}
    return trim(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,19> kMappings{{
    {"out_gain","Out Gain","dB",-48,48,0,nullptr,0,&encode_out_gain},
    {"ratio","Ratio","",0,34,27,nullptr,0,&encode_ratio},
    {"threshold","Threshold","dB",-96,0,-36,nullptr,0,&encode_threshold},
    {"attack","Attack","us",50,100000,2000,nullptr,0,&encode_attack},
    {"release","Release","ms",1,10000,7,nullptr,0,&encode_release},
    {"gate_off","Gate Off","dB",-96,0,-65,nullptr,0,&encode_gate_off},
    {"gate_on","Gate On","dB",-96,0,-60,nullptr,0,&encode_gate_on},
    {"bass_fc","Bass FC","Hz",0,1000,1000,nullptr,0,&encode_bass_fc},
    {"bass_gain","Bass Gain","dB",-48,24,-48,nullptr,0,&encode_bass_gain},
    {"Mid1_fc","Mid1 FC","Hz",0,9999,3707,nullptr,0,&encode_Mid1_fc},
    {"Mid1_gain","Mid1 Gain","dB",-48,24,-48,nullptr,0,&encode_Mid1_gain},
    {"Mid1_q","Mid1 Q","",1,18,1,nullptr,0,&encode_Mid1_q},
    {"Mid2_fc","Mid2 FC","Hz",0,9999,5191,nullptr,0,&encode_Mid2_fc},
    {"Mid2_gain","Mid2 Gain","dB",-48,24,0,nullptr,0,&encode_Mid2_gain},
    {"Mid2_q","Mid2 Q","",1,18,1,nullptr,0,&encode_Mid2_q},
    {"treble_fc","Treble FC","kHz",1,15,12,nullptr,0,&encode_treble_fc},
    {"treble_gain","Treble Gain","dB",-48,24,24,nullptr,0,&encode_treble_gain},
    {"trim","EQ Trim","dB",-48,0,-6,nullptr,0,&encode_trim},
    {"highpass","High Pass","Hz",4,8000,8000,nullptr,0,&filter_revision::detector_highpass<0xa0>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"HEAVY DE-ESSER","MILD DE-ESSER","MIDRANGE STRESS","MALE DE-ESSER"}};
inline constexpr std::array<std::array<int,19>,4> kVariationDefaults{{
    {{0,27,-36,2000,7,-65,-60,1000,-48,3707,-48,1,5191,0,1,12,24,-6,8000}},
    {{0,23,-29,50,14,-96,-96,500,-48,1000,-48,1,9019,24,1,15,20,-10,8000}},
    {{0,21,-37,10000,100,-65,-60,80,0,3466,13,3,2000,0,1,10,0,-6,4}},
    {{0,21,-20,10000,100,-65,-60,100,0,1000,0,1,7000,24,1,10,3,-6,44}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom47 {
inline bool encode_out_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 0: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0x8a,0x008000u};n=1;return true;
    default:break;}
    return db_gain<0x8a,0xff,-48,48>(v,w,cap,n);
}
inline bool encode_out_mix(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 51: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x72,0x5c2c00u};w[1]={0x71,0x58d000u};n=2;return true;
    case 50: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x72,0x5b1100u};w[1]={0x71,0x59f200u};n=2;return true;
    default:break;}
    return batch01::panmix<0x72,0x71>(v,w,cap,n);
}
inline bool encode_threshold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -49: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x89,0x007215u};n=1;return true;
    case -50: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x89,0x0065adu};n=1;return true;
    default:break;}
    return db_threshold<0x89>(v,w,cap,n);
}
inline bool encode_attack(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 90000: if(!domain(v,w,cap,n,1,50,100000))return false;w[0]={0x8c,0x7ff3ceu};n=1;return true;
    case 80000: if(!domain(v,w,cap,n,1,50,100000))return false;w[0]={0x8c,0x7ff248u};n=1;return true;
    default:break;}
    return dynamics_time_us<0x8c,50,100000>(v,w,cap,n);
}
inline bool encode_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 100: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7ff506u};n=1;return true;
    case 90: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7ff3ceu};n=1;return true;
    default:break;}
    return release_ms<0x8d>(v,w,cap,n);
}
inline bool encode_gate_on(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -95: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x00008fu};n=1;return true;
    case -96: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x8f,0x000080u};n=1;return true;
    default:break;}
    return db_threshold<0x8f>(v,w,cap,n);
}
inline bool encode_bass_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 501: if(!domain(v,w,cap,n,2,0,1000))return false;w[0]={0x57,0x7322feu};w[1]={0x58,0x8cdd02u};n=2;return true;
    case 500: if(!domain(v,w,cap,n,2,0,1000))return false;w[0]={0x57,0x732964u};w[1]={0x58,0x8cd69cu};n=2;return true;
    default:break;}
    return eq_bass<0x57,0x58>(v,w,cap,n);
}
inline bool encode_bass_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x56,0x008f00u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x56,0x008000u};n=1;return true;
    default:break;}
    return db_gain<0x56,0xff,-48,24>(v,w,cap,n);
}
inline bool encode_Mid1_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1001: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0x82dcceu};w[1]={0x5c,0x7d2332u};n=2;return true;
    case 1000: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0x82db81u};w[1]={0x5c,0x7d247fu};n=2;return true;
    default:break;}
    return eq_mid<0x5b,0x5c>(v,w,cap,n);
}
inline bool encode_Mid1_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x008f00u};w[1]={0x5a,0xff7100u};n=2;return true;
    case 0: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x008000u};w[1]={0x5a,0xff8000u};n=2;return true;
    default:break;}
    return db_gain<0x59,0x5a,-48,24>(v,w,cap,n);
}
inline bool encode_Mid1_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x100000u};w[1]={0x5e,0xf00000u};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x040000u};w[1]={0x5e,0xfc0000u};n=2;return true;
    default:break;}
    return eq_q<0x5d,0x5e>(v,w,cap,n);
}
inline bool encode_Mid2_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2001: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x8b472du};w[1]={0x62,0x74b8d3u};n=2;return true;
    case 2000: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x8b4473u};w[1]={0x62,0x74bb8du};n=2;return true;
    default:break;}
    return eq_mid<0x61,0x62>(v,w,cap,n);
}
inline bool encode_Mid2_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x008f00u};w[1]={0x60,0xff7100u};n=2;return true;
    case 0: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x008000u};w[1]={0x60,0xff8000u};n=2;return true;
    default:break;}
    return db_gain<0x5f,0x60,-48,24>(v,w,cap,n);
}
inline bool encode_Mid2_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x100000u};w[1]={0x64,0xf00000u};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x040000u};w[1]={0x64,0xfc0000u};n=2;return true;
    default:break;}
    return eq_q<0x63,0x64>(v,w,cap,n);
}
inline bool encode_treble_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,15))return false;w[0]={0x67,0x52d1d1u};w[1]={0x68,0xad2e2fu};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,15))return false;w[0]={0x67,0x677995u};w[1]={0x68,0x98866bu};n=2;return true;
    default:break;}
    return treble_freq(v,w,cap,n);
}
inline bool encode_treble_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x65,0x008f00u};w[1]={0x66,0xff7100u};n=2;return true;
    case 0: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x65,0x008000u};w[1]={0x66,0xff8000u};n=2;return true;
    default:break;}
    return db_gain<0x65,0x66,-48,24>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,17> kMappings{{
    {"out_gain","Out Gain","dB",-48,48,0,nullptr,0,&encode_out_gain},
    {"out_mix","Out Mix","",0,99,50,nullptr,0,&encode_out_mix},
    {"threshold","Threshold","dB",-96,0,-50,nullptr,0,&encode_threshold},
    {"attack","Attack","us",50,100000,80000,nullptr,0,&encode_attack},
    {"release","Release","ms",1,10000,90,nullptr,0,&encode_release},
    {"gate_on","Gate On","dB",-96,0,-96,nullptr,0,&encode_gate_on},
    {"bass_fc","Bass FC","Hz",0,1000,500,nullptr,0,&encode_bass_fc},
    {"bass_gain","Bass Gain","dB",-48,24,0,nullptr,0,&encode_bass_gain},
    {"Mid1_fc","Mid1 FC","Hz",0,9999,1000,nullptr,0,&encode_Mid1_fc},
    {"Mid1_gain","Mid1 Gain","dB",-48,24,0,nullptr,0,&encode_Mid1_gain},
    {"Mid1_q","Mid1 Q","",1,18,1,nullptr,0,&encode_Mid1_q},
    {"Mid2_fc","Mid2 FC","Hz",0,9999,2000,nullptr,0,&encode_Mid2_fc},
    {"Mid2_gain","Mid2 Gain","dB",-48,24,0,nullptr,0,&encode_Mid2_gain},
    {"Mid2_q","Mid2 Q","",1,18,1,nullptr,0,&encode_Mid2_q},
    {"treble_fc","Treble FC","kHz",1,15,1,nullptr,0,&encode_treble_fc},
    {"treble_gain","Treble Gain","dB",-48,24,0,nullptr,0,&encode_treble_gain},
    {"highpass","High Pass","Hz",4,8000,4,nullptr,0,&filter_revision::detector_highpass<0xa0>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"HEAVY","LIGHT","SLOW","FAST"}};
inline constexpr std::array<std::array<int,17>,4> kVariationDefaults{{
    {{0,50,-50,80000,90,-96,500,0,1000,0,1,2000,0,1,1,0,4}},
    {{0,50,-50,80000,90,-96,500,0,1000,0,1,2000,0,1,1,0,4}},
    {{0,50,-50,9000,1900,-96,500,0,1000,0,1,2000,0,1,1,0,4}},
    {{0,50,-44,3000,40,-96,1000,-48,1000,0,1,2000,0,1,1,0,4}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom48 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 69: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x430000u};n=2;return true;
    case 68: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x450000u};n=2;return true;
    default:break;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_bus3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x019500u};w[1]={0x79,0x7ffc00u};n=2;return true;
    case 0: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x000000u};w[1]={0x79,0x7fff00u};n=2;return true;
    default:break;}
    return batch01::panmix<0x78,0x79>(v,w,cap,n);
}
inline bool encode_highpass(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 250: if(!domain(v,w,cap,n,1,4,8000))return false;w[0]={0x67,0x06955eu};n=1;return true;
    case 210: if(!domain(v,w,cap,n,1,4,8000))return false;w[0]={0x67,0x058ef2u};n=1;return true;
    default:break;}
    return filter_revision::detector_highpass<0x67>(v,w,cap,n);
}
inline bool encode_filter_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0xa0,0x00a100u};n=1;return true;
    case 1: if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0xa0,0x008f00u};n=1;return true;
    default:break;}
    return db_gain<0xa0,0xff,-48,48>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,5> kMappings{{
    {"bus2","B2 Mix","",0,99,68,nullptr,0,&encode_bus2},
    {"bus3","B3 Mix","",0,99,0,nullptr,0,&encode_bus3},
    {"highpass","High Pass","Hz",4,8000,210,nullptr,0,&encode_highpass},
    {"filter_gain","Filt Gain","dB",-48,48,1,nullptr,0,&encode_filter_gain},
    {"lowpass","Low Pass","Hz",100,15000,15000,nullptr,0,&filter_revision::detector_lowpass<0x57>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"LOW CUT","HI CUT","PHONE","INTERCOM"}};
inline constexpr std::array<std::array<int,5>,4> kVariationDefaults{{
    {{68,0,210,1,15000}},
    {{56,0,4,-1,6725}},
    {{60,0,600,0,5650}},
    {{72,0,420,9,11000}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom49 {
inline bool encode_bass_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 100: if(!domain(v,w,cap,n,2,0,1000))return false;w[0]={0x57,0x7d5e06u};w[1]={0x58,0x82a1fau};n=2;return true;
    default:break;}
    return eq_bass<0x57,0x58>(v,w,cap,n);
}
inline bool encode_bass_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 4: if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x56,0x00cb00u};n=1;return true;
    case 3: if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x56,0x00b500u};n=1;return true;
    default:break;}
    return db_gain<0x56,0xff,-48,24>(v,w,cap,n);
}
inline bool encode_Mid1_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 701: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0x816f55u};w[1]={0x5c,0x7e90abu};n=2;return true;
    case 700: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0x816e67u};w[1]={0x5c,0x7e9199u};n=2;return true;
    default:break;}
    return eq_mid<0x5b,0x5c>(v,w,cap,n);
}
inline bool encode_Mid1_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -2: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x0065adu};w[1]={0x5a,0xff9a53u};n=2;return true;
    case -3: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x005a9eu};w[1]={0x5a,0xffa562u};n=2;return true;
    default:break;}
    return db_gain<0x59,0x5a,-48,24>(v,w,cap,n);
}
inline bool encode_Mid1_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x100000u};w[1]={0x5e,0xf00000u};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x040000u};w[1]={0x5e,0xfc0000u};n=2;return true;
    default:break;}
    return eq_q<0x5d,0x5e>(v,w,cap,n);
}
inline bool encode_Mid2_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1001: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x82dcceu};w[1]={0x62,0x7d2332u};n=2;return true;
    case 1000: if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x82db81u};w[1]={0x62,0x7d247fu};n=2;return true;
    default:break;}
    return eq_mid<0x61,0x62>(v,w,cap,n);
}
inline bool encode_Mid2_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -1: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x007215u};w[1]={0x60,0xff8debu};n=2;return true;
    case -2: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x0065adu};w[1]={0x60,0xff9a53u};n=2;return true;
    default:break;}
    return db_gain<0x5f,0x60,-48,24>(v,w,cap,n);
}
inline bool encode_Mid2_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x100000u};w[1]={0x64,0xf00000u};n=2;return true;
    case 1: if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x040000u};w[1]={0x64,0xfc0000u};n=2;return true;
    default:break;}
    return eq_q<0x63,0x64>(v,w,cap,n);
}
inline bool encode_treble_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 12: if(!domain(v,w,cap,n,2,1,15))return false;w[0]={0x67,0xbd26c6u};w[1]={0x68,0x42d93au};n=2;return true;
    case 11: if(!domain(v,w,cap,n,2,1,15))return false;w[0]={0x67,0xcd81d6u};w[1]={0x68,0x327e2au};n=2;return true;
    default:break;}
    return treble_freq(v,w,cap,n);
}
inline bool encode_treble_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 5: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x65,0x00e400u};w[1]={0x66,0xff1c00u};n=2;return true;
    case 4: if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x65,0x00cb00u};w[1]={0x66,0xff3500u};n=2;return true;
    default:break;}
    return db_gain<0x65,0x66,-48,24>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,10> kMappings{{
    {"bass_fc","Bass FC","Hz",0,1000,100,nullptr,0,&encode_bass_fc},
    {"bass_gain","Bass Gain","dB",-48,24,3,nullptr,0,&encode_bass_gain},
    {"Mid1_fc","Mid1 FC","Hz",0,9999,700,nullptr,0,&encode_Mid1_fc},
    {"Mid1_gain","Mid1 Gain","dB",-48,24,-3,nullptr,0,&encode_Mid1_gain},
    {"Mid1_q","Mid1 Q","",1,18,1,nullptr,0,&encode_Mid1_q},
    {"Mid2_fc","Mid2 FC","Hz",0,9999,1000,nullptr,0,&encode_Mid2_fc},
    {"Mid2_gain","Mid2 Gain","dB",-48,24,-2,nullptr,0,&encode_Mid2_gain},
    {"Mid2_q","Mid2 Q","",1,18,1,nullptr,0,&encode_Mid2_q},
    {"treble_fc","Treble FC","kHz",1,15,11,nullptr,0,&encode_treble_fc},
    {"treble_gain","Treble Gain","dB",-48,24,4,nullptr,0,&encode_treble_gain}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"LA CURVE","HYPED VOCALS","BASS BOOST","ASR SWEETENER"}};
inline constexpr std::array<std::array<int,10>,4> kVariationDefaults{{
    {{100,3,700,-3,1,1000,-2,1,11,4}},
    {{40,3,300,0,1,2790,-8,2,7,7}},
    {{150,6,300,0,1,1000,-4,1,12,4}},
    {{50,1,220,2,1,7054,3,1,14,2}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}
} // namespace trollfx::es5510::batch04

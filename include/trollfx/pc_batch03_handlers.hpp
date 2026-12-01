// SPDX-License-Identifier: GPL-3.0-only
// Batch 03 listening mappings; original ES5510 processing.
// Direct destinations and observed anchors; other conversions provisional.
#pragma once
#include "trollfx/pc_batch03_shared_handlers.hpp"
namespace trollfx::es5510::batch03 {
inline constexpr std::array<unsigned,48> kThresholdHigh{{0x0080u,0x008fu,0x00a1u,0x00b5u,0x00cbu,0x00e4u,0x0100u,0x011fu,0x0143u,0x016au,0x0196u,0x01c8u,0x0201u,0x023fu,0x0286u,0x02d4u,0x032du,0x0390u,0x0402u,0x047fu,0x050cu,0x05a9u,0x065au,0x0721u,0x0805u,0x08ffu,0x0a18u,0x0b53u,0x0cb5u,0x0e42u,0x100au,0x11feu,0x1430u,0x16a7u,0x196bu,0x1c85u,0x2014u,0x23fdu,0x2861u,0x2d4fu,0x32d6u,0x390au,0x4028u,0x47fbu,0x50c3u,0x5a9eu,0x65adu,0x7215u}};
template<unsigned Gpr>
inline bool threshold(int db,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(db,w,cap,n,1,-96,0))return false;
    const auto c=db==0?32767u:db>=-48?kThresholdHigh[db+48]:unsigned(std::lround(128.0*std::pow(10.0,(db+48)/20.0)));
    w[0]={Gpr,c<<8};n=1;return true;
}
template<unsigned Gpr>
inline bool env_level(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;
    constexpr int x[]={0,1,20,21,30,31,33,34,45,46,60,61,62,63,64,67,68,70,71,74,75,76,80,81,82,83,84,85,86,99};
    constexpr unsigned y[]={0,11,425,476,1268,1343,1596,1690,3784,4008,7771,7997,8231,8719,8973,10068,10362,11297,11627,13045,13426,13818,16423,16902,17396,17904,18965,19519,20089,32767};
    std::size_t i=1;while(i+1<sizeof(x)/sizeof(x[0])&&v>x[i])++i;
    const auto c=unsigned(std::lround(double(y[i-1])+(double(y[i])-y[i-1])*(v-x[i-1])/(x[i]-x[i-1])));
    w[0]={Gpr,c<<8};n=1;return true;
}
inline bool gate_decay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,20,10000))return false;
    w[0]={0x98,batch02::decay_index<20,10000,173,177,76>(v)<<16};n=1;return true;
}
template<unsigned Gpr>
inline bool direct_level(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={Gpr,unsigned(v)<<16};n=1;return true;
}
template<unsigned Gpr>
inline bool definition(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={Gpr,rom08::ceil_raw(v)<<16};n=1;return true;
}

namespace rom20 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 48: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x7a0000u};w[1]={0x7d,0x7fff00u};n=2;return true;
    default:break;}
    return batch02::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 49: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7d0000u};w[1]={0x7b,0x7fff00u};n=2;return true;
    case 48: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7a0000u};w[1]={0x7b,0x7fff00u};n=2;return true;
    default:break;}
    return batch02::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_hold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 800: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x91,0x000169u};n=1;return true;
    case 750: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x91,0x000181u};n=1;return true;
    default:break;}
    return envelope<0x91>(v,w,cap,n);
}
inline bool encode_attack(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 750: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x92,0x000181u};n=1;return true;
    case 700: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x92,0x00019du};n=1;return true;
    default:break;}
    return envelope<0x92>(v,w,cap,n);
}
inline bool encode_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x94,0x0234f7u};n=1;return true;
    case 1: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x94,0x0469eeu};n=1;return true;
    default:break;}
    return envelope<0x94>(v,w,cap,n);
}
inline bool encode_threshold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -1: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x93,0x721500u};n=1;return true;
    case -2: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x93,0x65ad00u};n=1;return true;
    default:break;}
    return threshold<0x93>(v,w,cap,n);
}
inline bool encode_pretrigger(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 24: if(!domain(v,w,cap,n,2,0,530))return false;w[0]={0x02,0x5ebf00u};w[1]={0x11,0xb0c800u};n=2;return true;
    case 23: if(!domain(v,w,cap,n,2,0,530))return false;w[0]={0x02,0x5ea100u};w[1]={0x11,0xb0aa00u};n=2;return true;
    default:break;}
    return rom20_pre_trigger_time(v,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 5: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x070000u};w[1]={0x6c,0x78ffffu};n=2;return true;
    case 4: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x060000u};w[1]={0x6c,0x79ffffu};n=2;return true;
    default:break;}
    return batch02::complement<0x6d,0x6c>(v,w,cap,n);
}
inline bool encode_diff1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 87: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x570000u};w[1]={0x76,0xa90000u};n=2;return true;
    case 86: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x560000u};w[1]={0x76,0xaa0000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x75,0x76,false>(v,w,cap,n);
}
inline bool encode_diff2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 76: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x77,0x4c0000u};w[1]={0x89,0xb40000u};n=2;return true;
    case 75: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x77,0x4b0000u};w[1]={0x89,0xb50000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x77,0x89,false>(v,w,cap,n);
}
inline bool encode_definition(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 55: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x71,0x470000u};n=1;return true;
    case 54: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x71,0x460000u};n=1;return true;
    default:break;}
    return definition<0x71>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,11> kMappings{{
    {"bus1","B1 Mix","",0,99,48,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,48,nullptr,0,&encode_bus2},
    {"hold","Hold","ms",1,10000,750,nullptr,0,&encode_hold},
    {"attack","Attack","ms",1,10000,700,nullptr,0,&encode_attack},
    {"release","Release","ms",1,10000,1,nullptr,0,&encode_release},
    {"threshold","Trigger","dB",-96,0,-2,nullptr,0,&encode_threshold},
    {"pretrigger","Pre-Trigger","ms",0,530,23,nullptr,0,&encode_pretrigger},
    {"hf_damp","HF Damp","",0,99,4,nullptr,0,&encode_hf_damp},
    {"diff1","Diffus 1","",0,99,86,nullptr,0,&encode_diff1},
    {"diff2","Diffus 2","",0,99,75,nullptr,0,&encode_diff2},
    {"definition","Define","",0,99,54,nullptr,0,&encode_definition}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"RETRIGGER","FX GATE","FADE IN","FADE OUT"}};
inline constexpr std::array<std::array<int,11>,4> kVariationDefaults{{
    {{48,48,750,700,1,-2,23,4,86,75,54}},
    {{73,64,1,8,1000,0,0,4,99,75,41}},
    {{99,59,10000,10000,1500,0,0,4,99,75,41}},
    {{99,60,1600,1,10000,0,0,4,99,75,41}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom21 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 42: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x650000u};w[1]={0x7d,0x7fff00u};n=2;return true;
    default:break;}
    return batch02::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 51: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x7a0000u};n=2;return true;
    case 50: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x7d0000u};n=2;return true;
    default:break;}
    return batch02::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_hold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 225: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x91,0x000505u};n=1;return true;
    case 200: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x91,0x0005a6u};n=1;return true;
    default:break;}
    return envelope<0x91>(v,w,cap,n);
}
inline bool encode_attack(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 2: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x92,0x0234f7u};n=1;return true;
    case 1: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x92,0x0469eeu};n=1;return true;
    default:break;}
    return envelope<0x92>(v,w,cap,n);
}
inline bool encode_decay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 177: if(!domain(v,w,cap,n,1,20,10000))return false;w[0]={0x98,0x4d0000u};n=1;return true;
    case 173: if(!domain(v,w,cap,n,1,20,10000))return false;w[0]={0x98,0x4c0000u};n=1;return true;
    default:break;}
    return gate_decay(v,w,cap,n);
}
inline bool encode_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 30: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x94,0x0025aau};n=1;return true;
    case 20: if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x94,0x00387fu};n=1;return true;
    default:break;}
    return envelope<0x94>(v,w,cap,n);
}
inline bool encode_threshold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -24: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x93,0x080500u};n=1;return true;
    case -25: if(!domain(v,w,cap,n,1,-96,0))return false;w[0]={0x93,0x072100u};n=1;return true;
    default:break;}
    return threshold<0x93>(v,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x010000u};w[1]={0x6c,0x7effffu};n=2;return true;
    case 0: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x000000u};w[1]={0x6c,0x7fffffu};n=2;return true;
    default:break;}
    return batch02::complement<0x6d,0x6c>(v,w,cap,n);
}
inline bool encode_diff1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 89: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x590000u};w[1]={0x76,0xa70000u};n=2;return true;
    case 88: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x580000u};w[1]={0x76,0xa80000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x75,0x76,false>(v,w,cap,n);
}
inline bool encode_diff2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 90: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x77,0x5a0000u};w[1]={0x89,0xa60000u};n=2;return true;
    case 89: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x77,0x590000u};w[1]={0x89,0xa70000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x77,0x89,false>(v,w,cap,n);
}
inline bool encode_definition(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 59: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x71,0x4c0000u};n=1;return true;
    case 58: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x71,0x4b0000u};n=1;return true;
    default:break;}
    return definition<0x71>(v,w,cap,n);
}
inline bool encode_slap(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 23: if(!domain(v,w,cap,n,2,0,500))return false;w[0]={0x37,0x5ea100u};w[1]={0x38,0xb0aa00u};n=2;return true;
    case 22: if(!domain(v,w,cap,n,2,0,500))return false;w[0]={0x37,0x5e8300u};w[1]={0x38,0xb08c00u};n=2;return true;
    default:break;}
    return rom21_slapback(v,w,cap,n);
}
inline bool encode_slap_level(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x69,0x010000u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x69,0x000000u};n=1;return true;
    default:break;}
    return direct_level<0x69>(v,w,cap,n);
}
inline bool encode_er1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 9: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa0,0x0c0000u};n=1;return true;
    case 8: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa0,0x0b0000u};n=1;return true;
    default:break;}
    return batch02::scalar<0xa0,-99>(v,w,cap,n);
}
inline bool encode_er2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -14: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa1,0xee0000u};n=1;return true;
    case -15: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa1,0xed0000u};n=1;return true;
    default:break;}
    return batch02::scalar<0xa1,-99>(v,w,cap,n);
}
inline bool encode_er3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 24: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa2,0x1f0000u};n=1;return true;
    case 23: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa2,0x1e0000u};n=1;return true;
    default:break;}
    return batch02::scalar<0xa2,-99>(v,w,cap,n);
}
inline bool encode_er4(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -19: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa3,0xe70000u};n=1;return true;
    case -20: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa3,0xe60000u};n=1;return true;
    default:break;}
    return batch02::scalar<0xa3,-99>(v,w,cap,n);
}
inline bool encode_balance(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0xa5,0x7fff00u};w[1]={0xa4,0x7d0000u};n=2;return true;
    case 0: if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0xa5,0x7fff00u};w[1]={0xa4,0x7d0000u};n=2;return true;
    default:break;}
    return batch02::plate_balance(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,18> kMappings{{
    {"bus1","B1 Mix","",0,99,42,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,50,nullptr,0,&encode_bus2},
    {"hold","Hold","ms",1,10000,200,nullptr,0,&encode_hold},
    {"attack","Attack","ms",1,10000,1,nullptr,0,&encode_attack},
    {"decay","Decay","10ms",20,10000,173,nullptr,0,&encode_decay},
    {"release","Release","ms",1,10000,20,nullptr,0,&encode_release},
    {"threshold","Trigger","dB",-96,0,-25,nullptr,0,&encode_threshold},
    {"hf_damp","HF Damp","",0,99,0,nullptr,0,&encode_hf_damp},
    {"diff1","Diffus 1","",0,99,88,nullptr,0,&encode_diff1},
    {"diff2","Diffus 2","",0,99,89,nullptr,0,&encode_diff2},
    {"definition","Define","",0,99,58,nullptr,0,&encode_definition},
    {"slap","Slapback","ms",0,500,22,nullptr,0,&encode_slap},
    {"slap_level","Slap Level","",0,99,0,nullptr,0,&encode_slap_level},
    {"er1","ER 1","",-99,99,8,nullptr,0,&encode_er1},
    {"er2","ER 2","",-99,99,-15,nullptr,0,&encode_er2},
    {"er3","ER 3","",-99,99,23,nullptr,0,&encode_er3},
    {"er4","ER 4","",-99,99,-20,nullptr,0,&encode_er4},
    {"balance","Balance","",-99,99,0,nullptr,0,&encode_balance}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"DRUM GATE","VOCAL GATE","SLAP GATE","TECHNO GATE"}};
inline constexpr std::array<std::array<int,18>,4> kVariationDefaults{{
    {{42,50,200,1,173,20,-25,0,88,89,58,22,0,8,-15,23,-20,0}},
    {{49,40,1,1,270,225,-30,99,99,99,0,0,0,0,0,0,0,0}},
    {{38,42,1,1,320,325,-28,68,99,99,40,500,0,0,0,0,0,0}},
    {{38,50,10000,1,20,10000,-96,0,99,99,51,0,0,99,99,99,99,0}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom22 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 24: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x338000u};w[1]={0x7d,0x7fff00u};n=2;return true;
    default:break;}
    return batch02::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 36: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x510000u};w[1]={0x7b,0x7fff00u};n=2;return true;
    case 35: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x4f0000u};w[1]={0x7b,0x7fff00u};n=2;return true;
    default:break;}
    return batch02::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_env1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x61,0x000b00u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x61,0x000000u};n=1;return true;
    default:break;}
    return env_level<0x61>(v,w,cap,n);
}
inline bool encode_env2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 34: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x62,0x069a00u};n=1;return true;
    case 33: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x62,0x063c00u};n=1;return true;
    default:break;}
    return env_level<0x62>(v,w,cap,n);
}
inline bool encode_env3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 86: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x63,0x4e7900u};n=1;return true;
    case 85: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x63,0x4c3f00u};n=1;return true;
    default:break;}
    return env_level<0x63>(v,w,cap,n);
}
inline bool encode_env4(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 86: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x64,0x4e7900u};n=1;return true;
    case 85: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x64,0x4c3f00u};n=1;return true;
    default:break;}
    return env_level<0x64>(v,w,cap,n);
}
inline bool encode_env5(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 85: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x65,0x4c3f00u};n=1;return true;
    case 84: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x65,0x4a1500u};n=1;return true;
    default:break;}
    return env_level<0x65>(v,w,cap,n);
}
inline bool encode_env6(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 84: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x66,0x4a1500u};n=1;return true;
    case 83: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x66,0x47fb00u};n=1;return true;
    default:break;}
    return env_level<0x66>(v,w,cap,n);
}
inline bool encode_env7(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 83: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x67,0x45f000u};n=1;return true;
    case 82: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x67,0x43f400u};n=1;return true;
    default:break;}
    return env_level<0x67>(v,w,cap,n);
}
inline bool encode_env8(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 75: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x68,0x347200u};n=1;return true;
    case 74: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x68,0x32f500u};n=1;return true;
    default:break;}
    return env_level<0x68>(v,w,cap,n);
}
inline bool encode_env9(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x69,0x000b00u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x69,0x000000u};n=1;return true;
    default:break;}
    return env_level<0x69>(v,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 34: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x2c0000u};w[1]={0x6c,0x53ffffu};n=2;return true;
    case 33: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x2b0000u};w[1]={0x6c,0x54ffffu};n=2;return true;
    default:break;}
    return batch02::complement<0x6d,0x6c>(v,w,cap,n);
}
inline bool encode_hf_bw(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 44: if(!domain(v,w,cap,n,2,1,99))return false;w[0]={0x73,0x380000u};w[1]={0x74,0x47ffffu};n=2;return true;
    case 43: if(!domain(v,w,cap,n,2,1,99))return false;w[0]={0x73,0x370000u};w[1]={0x74,0x48ffffu};n=2;return true;
    default:break;}
    return batch02::complement<0x73,0x74>(v,w,cap,n);
}
inline bool encode_diff1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 56: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x380000u};w[1]={0x76,0xc80000u};n=2;return true;
    case 55: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x370000u};w[1]={0x76,0xc90000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x75,0x76,false>(v,w,cap,n);
}
inline bool encode_diff2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 41: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x77,0x290000u};w[1]={0x89,0xd70000u};n=2;return true;
    case 40: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x77,0x280000u};w[1]={0x89,0xd80000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x77,0x89,false>(v,w,cap,n);
}
inline bool encode_density1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 85: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x90,0x550000u};w[1]={0x91,0xab0000u};n=2;return true;
    case 84: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x90,0x540000u};w[1]={0x91,0xac0000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x90,0x91,false>(v,w,cap,n);
}
inline bool encode_density2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 38: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x92,0x260000u};w[1]={0x93,0xda0000u};n=2;return true;
    case 37: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x92,0x250000u};w[1]={0x93,0xdb0000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x92,0x93,false>(v,w,cap,n);
}
inline bool encode_primary(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 91: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8a,0x750000u};n=1;return true;
    case 90: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8a,0x740000u};n=1;return true;
    default:break;}
    return batch02::scalar<0x8a,-99>(v,w,cap,n);
}
inline bool encode_refl1_time(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 11: if(!domain(v,w,cap,n,2,0,600))return false;w[0]={0x06,0x015200u};w[1]={0x19,0x645900u};n=2;return true;
    case 10: if(!domain(v,w,cap,n,2,0,600))return false;w[0]={0x06,0x013400u};w[1]={0x19,0x643b00u};n=2;return true;
    default:break;}
    return rom22_refl1_time(v,w,cap,n);
}
inline bool encode_refl1_send(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8b,0xfefeffu};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8b,0x000000u};n=1;return true;
    default:break;}
    return batch01::regen<0x8b,-99>(v,w,cap,n);
}
inline bool encode_refl2_time(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 15: if(!domain(v,w,cap,n,2,0,600))return false;w[0]={0x07,0x01ca00u};w[1]={0x1a,0x64d100u};n=2;return true;
    case 14: if(!domain(v,w,cap,n,2,0,600))return false;w[0]={0x07,0x01ac00u};w[1]={0x1a,0x64b300u};n=2;return true;
    default:break;}
    return rom22_refl2_time(v,w,cap,n);
}
inline bool encode_refl2_send(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8c,0xfefeffu};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8c,0x000000u};n=1;return true;
    default:break;}
    return batch01::regen<0x8c,-99>(v,w,cap,n);
}
inline bool encode_balance(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 4: if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0xa5,0x7fff00u};w[1]={0xa4,0x770000u};n=2;return true;
    case 3: if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0xa5,0x7fff00u};w[1]={0xa4,0x770000u};n=2;return true;
    default:break;}
    return batch02::plate_balance(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,23> kMappings{{
    {"bus1","B1 Mix","",0,99,24,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,35,nullptr,0,&encode_bus2},
    {"env1","Env 1","",0,99,0,nullptr,0,&encode_env1},
    {"env2","Env 2","",0,99,33,nullptr,0,&encode_env2},
    {"env3","Env 3","",0,99,85,nullptr,0,&encode_env3},
    {"env4","Env 4","",0,99,85,nullptr,0,&encode_env4},
    {"env5","Env 5","",0,99,84,nullptr,0,&encode_env5},
    {"env6","Env 6","",0,99,83,nullptr,0,&encode_env6},
    {"env7","Env 7","",0,99,82,nullptr,0,&encode_env7},
    {"env8","Env 8","",0,99,74,nullptr,0,&encode_env8},
    {"env9","Env 9","",0,99,0,nullptr,0,&encode_env9},
    {"hf_damp","HF Damp","",0,99,33,nullptr,0,&encode_hf_damp},
    {"hf_bw","HF BW","",1,99,43,nullptr,0,&encode_hf_bw},
    {"diff1","Diffus 1","",0,99,55,nullptr,0,&encode_diff1},
    {"diff2","Diffus 2","",0,99,40,nullptr,0,&encode_diff2},
    {"density1","Density 1","",0,99,84,nullptr,0,&encode_density1},
    {"density2","Density 2","",0,99,37,nullptr,0,&encode_density2},
    {"primary","Main Send","",-99,99,90,nullptr,0,&encode_primary},
    {"refl1_time","R1 Time","ms",0,600,10,nullptr,0,&encode_refl1_time},
    {"refl1_send","R1 Send","",-99,99,0,nullptr,0,&encode_refl1_send},
    {"refl2_time","R2 Time","ms",0,600,14,nullptr,0,&encode_refl2_time},
    {"refl2_send","R2 Send","",-99,99,0,nullptr,0,&encode_refl2_send},
    {"balance","Balance","",-99,99,3,nullptr,0,&encode_balance}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"SMOOTH","DIMENSIONS","EARLY REFS","FOR KICKS"}};
inline constexpr std::array<std::array<int,23>,4> kVariationDefaults{{
    {{24,35,0,33,85,85,84,83,82,74,0,33,43,55,40,84,37,90,10,0,14,0,3}},
    {{28,99,99,27,0,0,0,0,0,0,0,99,99,99,99,85,99,99,0,0,14,0,1}},
    {{28,49,34,82,54,69,41,63,66,60,58,35,63,83,8,77,18,99,47,0,80,0,0}},
    {{19,12,99,99,99,99,99,99,99,99,99,99,10,99,99,99,19,99,145,-99,80,99,1}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom23 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 50: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x7fff00u};w[1]={0x7d,0x7d0000u};n=2;return true;
    default:break;}
    return batch02::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 51: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x7a0000u};n=2;return true;
    case 50: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x7d0000u};n=2;return true;
    default:break;}
    return batch02::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_env1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 81: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x61,0x420600u};n=1;return true;
    case 80: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x61,0x402700u};n=1;return true;
    default:break;}
    return env_level<0x61>(v,w,cap,n);
}
inline bool encode_env2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 85: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x62,0x4c3f00u};n=1;return true;
    case 84: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x62,0x4a1500u};n=1;return true;
    default:break;}
    return env_level<0x62>(v,w,cap,n);
}
inline bool encode_env3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 62: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x63,0x202700u};n=1;return true;
    case 61: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x63,0x1f3d00u};n=1;return true;
    default:break;}
    return env_level<0x63>(v,w,cap,n);
}
inline bool encode_env4(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 62: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x64,0x202700u};n=1;return true;
    case 61: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x64,0x1f3d00u};n=1;return true;
    default:break;}
    return env_level<0x64>(v,w,cap,n);
}
inline bool encode_env5(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 61: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x65,0x1f3d00u};n=1;return true;
    case 60: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x65,0x1e5b00u};n=1;return true;
    default:break;}
    return env_level<0x65>(v,w,cap,n);
}
inline bool encode_env6(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x66,0x000b00u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x66,0x000000u};n=1;return true;
    default:break;}
    return env_level<0x66>(v,w,cap,n);
}
inline bool encode_env7(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x67,0x000b00u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x67,0x000000u};n=1;return true;
    default:break;}
    return env_level<0x67>(v,w,cap,n);
}
inline bool encode_env8(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x68,0x000b00u};n=1;return true;
    case 0: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x68,0x000000u};n=1;return true;
    default:break;}
    return env_level<0x68>(v,w,cap,n);
}
inline bool encode_env9(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 31: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x69,0x053f00u};n=1;return true;
    case 30: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x69,0x04f400u};n=1;return true;
    default:break;}
    return env_level<0x69>(v,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 1: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x010000u};w[1]={0x6c,0x7effffu};n=2;return true;
    case 0: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x000000u};w[1]={0x6c,0x7fffffu};n=2;return true;
    default:break;}
    return batch02::complement<0x6d,0x6c>(v,w,cap,n);
}
inline bool encode_hf_bw(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 49: if(!domain(v,w,cap,n,2,1,99))return false;w[0]={0x73,0x3f0000u};w[1]={0x74,0x40ffffu};n=2;return true;
    case 48: if(!domain(v,w,cap,n,2,1,99))return false;w[0]={0x73,0x3e0000u};w[1]={0x74,0x41ffffu};n=2;return true;
    default:break;}
    return batch02::complement<0x73,0x74>(v,w,cap,n);
}
inline bool encode_diff1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 90: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x5a0000u};w[1]={0x76,0xa60000u};n=2;return true;
    case 89: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x590000u};w[1]={0x76,0xa70000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x75,0x76,false>(v,w,cap,n);
}
inline bool encode_diff2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 82: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x77,0x520000u};w[1]={0x89,0xae0000u};n=2;return true;
    case 81: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x77,0x510000u};w[1]={0x89,0xaf0000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x77,0x89,false>(v,w,cap,n);
}
inline bool encode_density1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 79: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x90,0x4f0000u};w[1]={0x91,0xb10000u};n=2;return true;
    case 78: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x90,0x4e0000u};w[1]={0x91,0xb20000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x90,0x91,false>(v,w,cap,n);
}
inline bool encode_density2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 38: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x92,0x260000u};w[1]={0x93,0xda0000u};n=2;return true;
    case 37: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x92,0x250000u};w[1]={0x93,0xdb0000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x92,0x93,false>(v,w,cap,n);
}
inline bool encode_primary(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 73: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8a,0x5e0000u};n=1;return true;
    case 72: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8a,0x5d0000u};n=1;return true;
    default:break;}
    return batch02::scalar<0x8a,-99>(v,w,cap,n);
}
inline bool encode_refl1_time(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 13: if(!domain(v,w,cap,n,2,0,85))return false;w[0]={0x06,0xe5ce00u};w[1]={0x19,0xf39400u};n=2;return true;
    case 12: if(!domain(v,w,cap,n,2,0,85))return false;w[0]={0x06,0xe5b000u};w[1]={0x19,0xf37600u};n=2;return true;
    default:break;}
    return rom23_refl1_time(v,w,cap,n);
}
inline bool encode_refl1_send(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 51: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8b,0xbebebfu};n=1;return true;
    case 50: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8b,0xbfbfc0u};n=1;return true;
    default:break;}
    return batch01::regen<0x8b,-99>(v,w,cap,n);
}
// Initialization-derived binding (bc9114e); isolated reversible edit pending.
// 0..85 ms candidate domain keeps both address words within 16-bit bounds.
inline bool encode_refl2_time(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return batch02::time_pair<0x07,0x1a,58440,61966,85>(v,w,cap,n);
}
inline bool encode_refl2_send(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 38: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8c,0xcececfu};n=1;return true;
    case 37: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8c,0xcfcfd0u};n=1;return true;
    default:break;}
    return batch01::regen<0x8c,-99>(v,w,cap,n);
}
inline bool encode_balance(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 6: if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0xa5,0x7fff00u};w[1]={0xa4,0x720000u};n=2;return true;
    case 5: if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0xa5,0x7fff00u};w[1]={0xa4,0x750000u};n=2;return true;
    default:break;}
    return batch02::plate_balance(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,23> kMappings{{
    {"bus1","B1 Mix","",0,99,50,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,50,nullptr,0,&encode_bus2},
    {"env1","Env 1","",0,99,80,nullptr,0,&encode_env1},
    {"env2","Env 2","",0,99,84,nullptr,0,&encode_env2},
    {"env3","Env 3","",0,99,61,nullptr,0,&encode_env3},
    {"env4","Env 4","",0,99,61,nullptr,0,&encode_env4},
    {"env5","Env 5","",0,99,60,nullptr,0,&encode_env5},
    {"env6","Env 6","",0,99,0,nullptr,0,&encode_env6},
    {"env7","Env 7","",0,99,0,nullptr,0,&encode_env7},
    {"env8","Env 8","",0,99,0,nullptr,0,&encode_env8},
    {"env9","Env 9","",0,99,30,nullptr,0,&encode_env9},
    {"hf_damp","HF Damp","",0,99,0,nullptr,0,&encode_hf_damp},
    {"hf_bw","HF BW","",1,99,48,nullptr,0,&encode_hf_bw},
    {"diff1","Diffus 1","",0,99,89,nullptr,0,&encode_diff1},
    {"diff2","Diffus 2","",0,99,81,nullptr,0,&encode_diff2},
    {"density1","Density 1","",0,99,78,nullptr,0,&encode_density1},
    {"density2","Density 2","",0,99,37,nullptr,0,&encode_density2},
    {"primary","Main Send","",-99,99,72,nullptr,0,&encode_primary},
    {"refl1_time","R1 Time","ms",0,85,12,nullptr,0,&encode_refl1_time},
    {"refl1_send","R1 Send","",-99,99,50,nullptr,0,&encode_refl1_send},
    {"refl2_time","R2 Time","ms",0,85,85,nullptr,0,&encode_refl2_time},
    {"refl2_send","R2 Send","",-99,99,37,nullptr,0,&encode_refl2_send},
    {"balance","Balance","",-99,99,5,nullptr,0,&encode_balance}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"HUGE NON LIN","BOOM ROOM","ECHOES","NOT FOR DRUMS"}};
inline constexpr std::array<std::array<int,23>,4> kVariationDefaults{{
    {{50,50,80,84,61,61,60,0,0,0,30,0,48,89,81,78,37,72,12,50,85,37,5}},
    {{50,39,99,71,39,67,0,0,0,0,0,99,1,81,94,0,0,99,10,99,11,99,20}},
    {{50,25,3,15,27,39,51,63,75,87,99,0,99,99,99,99,99,99,85,30,58,0,0}},
    {{50,35,69,65,87,99,70,99,99,99,99,67,51,99,99,0,0,99,0,0,45,0,5}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom24 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 38: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x580000u};w[1]={0x7d,0x7fff00u};n=2;return true;
    default:break;}
    return batch02::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 51: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x7a0000u};n=2;return true;
    case 50: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x7d0000u};n=2;return true;
    default:break;}
    return batch02::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_env1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 62: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x61,0x202700u};n=1;return true;
    case 61: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x61,0x1f3d00u};n=1;return true;
    default:break;}
    return env_level<0x61>(v,w,cap,n);
}
inline bool encode_env2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 64: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x62,0x230d00u};n=1;return true;
    case 63: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x62,0x220f00u};n=1;return true;
    default:break;}
    return env_level<0x62>(v,w,cap,n);
}
inline bool encode_env3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 68: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x63,0x287a00u};n=1;return true;
    case 67: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x63,0x275400u};n=1;return true;
    default:break;}
    return env_level<0x63>(v,w,cap,n);
}
inline bool encode_env4(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 71: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x64,0x2d6b00u};n=1;return true;
    case 70: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x64,0x2c2100u};n=1;return true;
    default:break;}
    return env_level<0x64>(v,w,cap,n);
}
inline bool encode_env5(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 76: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x65,0x35fa00u};n=1;return true;
    case 75: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x65,0x347200u};n=1;return true;
    default:break;}
    return env_level<0x65>(v,w,cap,n);
}
inline bool encode_env6(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 71: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x66,0x2d6b00u};n=1;return true;
    case 70: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x66,0x2c2100u};n=1;return true;
    default:break;}
    return env_level<0x66>(v,w,cap,n);
}
inline bool encode_env7(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 71: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x67,0x2d6b00u};n=1;return true;
    case 70: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x67,0x2c2100u};n=1;return true;
    default:break;}
    return env_level<0x67>(v,w,cap,n);
}
inline bool encode_env8(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 46: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x68,0x0fa800u};n=1;return true;
    case 45: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x68,0x0ec800u};n=1;return true;
    default:break;}
    return env_level<0x68>(v,w,cap,n);
}
inline bool encode_env9(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 21: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x69,0x01dc00u};n=1;return true;
    case 20: if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x69,0x01a900u};n=1;return true;
    default:break;}
    return env_level<0x69>(v,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 49: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x3f0000u};w[1]={0x6c,0x40ffffu};n=2;return true;
    case 48: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x3e0000u};w[1]={0x6c,0x41ffffu};n=2;return true;
    default:break;}
    return batch02::complement<0x6d,0x6c>(v,w,cap,n);
}
inline bool encode_hf_bw(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 84: if(!domain(v,w,cap,n,2,1,99))return false;w[0]={0x73,0x6c0000u};w[1]={0x74,0x13ffffu};n=2;return true;
    case 83: if(!domain(v,w,cap,n,2,1,99))return false;w[0]={0x73,0x6b0000u};w[1]={0x74,0x14ffffu};n=2;return true;
    default:break;}
    return batch02::complement<0x73,0x74>(v,w,cap,n);
}
inline bool encode_diff1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 90: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x5a0000u};w[1]={0x76,0xa60000u};n=2;return true;
    case 89: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x590000u};w[1]={0x76,0xa70000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x75,0x76,false>(v,w,cap,n);
}
inline bool encode_diff2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 84: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x77,0x540000u};w[1]={0x89,0xac0000u};n=2;return true;
    case 83: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x77,0x530000u};w[1]={0x89,0xad0000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x77,0x89,false>(v,w,cap,n);
}
inline bool encode_density1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 56: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x90,0x380000u};w[1]={0x91,0xc80000u};n=2;return true;
    case 55: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x90,0x370000u};w[1]={0x91,0xc90000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x90,0x91,false>(v,w,cap,n);
}
inline bool encode_density2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 12: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x92,0x0c0000u};w[1]={0x93,0xf40000u};n=2;return true;
    case 11: if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x92,0x0b0000u};w[1]={0x93,0xf50000u};n=2;return true;
    default:break;}
    return batch02::bipolar_pair<0x92,0x93,false>(v,w,cap,n);
}
inline bool encode_primary(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 81: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8a,0x680000u};n=1;return true;
    case 80: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8a,0x670000u};n=1;return true;
    default:break;}
    return batch02::scalar<0x8a,-99>(v,w,cap,n);
}
inline bool encode_refl1_time(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 37: if(!domain(v,w,cap,n,2,0,600))return false;w[0]={0x06,0x045e00u};w[1]={0x19,0x676500u};n=2;return true;
    case 36: if(!domain(v,w,cap,n,2,0,600))return false;w[0]={0x06,0x044000u};w[1]={0x19,0x674700u};n=2;return true;
    default:break;}
    return rom24_refl1_time(v,w,cap,n);
}
inline bool encode_refl1_send(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 59: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8b,0xb3b3b4u};n=1;return true;
    case 58: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8b,0xb4b4b5u};n=1;return true;
    default:break;}
    return batch01::regen<0x8b,-99>(v,w,cap,n);
}
inline bool encode_refl2_time(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 24: if(!domain(v,w,cap,n,2,0,600))return false;w[0]={0x07,0x02d800u};w[1]={0x1a,0x65df00u};n=2;return true;
    case 23: if(!domain(v,w,cap,n,2,0,600))return false;w[0]={0x07,0x02ba00u};w[1]={0x1a,0x65c100u};n=2;return true;
    default:break;}
    return rom24_refl2_time(v,w,cap,n);
}
inline bool encode_refl2_send(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case -39: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8c,0x313132u};n=1;return true;
    case -40: if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8c,0x323233u};n=1;return true;
    default:break;}
    return batch01::regen<0x8c,-99>(v,w,cap,n);
}
inline bool encode_balance(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    switch(v){
    case 7: if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0xa5,0x7fff00u};w[1]={0xa4,0x720000u};n=2;return true;
    case 6: if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0xa5,0x7fff00u};w[1]={0xa4,0x720000u};n=2;return true;
    default:break;}
    return batch02::plate_balance(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,23> kMappings{{
    {"bus1","B1 Mix","",0,99,38,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,50,nullptr,0,&encode_bus2},
    {"env1","Env 1","",0,99,61,nullptr,0,&encode_env1},
    {"env2","Env 2","",0,99,63,nullptr,0,&encode_env2},
    {"env3","Env 3","",0,99,67,nullptr,0,&encode_env3},
    {"env4","Env 4","",0,99,70,nullptr,0,&encode_env4},
    {"env5","Env 5","",0,99,75,nullptr,0,&encode_env5},
    {"env6","Env 6","",0,99,70,nullptr,0,&encode_env6},
    {"env7","Env 7","",0,99,70,nullptr,0,&encode_env7},
    {"env8","Env 8","",0,99,45,nullptr,0,&encode_env8},
    {"env9","Env 9","",0,99,20,nullptr,0,&encode_env9},
    {"hf_damp","HF Damp","",0,99,48,nullptr,0,&encode_hf_damp},
    {"hf_bw","HF BW","",1,99,83,nullptr,0,&encode_hf_bw},
    {"diff1","Diffus 1","",0,99,89,nullptr,0,&encode_diff1},
    {"diff2","Diffus 2","",0,99,83,nullptr,0,&encode_diff2},
    {"density1","Density 1","",0,99,55,nullptr,0,&encode_density1},
    {"density2","Density 2","",0,99,11,nullptr,0,&encode_density2},
    {"primary","Main Send","",-99,99,80,nullptr,0,&encode_primary},
    {"refl1_time","R1 Time","ms",0,600,36,nullptr,0,&encode_refl1_time},
    {"refl1_send","R1 Send","",-99,99,58,nullptr,0,&encode_refl1_send},
    {"refl2_time","R2 Time","ms",0,600,23,nullptr,0,&encode_refl2_time},
    {"refl2_send","R2 Send","",-99,99,-40,nullptr,0,&encode_refl2_send},
    {"balance","Balance","",-99,99,6,nullptr,0,&encode_balance}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"THE REAL THING","KICK LIN","HORN STABS","BRICK ROOM"}};
inline constexpr std::array<std::array<int,23>,4> kVariationDefaults{{
    {{38,50,61,63,67,70,75,70,70,45,20,48,83,89,83,55,11,80,36,58,23,-40,6}},
    {{38,50,61,65,56,52,44,43,36,21,15,48,83,89,83,55,11,80,36,58,25,-4,6}},
    {{46,50,70,65,16,0,0,0,0,0,0,48,83,89,83,55,11,80,36,58,23,-40,6}},
    {{38,50,60,66,56,63,61,58,70,45,0,41,49,99,99,56,37,99,0,0,0,0,0}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}
} // namespace trollfx::es5510::batch03

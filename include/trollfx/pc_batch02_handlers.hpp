// SPDX-License-Identifier: GPL-3.0-only
// PC Batch 02 listening previews, original ES5510 programs.
// Exact destinations from ROM14/15/16/18/19 transaction or initialization evidence;
// conversion curves are provisional except the listed observed anchors.
#pragma once
#include "trollfx/pc_batch01_handlers.hpp"
#include <cmath>
namespace trollfx::es5510::batch02 {
using batch01::Write;
using rom08::domain;
using rom08::neg24;
using rom08::near_raw;
using rom08::ceil_raw;
// Captured reverb bus anchors imply several indices one step above
// the nearest display conversion. Keep this refinement local to Batch 02.
template<unsigned A,unsigned B>
inline bool busmix(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;
    unsigned i=near_raw(v);
    switch(v){case 30:i=39;break;case 33:i=43;break;case 36:i=47;break;case 47:i=61;break;case 50:i=64;break;default:break;}
    w[0]={A,unsigned(rom10::kMixTableB[i])<<8};
    w[1]={B,unsigned(rom10::kMixTableB[127-i])<<8};n=2;return true;
}
template<unsigned A,unsigned B>
inline bool complement(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;
    const auto raw=(v==1||v==18||v==19)?near_raw(v):ceil_raw(v);
    const auto a=raw<<16;w[0]={A,a};w[1]={B,0x7fffffu-a};n=2;return true;
}
template<unsigned A,unsigned B,unsigned OA,unsigned OB,int Max>
inline bool time_pair(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2,0,Max))return false;
    w[0]={A,((30u*unsigned(v)+OA)<<8)&0xffffffu};
    w[1]={B,((30u*unsigned(v)+OB)<<8)&0xffffffu};n=2;return true;
}
template<unsigned A,unsigned B,bool Scaled>
inline bool bipolar_pair(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;
    const unsigned a=(Scaled?ceil_raw(v):unsigned(v))<<16;
    w[0]={A,a};w[1]={B,neg24(a)};n=2;return true;
}
template<unsigned Gpr,int Min=0>
inline bool scalar(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,Min,99))return false;
    const int abs_v=v<0?-v:v;
    unsigned a=near_raw(abs_v);
    if(abs_v==12||abs_v==19||abs_v==20||abs_v==30) a=ceil_raw(abs_v);
    const int raw=v<0?-int(a):int(a);
    w[0]={Gpr,(unsigned(raw)&255u)<<16};n=1;return true;
}
inline bool position2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!scalar<0xa1,-99>(v,w,cap,n)||cap<2){n=0;return false;}
    w[1]={0xa2,neg24(w[0].value24)};n=2;return true;
}
template<unsigned Gpr>
inline bool reverse_level(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;
    w[0]={Gpr,neg24(near_raw(v)*0x010101u)};n=1;return true;
}
// Full display domain in centiseconds. Monotonic log interpolation through two
// adjacent observed anchors; endpoint indices are estimates, not recovered tables.
template<int Min,int Max,int T0,int T1,unsigned R0>
inline unsigned decay_index(int t) noexcept {
    if(t<=Min)return 0;
    if(t>=Max)return 127;
    if(t==T0)return R0;
    if(t==T1)return R0+1;
    if(t<T0)return unsigned(std::lround(R0*std::log(double(t)/Min)/std::log(double(T0)/Min)));
    if(t<T1)return R0;
    return unsigned(std::lround(R0+1+(126-R0)*std::log(double(t)/T1)/std::log(double(Max)/T1)));
}
template<int Slot,int Min,int Max,int T0,int T1,unsigned R0>
inline bool decay(int t,int lf,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(t,w,cap,n,4,Min,Max)||lf< -99||lf>99)return false;
    const auto r=decay_index<Min,Max,T0,T1,R0>(t),a=r<<16;
    int l=lf<0?-int(near_raw(-lf)):int(ceil_raw(lf));
    // Direction-dependent factory anchors; deterministic display approximation.
    if constexpr(Slot==14){if(lf==-4)l=-5;if(lf==-3)l=-4;}
    if constexpr(Slot==16){if(lf==15)l=19;if(lf==16)l=21;}
    if constexpr(Slot==14){if(lf==-4)l=-6;}
    w[0]={0x6e,a};w[1]={0x5b,((unsigned(l)&255u)<<16)|r};
    w[2]={0x6f,a};w[3]={0x70,neg24(a)};n=4;return true;
}
template<int Slot,int Min,int Max,int T0,int T1,unsigned R0>
inline bool lf_decay(int lf,int t,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!decay<Slot,Min,Max,T0,T1,R0>(t,lf,w,cap,n))return false;
    // The LF-only edit writes the shared decay and packed LF state.
    if constexpr(Slot==14){if(lf==-4)w[1].value24=0xfb0000u|decay_index<Min,Max,T0,T1,R0>(t);}
    if constexpr(Slot==16){if(lf==15)w[1].value24=0x140000u|decay_index<Min,Max,T0,T1,R0>(t);}
    n=2;return true;
}
inline bool plate_decay(int t,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(t,w,cap,n,1,40,14000))return false;
    w[0]={0x6e,decay_index<40,14000,260,267,81>(t)<<16};n=1;return true;
}
inline bool det_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;
    unsigned a=0;
    if(v<=16)a=unsigned((97*v*v+128)/256);
    else if(v==17)a=107;
    else if(v<=25)a=107u+unsigned((102*(v-17)+4)/8);
    else if(v==26)a=226;
    else a=226u+unsigned((v*v-26*26)*226/676);
    w[0]={0x6a,a};n=1;return true;
}
inline bool det_depth(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;
    w[0]={0x68,(ceil_raw(v)/2u)<<8};n=1;return true;
}
template<unsigned Gpr>
inline bool envelope(int ms,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(ms,w,cap,n,1,1,10000))return false;
    auto a=unsigned(std::lround(289200.0/ms));
    if(ms==533)a=542;
    w[0]={Gpr,a};n=1;return true;
}
inline bool threshold(int db,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(db,w,cap,n,1,-96,0))return false;
    const auto a=unsigned(std::lround(181.0*std::pow(10.0,(db+45)/20.0)));
    w[0]={0x93,std::min(a,32767u)<<8};n=1;return true;
}
inline bool plate_balance(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2,-99,99))return false;
    // Centered complementary level policy, anchored at -3/-2.
    unsigned l=127,r=127;
    if(v<0)r=127u-near_raw(-v);
    if(v>0)l=127u-near_raw(v);
    if(v==-3||v==-2)r=122;
    w[0]={0xa5,r<<16};w[1]={0xa4,l==127?0x7fff00u:l<<16};
    if(r==127)w[0].value24=0x7fff00u;
    n=2;return true;
}

namespace rom14 {
inline constexpr std::array<FactoryMappedParameter,22> kMappings{{
    {"bus1","B1 Mix","",0,99,47,nullptr,0,&busmix<0x7c,0x7d>},
    {"bus2","B2 Mix","",0,99,49,nullptr,0,&busmix<0x7a,0x7b>},
    {"decay","Decay","10ms",20,10000,78,nullptr,0,nullptr,nullptr,&decay<14,20,10000,78,79,32>,"lf_decay"},
    {"lf_decay","LF Decay","",-99,99,-4,nullptr,0,nullptr,nullptr,&lf_decay<14,20,10000,78,79,32>,"decay"},
    {"predelay","PreDelay","ms",0,450,0,nullptr,0,&time_pair<0x08,0x22,18575,41976,450>},
    {"hf_damp","HF Damp","",0,99,73,nullptr,0,&complement<0x6d,0x6c>},
    {"hf_bw","HF BW","",1,99,99,nullptr,0,&complement<0x73,0x74>},
    {"diff1","Diffus 1","",0,99,70,nullptr,0,&bipolar_pair<0x75,0x76,false>},
    {"diff2","Diffus 2","",0,99,76,nullptr,0,&bipolar_pair<0x77,0x89,false>},
    {"definition","Define","",0,99,26,nullptr,0,&bipolar_pair<0x71,0x72,true>},
    {"det_rate","Det Rate","",0,99,16,nullptr,0,&det_rate},
    {"det_depth","Det Depth","",0,99,0,nullptr,0,&det_depth},
    {"primary","Main Send","",-99,99,99,nullptr,0,&scalar<0x8a,-99>},
    {"refl1_time","R1 Time","ms",0,120,8,nullptr,0,&time_pair<0x18,0x4a,8573,13574,120>},
    {"refl1_level","R1 Level","",0,99,0,nullptr,0,&reverse_level<0x8d>},
    {"refl1_send","R1 Send","",0,99,0,nullptr,0,&reverse_level<0x8b>},
    {"refl2_time","R2 Time","ms",0,120,11,nullptr,0,&time_pair<0x19,0x4b,8573,13574,120>},
    {"refl2_level","R2 Level","",0,99,0,nullptr,0,&scalar<0x8e>},
    {"refl2_send","R2 Send","",0,99,0,nullptr,0,&reverse_level<0x8c>},
    {"pos1","Position 1","",-99,99,99,nullptr,0,&scalar<0xa0,-99>},
    {"pos2","Position 2","",-99,99,19,nullptr,0,&position2},
    {"pos3","Position 3","",-99,99,0,nullptr,0,&scalar<0xa3,-99>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"WOOD ROOM","FAT AMBIENCE","BATHROOM","TILED ROOM"}};
inline constexpr std::array<std::array<int,22>,4> kVariationDefaults{{
    {{47,49,78,-4,0,73,99,70,76,26,16,0,99,8,0,0,11,0,0,99,19,0}},
    {{49,49,78,14,0,35,36,99,99,23,20,3,-78,12,0,18,23,0,0,73,21,0}},
    {{41,48,95,-99,0,53,72,99,99,38,0,0,99,5,0,99,3,0,99,61,-20,19}},
    {{49,45,71,-10,0,4,95,99,99,44,20,18,-71,3,25,38,4,51,38,39,-15,17}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom15 {
inline constexpr std::array<FactoryMappedParameter,22> kMappings{{
    {"bus1","B1 Mix","",0,99,36,nullptr,0,&busmix<0x7c,0x7d>},
    {"bus2","B2 Mix","",0,99,30,nullptr,0,&busmix<0x7a,0x7b>},
    {"decay","Decay","10ms",20,15000,100,nullptr,0,nullptr,nullptr,&decay<15,20,15000,100,102,35>,"lf_decay"},
    {"lf_decay","LF Decay","",-99,99,9,nullptr,0,nullptr,nullptr,&lf_decay<15,20,15000,100,102,35>,"decay"},
    {"predelay","PreDelay","ms",0,450,7,nullptr,0,&time_pair<0x08,0x22,19906,42707,450>},
    {"hf_damp","HF Damp","",0,99,40,nullptr,0,&complement<0x6d,0x6c>},
    {"hf_bw","HF BW","",1,99,66,nullptr,0,&complement<0x73,0x74>},
    {"diff1","Diffus 1","",0,99,99,nullptr,0,&bipolar_pair<0x75,0x76,false>},
    {"diff2","Diffus 2","",0,99,99,nullptr,0,&bipolar_pair<0x77,0x89,false>},
    {"definition","Define","",0,99,22,nullptr,0,&bipolar_pair<0x71,0x72,true>},
    {"det_rate","Det Rate","",0,99,16,nullptr,0,&det_rate},
    {"det_depth","Det Depth","",0,99,0,nullptr,0,&det_depth},
    {"primary","Main Send","",-99,99,99,nullptr,0,&scalar<0x8a,-99>},
    {"refl1_time","R1 Time","ms",0,120,0,nullptr,0,&time_pair<0x13,0x46,9904,14905,120>},
    {"refl1_level","R1 Level","",0,99,0,nullptr,0,&reverse_level<0x8d>},
    {"refl1_send","R1 Send","",0,99,0,nullptr,0,&reverse_level<0x8b>},
    {"refl2_time","R2 Time","ms",0,120,0,nullptr,0,&time_pair<0x14,0x47,9904,14905,120>},
    {"refl2_level","R2 Level","",0,99,0,nullptr,0,&scalar<0x8e>},
    {"refl2_send","R2 Send","",0,99,0,nullptr,0,&reverse_level<0x8c>},
    {"pos1","Position 1","",-99,99,99,nullptr,0,&scalar<0xa0,-99>},
    {"pos2","Position 2","",-99,99,30,nullptr,0,&position2},
    {"pos3","Position 3","",-99,99,7,nullptr,0,&scalar<0xa3,-99>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"GREAT ROOM","HIGH CEILINGS","STONE ROOM","JET HANGAR"}};
inline constexpr std::array<std::array<int,22>,4> kVariationDefaults{{
    {{36,30,100,9,7,40,66,99,99,22,16,0,99,0,0,0,0,0,0,99,30,7}},
    {{27,40,175,-8,0,24,44,0,52,29,0,0,99,5,5,0,6,0,50,99,9,0}},
    {{30,40,38,0,0,0,99,80,78,46,0,0,0,5,30,30,5,30,30,99,-99,91}},
    {{27,13,407,-5,23,33,84,99,99,0,0,0,0,5,30,30,5,30,30,99,-99,99}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom16 {
inline constexpr std::array<FactoryMappedParameter,22> kMappings{{
    {"bus1","B1 Mix","",0,99,33,nullptr,0,&busmix<0x7c,0x7d>},
    {"bus2","B2 Mix","",0,99,51,nullptr,0,&busmix<0x7a,0x7b>},
    {"decay","Decay","10ms",70,25000,281,nullptr,0,nullptr,nullptr,&decay<16,70,25000,281,286,56>,"lf_decay"},
    {"lf_decay","LF Decay","",-99,99,15,nullptr,0,nullptr,nullptr,&lf_decay<16,70,25000,281,286,56>,"decay"},
    {"predelay","PreDelay","ms",0,450,10,nullptr,0,&time_pair<0x48,0x18,19055,37281,450>},
    {"hf_damp","HF Damp","",0,99,18,nullptr,0,&complement<0x6d,0x6c>},
    {"hf_bw","HF BW","",1,99,99,nullptr,0,&complement<0x73,0x74>},
    {"diff1","Diffus 1","",0,99,71,nullptr,0,&bipolar_pair<0x75,0x76,false>},
    {"diff2","Diffus 2","",0,99,64,nullptr,0,&bipolar_pair<0x77,0x89,false>},
    {"definition","Define","",0,99,25,nullptr,0,&bipolar_pair<0x71,0x72,true>},
    {"det_rate","Det Rate","",0,99,25,nullptr,0,&det_rate},
    {"det_depth","Det Depth","",0,99,15,nullptr,0,&det_depth},
    {"primary","Main Send","",-99,99,50,nullptr,0,&scalar<0x8a,-99>},
    {"refl1_time","R1 Time","ms",0,120,105,nullptr,0,&time_pair<0x42,0x12,55507,60508,120>},
    {"refl1_level","R1 Level","",0,99,0,nullptr,0,&reverse_level<0x8d>},
    {"refl1_send","R1 Send","",0,99,0,nullptr,0,&reverse_level<0x8b>},
    {"refl2_time","R2 Time","ms",0,120,120,nullptr,0,&time_pair<0x43,0x13,55507,60508,120>},
    {"refl2_level","R2 Level","",0,99,0,nullptr,0,&scalar<0x8e>},
    {"refl2_send","R2 Send","",0,99,0,nullptr,0,&reverse_level<0x8c>},
    {"pos1","Position 1","",-99,99,94,nullptr,0,&scalar<0xa0,-99>},
    {"pos2","Position 2","",-99,99,-17,nullptr,0,&position2},
    {"pos3","Position 3","",-99,99,12,nullptr,0,&scalar<0xa3,-99>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"SOUNDSTAGE","CATHEDRAL","CONCERT HALL","ARENA"}};
inline constexpr std::array<std::array<int,22>,4> kVariationDefaults{{
    {{33,51,281,15,10,18,99,71,64,25,25,15,50,105,0,0,120,0,0,94,-17,12}},
    {{48,55,327,4,43,40,55,99,99,33,36,37,86,63,0,22,80,0,27,53,25,12}},
    {{40,50,243,8,0,25,42,0,64,31,25,15,50,105,0,0,120,0,0,48,14,55}},
    {{16,24,347,10,0,31,87,81,64,43,43,49,99,25,1,54,120,0,38,-98,87,-45}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom18 {
inline constexpr std::array<FactoryMappedParameter,14> kMappings{{
    {"bus1","B1 Mix","",0,99,28,nullptr,0,&busmix<0x7c,0x7d>},
    {"bus2","B2 Mix","",0,99,50,nullptr,0,&busmix<0x7a,0x7b>},
    {"decay","Decay","10ms",40,14000,260,nullptr,0,&plate_decay},
    {"predelay","PreDelay","ms",0,430,0,nullptr,0,&time_pair<0x37,0x22,34354,49905,430>},
    {"hf_damp","HF Damp","",0,99,48,nullptr,0,&complement<0x6d,0x6c>},
    {"hf_bw","HF BW","",1,99,62,nullptr,0,&complement<0x73,0x74>},
    {"diff1","Diffus 1","",0,99,99,nullptr,0,&bipolar_pair<0x75,0x76,false>},
    {"diff2","Diffus 2","",0,99,99,nullptr,0,&bipolar_pair<0x77,0x89,false>},
    {"definition","Define","",0,99,46,nullptr,0,&bipolar_pair<0x71,0x72,true>},
    {"er1","ER Level 1","",-99,99,21,nullptr,0,&scalar<0xa0,-99>},
    {"er2","ER Level 2","",-99,99,0,nullptr,0,&scalar<0xa1,-99>},
    {"er3","ER Level 3","",-99,99,0,nullptr,0,&scalar<0xa2,-99>},
    {"er4","ER Level 4","",-99,99,0,nullptr,0,&scalar<0xa3,-99>},
    {"balance","Balance","",-99,99,-3,nullptr,0,&plate_balance}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"BALLAD REV","BRIGHT PLATE","SHORT PLATE","SPLASH"}};
inline constexpr std::array<std::array<int,14>,4> kVariationDefaults{{
    {{28,50,260,0,48,62,99,99,46,21,0,0,0,-3}},
    {{23,31,202,0,0,99,91,92,35,0,0,0,0,-3}},
    {{38,40,94,1,37,73,87,87,30,99,-14,-1,1,6}},
    {{14,51,504,0,33,66,99,99,66,57,0,0,0,0}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom19 {
inline constexpr std::array<FactoryMappedParameter,10> kMappings{{
    // ROM19 B1: provisional reuse of common reverb bus pair; not independently observed.
    {"bus1","B1 Mix","",0,99,99,nullptr,0,&busmix<0x7c,0x7d>},
    {"bus2","B2 Mix","",0,99,30,nullptr,0,&busmix<0x7a,0x7b>},
    {"hold","Hold","ms",1,10000,500,nullptr,0,&envelope<0x91>},
    {"attack","Attack","ms",1,10000,500,nullptr,0,&envelope<0x92>},
    {"release","Release","ms",1,10000,100,nullptr,0,&envelope<0x94>},
    {"threshold","Threshold","dB",-96,0,-45,nullptr,0,&threshold},
    {"hf_damp","HF Damp","",0,99,0,nullptr,0,&complement<0x6d,0x6c>},
    {"definition","Define","",0,99,30,nullptr,0,&scalar<0x71>},
    {"slap_time","Slap Time","ms",0,530,430,nullptr,0,&time_pair<0x22,0x23,23535,44536,530>},
    {"slap_level","Slap Lev","",0,99,30,nullptr,0,&scalar<0x69>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"SLAP BACK","DOUBLER","CHOPPED","SUSPENDED"}};
inline constexpr std::array<std::array<int,10>,4> kVariationDefaults{{
    {{99,30,500,500,100,-45,0,30,430,30}},
    {{99,30,125,1,8,-12,0,0,65,50}},
    {{99,30,125,1,8,-12,0,37,0,30}},
    {{18,30,10000,1,566,-45,0,37,0,30}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;
    for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}
}

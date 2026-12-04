// SPDX-License-Identifier: GPL-3.0-only
// Final combined Windows batch. Original programs, evidence-bound destinations.
// HALL tables reused from approved 4bcff968; other full-domain candidates provisional.
#pragma once
#include "trollfx/original_parameter_conversion.hpp"
#include "trollfx/pc_batch04_handlers.hpp"
#include "trollfx/pc_batch02_handlers.hpp"
#include "trollfx/es5510_hall_decay_control.hpp"
#include "trollfx/es5510_hall_v02_maps.hpp"
namespace trollfx::es5510::batch06 {
using rom08::Write;
using rom08::domain;
using rom08::near_raw;
using rom08::ceil_raw;
using rom08::neg24;
namespace hm=hall_v02_maps;
template<unsigned R,int Min=0,int Max=99,unsigned Scale=65536,bool Raw=true>
inline bool scalar(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,Min,Max))return false;
    int a=Raw?(v<0?-int(near_raw(unsigned(-v))):int(near_raw(unsigned(v)))):v;
    w[0]={R,std::uint32_t(a*int(Scale))&0xffffffu};n=1;return true;
}
template<unsigned R,unsigned Rate,unsigned Offset,int Max>
inline bool time(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,0,Max))return false;
    const auto a=unsigned(v)*Rate+Offset;if(a>65535u)return false;
    w[0]={R,a<<8};n=1;return true;
}
template<unsigned A,unsigned B,unsigned Rate,unsigned OA,unsigned OB,int Max>
inline bool time2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2,0,Max))return false;
    const auto a=unsigned(v)*Rate+OA,b=unsigned(v)*Rate+OB;
    if(a>65535u||b>65535u)return false;
    w[0]={A,a<<8};w[1]={B,b<<8};n=2;return true;
}
template<unsigned R>
inline bool feedback(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;
    // Negative repeated-byte original feedback family. Max kept below signed unity.
    w[0]={R,neg24(near_raw(v)*0x010101u)};n=1;return true;
}
inline unsigned hall_raw(int v) noexcept {
    unsigned best=127,distance=128u*128u;
    for(unsigned r=0;r<128;++r)if(os353::hall_decay_display_for_raw(std::uint8_t(r))==v){
        const auto a=r*99u,b=unsigned(v)*127u;
        const auto d=a>b?a-b:b-a;if(d<distance){best=r;distance=d;}
    }
    return best;
}
inline bool hall_decay(int v,int lf,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,5)||lf< -99||lf>99)return false;
    const auto g=os353::hall_decay_registers(std::uint8_t(hall_raw(v)),int(hm::kLfdHighUp[unsigned(lf+99)]));
    for(unsigned i=0;i<g.size();++i)w[i]={g[i].gpr,g[i].value24};n=g.size();return true;
}
inline bool hall_lf(int v,int decay,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,-99,99)||decay<0||decay>99)return false;
    w[0]={0x5b,((hm::kLfdHighUp[unsigned(v+99)]&255u)<<16)|hall_raw(decay)};n=1;return true;
}
inline bool hall_diff(int v,int prev,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,6))return false;
    const auto raw=v>=prev?hm::kDiffusionRawUp[v]:hm::kDiffusionRawDown[v];
    constexpr std::array<std::uint8_t,6> regs{{7,9,10,11,12,20}};
    for(unsigned i=0;i<6;++i)w[i]={regs[i],hm::kDiffusionWrites[raw][i]};n=6;return true;
}
inline bool hall_damp(int v,int prev,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;
    const auto raw=v>=prev?hm::kHfdRawUp[v]:hm::kHfdRawDown[v];
    w[0]={0x6d,hm::kHfdPairs[raw][0]};w[1]={0x6c,hm::kHfdPairs[raw][1]};n=2;return true;
}
inline bool hall_rate(int v,int prev,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={0x6a,v>=prev?hm::kDetuneRateUp[v]:hm::kDetuneRateDown[v]};n=1;return true;
}
inline bool hall_amt(int v,int prev,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={0x68,v>=prev?hm::kDetuneAmountUp[v]:hm::kDetuneAmountDown[v]};n=1;return true;
}
inline bool hall_predelay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2,0,500))return false;
    w[0]={1,hm::kPredelayWrites[v][0]};w[1]={8,hm::kPredelayWrites[v][1]};n=2;return true;
}
template<unsigned A,unsigned B,unsigned C,unsigned D>
inline bool decay4(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,4))return false;
    const auto r=near_raw(v),a=r<<16;
    w[0]={A,a};w[1]={B,a};w[2]={C,neg24(a)};w[3]={D,0x7fffffu-r*r*512u};n=4;return true;
}
inline bool decay02(int v,int lf,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,5)||lf< -99||lf>99)return false;
    const auto q=near_raw(v),a=q<<16;const auto l=unsigned(rom08::signed_raw(lf))&255u;
    w[0]={0x6e,a};w[1]={0x6c,(l<<16)|q};w[2]={4,a};w[3]={5,neg24(a)};w[4]={6,0x7fffffu-q*q*512u};n=5;return true;
}
inline bool lf02(int v,int d,Write* w,std::size_t cap,std::size_t& n) noexcept{return decay02(d,v,w,cap,n);}
inline bool room_decay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,4))return false;
    const auto q=near_raw(v),r=std::clamp(q,12u,76u),a=r<<16;
    w[0]={0x6e,q<<16};w[1]={3,a};w[2]={4,neg24(a)};w[3]={5,0x7fffffu-r*r*512u};n=4;return true;
}
template<unsigned A,unsigned B,unsigned C>
inline bool diff3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,3))return false;
    const auto r=near_raw(v),a=r<<16;
    w[0]={A,a};w[1]={B,neg24(a)};w[2]={C,0x7fffffu-r*r*512u};n=3;return true;
}
inline bool room_diff(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,6))return false;
    constexpr std::array<std::uint8_t,6> regs{{7,9,10,11,12,18}};
    const auto& g=hm::kDiffusionWrites[near_raw(v)];
    for(unsigned i=0;i<6;++i)w[i]={regs[i],g[i]};n=6;return true;
}
template<unsigned R>
inline bool hall_rate_shared(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={R,hm::kDetuneRateUp[v]};n=1;return true;
}
template<unsigned R>
inline bool hall_amt_shared(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={R,hm::kDetuneAmountUp[v]};n=1;return true;
}
inline bool decay12(int v,int lf,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,5)||lf< -99||lf>99)return false;
    const auto q=near_raw(v),r=std::clamp(q,12u,76u),a=r<<16;
    const auto l=unsigned(rom08::signed_raw(lf))&255u;
    w[0]={0x6e,q<<16};w[1]={0x6c,(l<<16)|q};w[2]={0x71,a};w[3]={0x72,neg24(a)};w[4]={0x73,0x7fffffu-r*r*512u};n=5;return true;
}
inline bool lf12(int v,int d,Write* w,std::size_t cap,std::size_t& n) noexcept{return decay12(d,v,w,cap,n);}
inline bool dist_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,1,25))return false;
    w[0]={0,(32767u/unsigned(v))<<8};n=1;return true;
}
inline bool plate_decay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,20,10000))return false;
    w[0]={0x6e,batch02::decay_index<20,10000,71,73,27>(v)<<16};n=1;return true;
}
template<unsigned R>
inline bool attack_us(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return batch04::dynamics_time_us<R,50,10000000>(v,w,cap,n);
}
template<unsigned R>
inline bool release_ms(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,1,10000))return false;
    return batch04::dynamics_time_us<R,1000,10000000>(v*1000,w,cap,n);
}

namespace rom01 {
inline bool encode_decay(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return hall_decay(v,peer,w,cap,n);
}
inline bool encode_lf(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return hall_lf(v,peer,w,cap,n);
}
inline bool encode_predelay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return hall_predelay(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,7> kMappings{{
    {"decay","Decay","",0,99,40,nullptr,0,nullptr,nullptr,&encode_decay,"lf"},
    {"lf","LF Decay","",-99,99,6,nullptr,0,nullptr,nullptr,&encode_lf,"decay"},
    {"diffusion","Diffusion","",0,99,78,nullptr,0,nullptr,&hall_diff},
    {"hf_damp","HF Damp","",0,99,31,nullptr,0,nullptr,&hall_damp},
    {"det_rate","Det Rate","",0,99,26,nullptr,0,nullptr,&hall_rate},
    {"det_amt","Det Amt","",0,99,9,nullptr,0,nullptr,&hall_amt},
    {"predelay","PreDelay","ms",0,500,30,nullptr,0,&encode_predelay}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"FAVORITE REVERB","SHORT REVERB","MEDIUM REVERB","LONG REVERB"}};
inline constexpr std::array<std::array<int,7>,4> kVariationDefaults{{
    {{40,6,78,31,26,9,30}},
    {{0,-5,84,15,20,4,0}},
    {{50,0,50,23,20,4,30}},
    {{62,6,79,50,20,4,150}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom02 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==26){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x370000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    if(v==25){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x350000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_bus3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x019500u};w[1]={0x79,0x7ffc00u};n=2;return true;}
    if(v==0){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x000000u};w[1]={0x79,0x7fff00u};n=2;return true;}
    return batch01::panmix<0x78,0x79>(v,w,cap,n);
}
inline bool encode_decay(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return decay02(v,peer,w,cap,n);
}
inline bool encode_lf(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return lf02(v,peer,w,cap,n);
}
inline bool encode_diffusion(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==51){if(!domain(v,w,cap,n,3,0,99))return false;w[0]={0x07,0x410000u};w[1]={0x08,0xbf0000u};w[2]={0x0a,0x5efdffu};n=3;return true;}
    if(v==50){if(!domain(v,w,cap,n,3,0,99))return false;w[0]={0x07,0x400000u};w[1]={0x08,0xc00000u};w[2]={0x0a,0x5fffffu};n=3;return true;}
    return diff3<7,8,10>(v,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==51){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x00,0x410000u};w[1]={0x01,0x3effffu};n=2;return true;}
    if(v==50){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x00,0x400000u};w[1]={0x01,0x3fffffu};n=2;return true;}
    return batch02::complement<0,1>(v,w,cap,n);
}
inline bool encode_hf_bw(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==51){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x03,0x410000u};w[1]={0x02,0x3effffu};n=2;return true;}
    if(v==50){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x03,0x400000u};w[1]={0x02,0x3fffffu};n=2;return true;}
    return batch02::complement<3,2>(v,w,cap,n);
}
inline bool encode_det_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==21){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x6a,0x00049cu};n=1;return true;}
    if(v==20){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x6a,0x0003d7u};n=1;return true;}
    return hall_rate_shared<0x6a>(v,w,cap,n);
}
inline bool encode_det_amt(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==5){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x6d,0x000380u};n=1;return true;}
    if(v==4){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x6d,0x000300u};n=1;return true;}
    return hall_amt_shared<0x6d>(v,w,cap,n);
}
inline bool encode_predelay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,2,0,340))return false;w[0]={0x10,0x472c00u};w[1]={0x13,0x81c600u};n=2;return true;}
    if(v==0){if(!domain(v,w,cap,n,2,0,340))return false;w[0]={0x10,0x470000u};w[1]={0x13,0x819a00u};n=2;return true;}
    return time2<0x10,0x13,44,18176,33178,340>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,10> kMappings{{
    {"bus2","B2 Mix","",0,99,25,nullptr,0,&encode_bus2},
    {"bus3","B3 Mix","",0,99,0,nullptr,0,&encode_bus3},
    {"decay","Decay","",0,99,39,nullptr,0,nullptr,nullptr,&encode_decay,"lf"},
    {"lf","LF Decay","",-99,99,6,nullptr,0,nullptr,nullptr,&encode_lf,"decay"},
    {"diffusion","Diffusion","",0,99,50,nullptr,0,&encode_diffusion},
    {"hf_damp","HF Damp","",0,99,50,nullptr,0,&encode_hf_damp},
    {"hf_bw","HF BW","",0,99,50,nullptr,0,&encode_hf_bw},
    {"det_rate","Det Rate","",0,99,20,nullptr,0,&encode_det_rate},
    {"det_amt","Det Amt","",0,99,4,nullptr,0,&encode_det_amt},
    {"predelay","PreDelay","ms",0,340,0,nullptr,0,&encode_predelay}
}};
inline constexpr std::array<const char*,1> kVariationNames{{"Captured default"}};
inline constexpr std::array<std::array<int,10>,1> kVariationDefaults{{
    {{25,0,39,6,50,50,50,20,4,0}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom03 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==40){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x5c0000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    if(v==39){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x5a0000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_bus3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x019500u};w[1]={0x79,0x7ffc00u};n=2;return true;}
    if(v==0){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x000000u};w[1]={0x79,0x7fff00u};n=2;return true;}
    return batch01::panmix<0x78,0x79>(v,w,cap,n);
}
inline bool encode_decay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==65){if(!domain(v,w,cap,n,4,0,99))return false;w[0]={0x6e,0x530000u};w[1]={0x03,0x4c0000u};w[2]={0x04,0xb40000u};w[3]={0x05,0x52dfffu};n=4;return true;}
    if(v==64){if(!domain(v,w,cap,n,4,0,99))return false;w[0]={0x6e,0x520000u};w[1]={0x03,0x4c0000u};w[2]={0x04,0xb40000u};w[3]={0x05,0x52dfffu};n=4;return true;}
    return room_decay(v,w,cap,n);
}
inline bool encode_lf(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==7){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x5b,0x090000u};n=1;return true;}
    if(v==6){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x5b,0x080000u};n=1;return true;}
    return scalar<0x5b,-99,99,65536,true>(v,w,cap,n);
}
inline bool encode_diffusion(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==51){if(!domain(v,w,cap,n,6,0,99))return false;w[0]={0x07,0x410000u};w[1]={0x09,0xbf0000u};w[2]={0x0a,0x5efdffu};w[3]={0x0b,0x33cc00u};w[4]={0x0c,0xcc3400u};w[5]={0x12,0x6b0a2au};n=6;return true;}
    if(v==50){if(!domain(v,w,cap,n,6,0,99))return false;w[0]={0x07,0x400000u};w[1]={0x09,0xc00000u};w[2]={0x0a,0x5fffffu};w[3]={0x0b,0x330000u};w[4]={0x0c,0xcd0000u};w[5]={0x12,0x6badffu};n=6;return true;}
    return room_diff(v,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==10){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x0d0000u};w[1]={0x6c,0x72ffffu};n=2;return true;}
    if(v==9){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x0c0000u};w[1]={0x6c,0x73ffffu};n=2;return true;}
    return batch02::complement<0x6d,0x6c>(v,w,cap,n);
}
inline bool encode_hf_bw(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==85){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x02,0x6d0000u};w[1]={0x00,0x12ffffu};n=2;return true;}
    if(v==84){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x02,0x6c0000u};w[1]={0x00,0x13ffffu};n=2;return true;}
    return batch02::complement<2,0>(v,w,cap,n);
}
inline bool encode_det_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==27){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x6a,0x000937u};n=1;return true;}
    if(v==26){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x6a,0x000873u};n=1;return true;}
    return hall_rate_shared<0x6a>(v,w,cap,n);
}
inline bool encode_det_amt(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==9){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x68,0x000600u};n=1;return true;}
    if(v==8){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x68,0x000580u};n=1;return true;}
    return hall_amt_shared<0x68>(v,w,cap,n);
}
inline bool encode_predelay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==2){if(!domain(v,w,cap,n,2,0,500))return false;w[0]={0x01,0x166100u};w[1]={0x08,0x50fb00u};n=2;return true;}
    if(v==1){if(!domain(v,w,cap,n,2,0,500))return false;w[0]={0x01,0x164300u};w[1]={0x08,0x50dd00u};n=2;return true;}
    return time2<1,8,30,5669,20671,500>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,10> kMappings{{
    {"bus2","B2 Mix","",0,99,39,nullptr,0,&encode_bus2},
    {"bus3","B3 Mix","",0,99,0,nullptr,0,&encode_bus3},
    {"decay","Decay","",0,99,64,nullptr,0,&encode_decay},
    {"lf","LF Decay","",-99,99,6,nullptr,0,&encode_lf},
    {"diffusion","Diffusion","",0,99,50,nullptr,0,&encode_diffusion},
    {"hf_damp","HF Damp","",0,99,9,nullptr,0,&encode_hf_damp},
    {"hf_bw","HF BW","",0,99,84,nullptr,0,&encode_hf_bw},
    {"det_rate","Det Rate","",0,99,26,nullptr,0,&encode_det_rate},
    {"det_amt","Det Amt","",0,99,8,nullptr,0,&encode_det_amt},
    {"predelay","PreDelay","ms",0,500,1,nullptr,0,&encode_predelay}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"SMALL ROOM","BRIGHT ROOM","DARK CHAMBER","SHORT AMBIENCE"}};
inline constexpr std::array<std::array<int,10>,4> kVariationDefaults{{
    {{39,0,64,6,50,9,84,26,8,1}},
    {{50,0,50,-25,50,0,99,26,8,1}},
    {{39,0,50,50,8,47,75,50,1,1}},
    {{47,0,0,0,8,0,99,26,8,50}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom04 {
inline bool encode_bus1(int raw,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(raw,w,cap,n,2,0,127))return false;
    // Shared original table, with ROM04 transaction anchors at raw 32/33.
    const unsigned q=static_cast<unsigned>(raw);
    w[0]={0x7c,unsigned(rom10::kMixTableB[q])<<8};
    w[1]={0x7d,unsigned(rom10::kMixTableB[127-q])<<8};
    n=2;return true;
}
inline bool encode_feedback(int raw,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(raw,w,cap,n,1,0,127))return false;
    w[0]={0x06,neg24(static_cast<unsigned>(raw)*0x010101u)};n=1;return true;
}
inline bool encode_delay_l(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==351){if(!domain(v,w,cap,n,1,0,2000))return false;w[0]={0x0b,0x292300u};n=1;return true;}
    if(v==350){if(!domain(v,w,cap,n,1,0,2000))return false;w[0]={0x0b,0x290500u};n=1;return true;}
    return time<0x0b,30,1,2000>(v,w,cap,n);
}
inline bool encode_delay_r(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==701){if(!domain(v,w,cap,n,1,0,2000))return false;w[0]={0x0c,0x522700u};n=1;return true;}
    if(v==700){if(!domain(v,w,cap,n,1,0,2000))return false;w[0]={0x0c,0x520900u};n=1;return true;}
    return time<0x0c,30,1,2000>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,4> kMappings{{
    {"bus1","Bus 1 Delay Mix","",0,99,25,nullptr,0,&encode_bus1,nullptr,nullptr,{},true,32},
    {"feedback","Bus 1 Feedback","",0,99,19,nullptr,0,&encode_feedback,nullptr,nullptr,{},true,24},
    {"delay_l","Delay L","ms",0,2000,350,nullptr,0,&encode_delay_l},
    {"delay_r","Delay R","ms",0,2000,700,nullptr,0,&encode_delay_r}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"STEREO BOUNCE","INFINITE LOOP","SLAP","TWIN PEAKS"}};
inline constexpr std::array<std::array<int,4>,4> kVariationDefaults{{
    {{25,19,350,700}},
    {{42,99,1999,2000}},
    {{15,19,30,50}},
    {{15,54,800,100}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom05 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==25){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x350000u};w[1]={0x7d,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_feedback(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==20){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x06,0xe5e5e6u};n=1;return true;}
    if(v==19){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x06,0xe6e6e7u};n=1;return true;}
    return feedback<6>(v,w,cap,n);
}
inline bool encode_delay_l(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==351){if(!domain(v,w,cap,n,1,0,1300))return false;w[0]={0x0b,0x3c5500u};n=1;return true;}
    if(v==350){if(!domain(v,w,cap,n,1,0,1300))return false;w[0]={0x0b,0x3c2900u};n=1;return true;}
    return time<0x0b,44,1,1300>(v,w,cap,n);
}
inline bool encode_delay_r(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==701){if(!domain(v,w,cap,n,1,0,1300))return false;w[0]={0x0c,0x787d00u};n=1;return true;}
    if(v==700){if(!domain(v,w,cap,n,1,0,1300))return false;w[0]={0x0c,0x785100u};n=1;return true;}
    return time<0x0c,44,1,1300>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,4> kMappings{{
    {"bus1","B1 Mix","",0,99,25,nullptr,0,&encode_bus1},
    {"feedback","Feedback","",0,99,19,nullptr,0,&encode_feedback},
    {"delay_l","Delay L","ms",0,1300,350,nullptr,0,&encode_delay_l},
    {"delay_r","Delay R","ms",0,1300,700,nullptr,0,&encode_delay_r}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"STEREO BOUNCE","INFINITE LOOP","SLAP","TWIN PEAKS"}};
inline constexpr std::array<std::array<int,4>,4> kVariationDefaults{{
    {{25,19,350,700}},
    {{42,99,1299,1300}},
    {{25,19,30,50}},
    {{25,54,800,100}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom11 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==50){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x7fff00u};w[1]={0x7d,0x7d0000u};n=2;return true;}
    return batch01::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==26){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x370000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    if(v==25){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x350000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_decay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==55){if(!domain(v,w,cap,n,4,0,99))return false;w[0]={0x6e,0x470000u};w[1]={0x00,0x470000u};w[2]={0x03,0xb90000u};w[3]={0x04,0x589dffu};n=4;return true;}
    if(v==54){if(!domain(v,w,cap,n,4,0,99))return false;w[0]={0x6e,0x460000u};w[1]={0x00,0x460000u};w[2]={0x03,0xba0000u};w[3]={0x04,0x59b7ffu};n=4;return true;}
    return decay4<0x6e,0,3,4>(v,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==31){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x01,0x280000u};w[1]={0x02,0x57ffffu};n=2;return true;}
    if(v==30){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x01,0x270000u};w[1]={0x02,0x58ffffu};n=2;return true;}
    return batch02::complement<1,2>(v,w,cap,n);
}
inline bool encode_comp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==87){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x89,0x531f00u};n=1;return true;}
    if(v==86){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x89,0x50c300u};n=1;return true;}
    return batch04::nonlinear_level<0x89>(v,w,cap,n);
}
inline bool encode_dist_in(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==76){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8f,0x35fa00u};n=1;return true;}
    if(v==75){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8f,0x347200u};n=1;return true;}
    return batch04::nonlinear_level<0x8f>(v,w,cap,n);
}
inline bool encode_dist_out(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==34){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x99,0x069a00u};n=1;return true;}
    if(v==33){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x99,0x063c00u};n=1;return true;}
    return batch04::nonlinear_level<0x99>(v,w,cap,n);
}
inline bool encode_lpf(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==83){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x92,0x6a0000u};n=1;return true;}
    if(v==82){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x92,0x690000u};n=1;return true;}
    return scalar<0x92,0,99,65536,true>(v,w,cap,n);
}
inline bool encode_hpf(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==2){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x91,0x030000u};n=1;return true;}
    if(v==1){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x91,0x020000u};n=1;return true;}
    return scalar<0x91,0,99,65536,true>(v,w,cap,n);
}
inline bool encode_flange(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==18){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x85,0x000189u};n=1;return true;}
    if(v==17){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x85,0x000106u};n=1;return true;}
    return hall_rate_shared<0x85>(v,w,cap,n);
}
inline bool encode_feedback(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x86,0x000000u};n=1;return true;}
    if(v==-1){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x86,0xffe000u};n=1;return true;}
    return scalar<0x86,-99,99,8192,false>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,11> kMappings{{
    {"bus1","B1 Mix","",0,99,50,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,25,nullptr,0,&encode_bus2},
    {"decay","Rev Decay","",0,99,54,nullptr,0,&encode_decay},
    {"hf_damp","HF Damp","",0,99,30,nullptr,0,&encode_hf_damp},
    {"comp","Comp Thrs","",0,99,86,nullptr,0,&encode_comp},
    {"dist_in","Dist In","",0,99,75,nullptr,0,&encode_dist_in},
    {"dist_out","Dist Out","",0,99,33,nullptr,0,&encode_dist_out},
    {"lpf","Dist LPF","",0,99,82,nullptr,0,&encode_lpf},
    {"hpf","Dist HPF","",0,99,1,nullptr,0,&encode_hpf},
    {"flange","Flange Rate","",0,99,17,nullptr,0,&encode_flange},
    {"feedback","System FB","",-99,99,-1,nullptr,0,&encode_feedback}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"SCREAMING LEAD","TUBE AMP IN ROOM","NUTHER VARIATION","WHEEL FEEDBACK"}};
inline constexpr std::array<std::array<int,11>,4> kVariationDefaults{{
    {{50,25,54,30,86,75,33,82,1,17,-1}},
    {{25,25,54,30,86,47,47,70,1,17,0}},
    {{25,25,54,30,86,86,31,70,1,17,0}},
    {{25,25,54,30,86,86,31,70,1,17,0}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom12 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==38){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x580000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    if(v==37){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x550000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_bus3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x019500u};w[1]={0x79,0x7ffc00u};n=2;return true;}
    if(v==0){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x000000u};w[1]={0x79,0x7fff00u};n=2;return true;}
    return batch01::panmix<0x78,0x79>(v,w,cap,n);
}
inline bool encode_dist_in(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==81){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x05,0x420600u};n=1;return true;}
    if(v==80){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x05,0x402700u};n=1;return true;}
    return batch04::nonlinear_level<5>(v,w,cap,n);
}
inline bool encode_dist_out(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==30){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x06,0x04f400u};n=1;return true;}
    if(v==29){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x06,0x04ad00u};n=1;return true;}
    return batch04::nonlinear_level<6>(v,w,cap,n);
}
inline bool encode_dist_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==19){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x85,0x180000u};n=1;return true;}
    if(v==18){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x85,0x170000u};n=1;return true;}
    return scalar<0x85,0,99,65536,true>(v,w,cap,n);
}
inline bool encode_dist_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==5){if(!domain(v,w,cap,n,1,1,25))return false;w[0]={0x00,0x199900u};n=1;return true;}
    if(v==4){if(!domain(v,w,cap,n,1,1,25))return false;w[0]={0x00,0x1fff00u};n=1;return true;}
    return dist_q(v,w,cap,n);
}
inline bool encode_dist_mix(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==59){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x76,0x675d00u};w[1]={0x77,0x4b7d00u};n=2;return true;}
    if(v==58){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x76,0x666c00u};w[1]={0x77,0x4cc300u};n=2;return true;}
    return batch01::panmix<0x76,0x77>(v,w,cap,n);
}
inline bool encode_decay(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return decay12(v,peer,w,cap,n);
}
inline bool encode_lf(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return lf12(v,peer,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==2){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x01,0x030000u};w[1]={0x02,0x7cffffu};n=2;return true;}
    if(v==1){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x01,0x020000u};w[1]={0x02,0x7dffffu};n=2;return true;}
    return batch02::complement<1,2>(v,w,cap,n);
}
inline bool encode_hf_bw(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==87){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x04,0x700000u};w[1]={0x03,0x0fffffu};n=2;return true;}
    if(v==86){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x04,0x6f0000u};w[1]={0x03,0x10ffffu};n=2;return true;}
    return batch02::complement<4,3>(v,w,cap,n);
}
inline bool encode_det_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==31){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x6a,0x000c4au};n=1;return true;}
    if(v==30){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x6a,0x000b85u};n=1;return true;}
    return hall_rate_shared<0x6a>(v,w,cap,n);
}
inline bool encode_det_amt(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==13){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x6d,0x000880u};n=1;return true;}
    if(v==12){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x6d,0x000800u};n=1;return true;}
    return hall_amt_shared<0x6d>(v,w,cap,n);
}
inline bool encode_early(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==20){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x74,0x01a900u};w[1]={0x75,0x01a900u};n=2;return true;}
    if(v==19){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x74,0x017a00u};w[1]={0x75,0x017a00u};n=2;return true;}
    return rom08::early(v,w,cap,n);
}
inline bool encode_chor_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==3){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x90,0x00002eu};n=1;return true;}
    if(v==2){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x90,0x00002cu};n=1;return true;}
    return hall_rate_shared<0x90>(v,w,cap,n);
}
inline bool encode_chor_amt(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==26){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x010800u};n=1;return true;}
    if(v==25){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x010000u};n=1;return true;}
    if(!domain(v,w,cap,n,1))return false;
    w[0]={0x8d,unsigned(v+7)*2048u};n=1;return true;
}
inline bool encode_chor_mix(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==51){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x81,0x5c2c00u};w[1]={0x80,0x58d000u};n=2;return true;}
    if(v==50){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x81,0x5b1100u};w[1]={0x80,0x59f200u};n=2;return true;}
    return batch01::panmix<0x81,0x80>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,17> kMappings{{
    {"bus2","B2 Mix","",0,99,37,nullptr,0,&encode_bus2},
    {"bus3","B3 Mix","",0,99,0,nullptr,0,&encode_bus3},
    {"dist_in","Dist In","",0,99,80,nullptr,0,&encode_dist_in},
    {"dist_out","Dist Out","",0,99,29,nullptr,0,&encode_dist_out},
    {"dist_fc","Dist FC","",0,99,18,nullptr,0,&encode_dist_fc},
    {"dist_q","Dist Q","",1,25,4,nullptr,0,&encode_dist_q},
    {"dist_mix","Dist Mix","",0,99,58,nullptr,0,&encode_dist_mix},
    {"decay","Decay","",0,99,6,nullptr,0,nullptr,nullptr,&encode_decay,"lf"},
    {"lf","LF Decay","",-99,99,5,nullptr,0,nullptr,nullptr,&encode_lf,"decay"},
    {"hf_damp","HF Damp","",0,99,1,nullptr,0,&encode_hf_damp},
    {"hf_bw","HF BW","",0,99,86,nullptr,0,&encode_hf_bw},
    {"det_rate","Det Rate","",0,99,30,nullptr,0,&encode_det_rate},
    {"det_amt","Det Amt","",0,99,12,nullptr,0,&encode_det_amt},
    {"early","Early Lev","",0,99,19,nullptr,0,&encode_early},
    {"chor_rate","Chor Rate","",0,99,2,nullptr,0,&encode_chor_rate},
    {"chor_amt","Chor Amt","",0,99,25,nullptr,0,&encode_chor_amt},
    {"chor_mix","Chor Mix","",0,99,50,nullptr,0,&encode_chor_mix}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"SERIAL DIST+CHOR","PARALLEL EFFECTS","TRACKING FILTER","WAH-WAH ON PEDAL"}};
inline constexpr std::array<std::array<int,17>,4> kVariationDefaults{{
    {{37,0,80,29,18,4,58,6,5,1,86,30,12,19,2,25,50}},
    {{0,25,80,29,14,8,99,6,5,1,86,36,12,19,16,19,50}},
    {{25,0,80,29,2,12,99,6,5,1,86,36,12,19,5,56,50}},
    {{25,0,80,29,4,8,99,6,5,1,86,36,12,19,16,19,50}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom13 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==50){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x7fff00u};w[1]={0x7d,0x7d0000u};n=2;return true;}
    return batch01::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==32){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x470000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    if(v==31){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x450000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==6){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x01,0x080000u};w[1]={0x02,0x77ffffu};n=2;return true;}
    if(v==5){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x01,0x070000u};w[1]={0x02,0x78ffffu};n=2;return true;}
    return batch02::complement<1,2>(v,w,cap,n);
}
inline bool encode_comp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==85){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x89,0x4c3f00u};n=1;return true;}
    if(v==84){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x89,0x4a1500u};n=1;return true;}
    return batch04::nonlinear_level<0x89>(v,w,cap,n);
}
inline bool encode_dist_in(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==88){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8f,0x558c00u};n=1;return true;}
    if(v==87){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8f,0x531f00u};n=1;return true;}
    return batch04::nonlinear_level<0x8f>(v,w,cap,n);
}
inline bool encode_dist_out(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==32){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x99,0x058e00u};n=1;return true;}
    if(v==31){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x99,0x053f00u};n=1;return true;}
    return batch04::nonlinear_level<0x99>(v,w,cap,n);
}
inline bool encode_wah_center(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x90,0x010000u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x90,0x000000u};n=1;return true;}
    return scalar<0x90,0,99,65536,true>(v,w,cap,n);
}
inline bool encode_wah_range(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==51){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x91,0x410000u};n=1;return true;}
    if(v==50){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x91,0x400000u};n=1;return true;}
    return scalar<0x91,-99,99,65536,true>(v,w,cap,n);
}
// ROM13 only: neutral-source callback floor from original OS evidence 9255d09.
 // Provisional binding: A5+6 floor magnitude is the raw Wah Center.
 // Down Time factory vector and AR12 listening threshold support this binding;
 // edited descriptor capture is still required. Do not restrict the UI range.
inline bool raw_range_with_center(int range,int center,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(range,w,cap,n,1,-127,127)||center<0||center>127)return false;
    w[0]={0x91,original_parameter::shifted_byte(std::max(range,-center))};n=1;return true;
}
inline bool raw_center_with_range(int center,int range,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(center,w,cap,n,2,0,127)||range< -127||range>127)return false;
    w[0]={0x90,original_parameter::shifted_byte(center)};
    std::size_t k=0;
    if(!raw_range_with_center(range,center,w+1,cap-1,k))return false;
    n=1+k;return true;
}
inline bool encode_feedback(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x86,0x002000u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x86,0x000000u};n=1;return true;}
    return scalar<0x86,-99,99,8192,false>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,9> kMappings{{
    {"bus1","B1 Mix","",0,99,50,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,31,nullptr,0,&encode_bus2},
    {"hf_damp","HF Damp","",0,99,5,nullptr,0,&encode_hf_damp},
    {"comp","Comp Thrs","",0,99,84,nullptr,0,&encode_comp},
    {"dist_in","Dist In","",0,99,87,nullptr,0,&encode_dist_in},
    {"dist_out","Dist Out","",0,99,31,nullptr,0,&encode_dist_out},
    {"wah_center","Wah Center","",0,99,0,nullptr,0,nullptr,nullptr,&raw_center_with_range,"wah_range",true,0},
    {"wah_range","Wah Range","",-99,99,50,nullptr,0,nullptr,nullptr,&raw_range_with_center,"wah_center",true,64},
    {"feedback","System FB","",-99,99,0,nullptr,0,&encode_feedback}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"SUMPN FOR NUTHIN","JERRYS PATCH","DOWN TIME","MUTRON LIVES"}};
inline constexpr std::array<std::array<int,9>,4> kVariationDefaults{{
    {{50,31,5,84,87,31,0,50,0}},
    {{25,25,28,0,39,99,0,99,0}},
    {{39,31,0,39,50,78,84,-99,0}},
    {{39,31,9,82,78,33,8,0,5}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom17 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==42){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x650000u};w[1]={0x7d,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==51){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x7a0000u};n=2;return true;}
    if(v==50){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x7d0000u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_decay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==73){if(!domain(v,w,cap,n,1,20,10000))return false;w[0]={0x6e,0x1c0000u};n=1;return true;}
    if(v==71){if(!domain(v,w,cap,n,1,20,10000))return false;w[0]={0x6e,0x1b0000u};n=1;return true;}
    return plate_decay(v,w,cap,n);
}
inline bool encode_predelay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,2,0,500))return false;w[0]={0x37,0x609700u};w[1]={0x22,0xafb200u};n=2;return true;}
    if(v==0){if(!domain(v,w,cap,n,2,0,500))return false;w[0]={0x37,0x607900u};w[1]={0x22,0xaf9400u};n=2;return true;}
    return time2<0x37,0x22,30,24697,44948,500>(v,w,cap,n);
}
inline bool encode_hf_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x010000u};w[1]={0x6c,0x7effffu};n=2;return true;}
    if(v==0){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x6d,0x000000u};w[1]={0x6c,0x7fffffu};n=2;return true;}
    return batch02::complement<0x6d,0x6c>(v,w,cap,n);
}
inline bool encode_diff1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==80){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x500000u};w[1]={0x76,0xb00000u};n=2;return true;}
    if(v==79){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x75,0x4f0000u};w[1]={0x76,0xb10000u};n=2;return true;}
    return batch02::bipolar_pair<0x75,0x76,false>(v,w,cap,n);
}
inline bool encode_diff2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return batch02::bipolar_pair<0x77,0x89,false>(v,w,cap,n);
}
inline bool encode_define(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==52){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x71,0x430000u};w[1]={0x72,0xbd0000u};n=2;return true;}
    if(v==51){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x71,0x420000u};w[1]={0x72,0xbe0000u};n=2;return true;}
    return batch02::bipolar_pair<0x71,0x72,true>(v,w,cap,n);
}
inline bool encode_er1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa0,0x010000u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa0,0x000000u};n=1;return true;}
    return scalar<0xa0,-99,99,65536,true>(v,w,cap,n);
}
inline bool encode_er2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa1,0x010000u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa1,0x000000u};n=1;return true;}
    return scalar<0xa1,-99,99,65536,true>(v,w,cap,n);
}
inline bool encode_er3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa2,0x010000u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa2,0x000000u};n=1;return true;}
    return scalar<0xa2,-99,99,65536,true>(v,w,cap,n);
}
inline bool encode_er4(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa3,0x010000u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa3,0x000000u};n=1;return true;}
    return scalar<0xa3,-99,99,65536,true>(v,w,cap,n);
}
inline bool encode_balance(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==-4){if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0xa5,0x770000u};w[1]={0xa4,0x7fff00u};n=2;return true;}
    if(v==-5){if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0xa5,0x750000u};w[1]={0xa4,0x7fff00u};n=2;return true;}
    return batch02::plate_balance(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,13> kMappings{{
    {"bus1","B1 Mix","",0,99,42,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,50,nullptr,0,&encode_bus2},
    {"decay","Decay","10ms",20,10000,71,nullptr,0,&encode_decay},
    {"predelay","PreDelay","ms",0,500,0,nullptr,0,&encode_predelay},
    {"hf_damp","HF Damp","",0,99,0,nullptr,0,&encode_hf_damp},
    {"diff1","Diffus 1","",0,99,79,nullptr,0,&encode_diff1},
    {"diff2","Diffus 2","",0,99,2,nullptr,0,&encode_diff2},
    {"define","Definition","",0,99,51,nullptr,0,&encode_define},
    {"er1","ER 1","",-99,99,0,nullptr,0,&encode_er1},
    {"er2","ER 2","",-99,99,0,nullptr,0,&encode_er2},
    {"er3","ER 3","",-99,99,0,nullptr,0,&encode_er3},
    {"er4","ER 4","",-99,99,0,nullptr,0,&encode_er4},
    {"balance","Balance","",-99,99,-5,nullptr,0,&encode_balance}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"SHORT PLATE","CLASSIC PLATE","SLAMMIN","IN EXCESS"}};
inline constexpr std::array<std::array<int,13>,4> kVariationDefaults{{
    {{42,50,71,0,0,79,2,51,0,0,0,0,-5}},
    {{13,35,372,0,68,79,2,55,0,0,0,0,0}},
    {{47,30,20,0,0,99,2,52,27,15,21,20,0}},
    {{30,30,424,0,0,99,2,62,0,0,0,0,0}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom27 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==76){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x320000u};n=2;return true;}
    if(v==75){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x338000u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_bus3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x019500u};w[1]={0x79,0x7ffc00u};n=2;return true;}
    if(v==0){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x000000u};w[1]={0x79,0x7fff00u};n=2;return true;}
    return batch01::panmix<0x78,0x79>(v,w,cap,n);
}
inline bool encode_dist_in(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0xa2,0x000b00u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0xa2,0x000000u};n=1;return true;}
    return batch04::nonlinear_level<0xa2>(v,w,cap,n);
}
inline bool encode_dist_out(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==91){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x91,0x5ffc00u};n=1;return true;}
    if(v==90){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x91,0x5d4300u};n=1;return true;}
    return batch04::nonlinear_level<0x91>(v,w,cap,n);
}
inline bool encode_pre_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==2){if(!domain(v,w,cap,n,1,1,99))return false;w[0]={0xa0,0x020000u};n=1;return true;}
    if(v==1){if(!domain(v,w,cap,n,1,1,99))return false;w[0]={0xa0,0x010000u};n=1;return true;}
    return scalar<0xa0,1,99,65536,false>(v,w,cap,n);
}
inline bool encode_pre_env(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==27){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa4,0x230000u};n=1;return true;}
    if(v==26){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xa4,0x220000u};n=1;return true;}
    return scalar<0xa4,-99,99,65536,true>(v,w,cap,n);
}
inline bool encode_post_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==2){if(!domain(v,w,cap,n,1,1,99))return false;w[0]={0xb0,0x020000u};n=1;return true;}
    if(v==1){if(!domain(v,w,cap,n,1,1,99))return false;w[0]={0xb0,0x010000u};n=1;return true;}
    return scalar<0xb0,1,99,65536,false>(v,w,cap,n);
}
inline bool encode_post_env(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==79){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xb4,0x650000u};n=1;return true;}
    if(v==78){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0xb4,0x640000u};n=1;return true;}
    return scalar<0xb4,-99,99,65536,true>(v,w,cap,n);
}
inline bool encode_attack(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==20000){if(!domain(v,w,cap,n,1,50,10000000))return false;w[0]={0x8c,0x7fc91eu};n=1;return true;}
    if(v==15000){if(!domain(v,w,cap,n,1,50,10000000))return false;w[0]={0x8c,0x7fb6d3u};n=1;return true;}
    return attack_us<0x8c>(v,w,cap,n);
}
inline bool encode_release(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==100){if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7ff506u};n=1;return true;}
    if(v==90){if(!domain(v,w,cap,n,1,1,10000))return false;w[0]={0x8d,0x7ff3ceu};n=1;return true;}
    return release_ms<0x8d>(v,w,cap,n);
}
inline bool encode_pre_hp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,0,1000))return false;w[0]={0x9c,0x7ff104u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,0,1000))return false;w[0]={0x9c,0x7fff9cu};n=1;return true;}
    return batch04::pole<0x9c,true,0,1000>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,11> kMappings{{
    {"bus2","B2 Mix","",0,99,75,nullptr,0,&encode_bus2},
    {"bus3","B3 Mix","",0,99,0,nullptr,0,&encode_bus3},
    {"dist_in","Dist In","",0,99,0,nullptr,0,&encode_dist_in},
    {"dist_out","Dist Out","",0,99,90,nullptr,0,&encode_dist_out},
    {"pre_fc","Pre VCF FC","",1,99,1,nullptr,0,&encode_pre_fc},
    {"pre_env","Pre Env","",-99,99,26,nullptr,0,&encode_pre_env},
    {"post_fc","Post VCF FC","",1,99,1,nullptr,0,&encode_post_fc},
    {"post_env","Post Env","",-99,99,78,nullptr,0,&encode_post_env},
    {"attack","Attack","us",50,10000000,15000,nullptr,0,&encode_attack},
    {"release","Release","ms",1,10000,90,nullptr,0,&encode_release},
    {"pre_hp","Pre HP","Hz",0,1000,0,nullptr,0,&encode_pre_hp}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"TOUCH WOW","SOLO VCF","JIMI WAH","SYNTH FILTER"}};
inline constexpr std::array<std::array<int,11>,4> kVariationDefaults{{
    {{75,0,0,90,1,26,1,78,15000,90,0}},
    {{54,0,35,75,19,54,10,27,13000,11,70}},
    {{66,0,51,56,39,-3,58,-5,50,13,80}},
    {{38,0,0,77,99,-11,94,-22,50000,7,0}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom31 {
inline bool encode_out_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==17){if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x90,0x039000u};n=1;return true;}
    if(v==16){if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x90,0x032d00u};n=1;return true;}
    return batch04::db_gain<0x90,0xff,-48,24>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,1> kMappings{{
    {"out_gain","Out Gain","dB",-48,24,16,nullptr,0,&encode_out_gain}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"4-12 GUITAR AMP","OPEN BACK AMP","AMP+DIRECT","STEREO ENHANCER"}};
inline constexpr std::array<std::array<int,1>,4> kVariationDefaults{{
    {{16}},
    {{16}},
    {{16}},
    {{19}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom32 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==76){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x320000u};n=2;return true;}
    if(v==75){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x338000u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_mid1_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==101){if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0x8012e0u};w[1]={0x5c,0x7fed20u};n=2;return true;}
    if(v==100){if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x5b,0x8012b0u};w[1]={0x5c,0x7fed50u};n=2;return true;}
    return batch04::eq_mid<0x5b,0x5c>(v,w,cap,n);
}
inline bool encode_mid1_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==3){if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x00b500u};w[1]={0x5a,0xff4b00u};n=2;return true;}
    if(v==2){if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x59,0x00a100u};w[1]={0x5a,0xff5f00u};n=2;return true;}
    return batch04::db_gain<0x59,0x5a,-48,24>(v,w,cap,n);
}
inline bool encode_mid1_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==9){if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x7a0000u};w[1]={0x5e,0x860000u};n=2;return true;}
    if(v==8){if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x5d,0x780000u};w[1]={0x5e,0x880000u};n=2;return true;}
    return batch04::eq_q<0x5d,0x5e>(v,w,cap,n);
}
inline bool encode_mid2_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==771){if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x81b1a9u};w[1]={0x62,0x7e4e57u};n=2;return true;}
    if(v==770){if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x61,0x81b05cu};w[1]={0x62,0x7e4fa4u};n=2;return true;}
    return batch04::eq_mid<0x61,0x62>(v,w,cap,n);
}
inline bool encode_mid2_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==-31){if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x000390u};w[1]={0x60,0xfffc70u};n=2;return true;}
    if(v==-32){if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x5f,0x00032du};w[1]={0x60,0xfffcd3u};n=2;return true;}
    return batch04::db_gain<0x5f,0x60,-48,24>(v,w,cap,n);
}
inline bool encode_mid2_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==11){if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x7e0000u};w[1]={0x64,0x820000u};n=2;return true;}
    if(v==10){if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x63,0x7c0000u};w[1]={0x64,0x840000u};n=2;return true;}
    return batch04::eq_q<0x63,0x64>(v,w,cap,n);
}
inline bool encode_mid3_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==6333){if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x67,0xe25a79u};w[1]={0x68,0x1da587u};n=2;return true;}
    if(v==6332){if(!domain(v,w,cap,n,2,0,9999))return false;w[0]={0x67,0xe253c4u};w[1]={0x68,0x1dac3cu};n=2;return true;}
    return batch04::eq_mid<0x67,0x68>(v,w,cap,n);
}
inline bool encode_mid3_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==6){if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x65,0x010000u};w[1]={0x66,0xff0000u};n=2;return true;}
    if(v==5){if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x65,0x00e400u};w[1]={0x66,0xff1c00u};n=2;return true;}
    return batch04::db_gain<0x65,0x66,-48,24>(v,w,cap,n);
}
inline bool encode_mid3_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==10){if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x72,0x7c0000u};w[1]={0x73,0x840000u};n=2;return true;}
    if(v==9){if(!domain(v,w,cap,n,2,1,18))return false;w[0]={0x72,0x7a0000u};w[1]={0x73,0x860000u};n=2;return true;}
    return batch04::eq_q<0x72,0x73>(v,w,cap,n);
}
inline bool encode_out_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==2){if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x90,0x00a100u};n=1;return true;}
    if(v==1){if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x90,0x008f00u};n=1;return true;}
    return batch04::db_gain<0x90,0xff,-48,24>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,11> kMappings{{
    {"bus2","B2 Mix","",0,99,75,nullptr,0,&encode_bus2},
    {"mid1_fc","Mid 1 FC","Hz",0,9999,100,nullptr,0,&encode_mid1_fc},
    {"mid1_gain","Mid 1 Gain","dB",-48,24,2,nullptr,0,&encode_mid1_gain},
    {"mid1_q","Mid 1 Q","",1,18,8,nullptr,0,&encode_mid1_q},
    {"mid2_fc","Mid 2 FC","Hz",0,9999,770,nullptr,0,&encode_mid2_fc},
    {"mid2_gain","Mid 2 Gain","dB",-48,24,-32,nullptr,0,&encode_mid2_gain},
    {"mid2_q","Mid 2 Q","",1,18,10,nullptr,0,&encode_mid2_q},
    {"mid3_fc","Mid 3 FC","Hz",0,9999,6332,nullptr,0,&encode_mid3_fc},
    {"mid3_gain","Mid 3 Gain","dB",-48,24,5,nullptr,0,&encode_mid3_gain},
    {"mid3_q","Mid 3 Q","",1,18,9,nullptr,0,&encode_mid3_q},
    {"out_gain","Out Gain","dB",-48,24,1,nullptr,0,&encode_out_gain}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"BRITISH CLASSIC","60S CAR RADIO","STRAIGHT SPKR","MID BOOST"}};
inline constexpr std::array<std::array<int,11>,4> kVariationDefaults{{
    {{75,100,2,8,770,-32,10,6332,5,9,1}},
    {{75,120,0,3,100,10,3,2675,15,3,4}},
    {{75,200,0,1,1200,0,1,4000,0,1,0}},
    {{75,6725,5,2,3143,12,1,256,12,3,-7}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom50 {
inline bool encode_highpass(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==700){if(!domain(v,w,cap,n,1,4,8000))return false;w[0]={0x67,0x11cfc2u};n=1;return true;}
    if(v==600){if(!domain(v,w,cap,n,1,4,8000))return false;w[0]={0x67,0x0f2337u};n=1;return true;}
    return filter_revision::detector_highpass<0x67>(v,w,cap,n);
}
inline bool encode_filter_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0xa0,0x008f00u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,-48,48))return false;w[0]={0xa0,0x008000u};n=1;return true;}
    return batch04::db_gain<0xa0,0xff,-48,48>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,3> kMappings{{
    {"highpass","High Pass","Hz",4,8000,600,nullptr,0,&encode_highpass},
    {"filter_gain","Filter Gain","dB",-48,48,0,nullptr,0,&encode_filter_gain},
    {"lowpass","Low Pass","Hz",100,15000,15000,nullptr,0,&filter_revision::detector_lowpass<0x57>}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"EXCITER","SIXTIES CURVE","HYPED CURVE","SERIOUS BOTTOM"}};
inline constexpr std::array<std::array<int,3>,4> kVariationDefaults{{
    {{600,0,15000}},
    {{100,6,2000}},
    {{210,14,8000}},
    {{4,37,100}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}
} // namespace trollfx::es5510::batch06

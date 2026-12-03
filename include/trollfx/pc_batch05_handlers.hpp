// SPDX-License-Identifier: GPL-3.0-only
// Batch 05 original-program listening candidates. Full-domain conversions are
// provisional except where directly recovered and validated. Captured anchors
// override candidate formulas. No host rotary state machine implemented yet.
#pragma once
#include "trollfx/verified_calculations.hpp"
#include "trollfx/pc_batch04_handlers.hpp"
namespace trollfx::es5510::batch05 {
using rom08::Write;
using rom08::domain;
using rom08::near_raw;
using rom08::neg24;
inline constexpr std::array<unsigned,119> kRate{{5,8,11,15,19,23,28,33,38,44,50,57,64,71,79,88,97,107,117,128,140,152,165,179,194,209,226,244,262,282,303,325,349,374,400,428,457,488,521,555,592,631,671,714,760,808,858,911,967,1027,1089,1154,1224,1297,1373,1454,1539,1629,1723,1822,1927,2036,2152,2273,2401,2536,2677,2825,2982,3146,3318,3500,3690,3890,4100,4321,4553,4796,5052,5321,5603,5899,6209,6535,6878,7237,7614,8009,8424,8859,9316,9795,10298,10825,11377,11957,12564,13202,13870,14570,15304,16074,16881,17727,18613,19542,20515,21535,22603,23723,24896,26125,27413,28762,30174,31654,33204,34827,36527}};
template<unsigned Gpr>
inline bool rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;w[0]={Gpr,kRate[unsigned(v)]};n=1;return true;
}
template<unsigned Gpr,unsigned Scale,int Min=0,int Max=99,bool Raw=true>
inline bool scalar(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,Min,Max))return false;
    const int a=Raw?(v<0?-int(near_raw(unsigned(-v))):int(near_raw(unsigned(v)))):v;
    w[0]={Gpr,(std::uint32_t(a*int(Scale)))&0xffffffu};n=1;return true;
}
template<unsigned Gpr,int Offset,int Max>
inline bool delay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,0,Max))return false;
    const unsigned words=unsigned(v*30+Offset);if(words>65535)return false;
    w[0]={Gpr,words<<8};n=1;return true;
}
inline bool rotor_decay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,4))return false;const auto q=near_raw(v),a=q<<16;
    w[0]={0x6e,a};w[1]={0x71,a};w[2]={0x72,neg24(a)};w[3]={0x73,0x7fffffu-q*q*512u};n=4;return true;
}
inline bool rotor_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2))return false;const auto a=near_raw(v)<<16;
    w[0]={1,a};w[1]={2,0x7fffffu-a};n=2;return true;
}
inline bool phase(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,0,1))return false;w[0]={0x91,v?0x010101u:0u};n=1;return true;
}
inline bool sample_hold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,0,100))return false;w[0]={0x99,v?kRate[unsigned(v-1)]:0x7fffffu};n=1;return true;
}
inline bool eight_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,8))return false;
    // Candidate shared table shape, offset 19 chosen to match observed ratio 5->6.
    // Eight voice multipliers are calibrated at v=5; v=6 uses exact group.
    constexpr unsigned a[8]={828,1306,870,974,1189,1219,1365,1059};
    constexpr unsigned b[8]={892,1407,937,1049,1280,1312,1470,1141};
    for(unsigned i=0;i<8;++i)w[i]={static_cast<std::uint8_t>(0x90+i),v==6?b[i]:(a[i]*kRate[unsigned(v+19)]+97u)/194u};
    n=8;return true;
}
inline bool quality(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,6,0,1))return false;
    constexpr unsigned regs[6]={0x04,0x07,0x0a,0xa0,0x61,0x64};
    constexpr unsigned words[2][6]={{0x0667de,0x0667de,0x002f1f,0x7fffee,0x044446,0x044446},{0x03cfe1,0x03cfe1,0x004f40,0x7fffcf,0x028978,0x028978}};
    for(unsigned i=0;i<6;++i)w[i]={static_cast<std::uint8_t>(regs[i]),words[v][i]};n=6;return true;
}
template<unsigned Gpr,bool Ddl>
inline bool pitch_candidate(int semi,int fine,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(semi,w,cap,n,1,-12,12)||fine< -99||fine>99)return false;
    // Pitch ratio approximation, not recovered host arithmetic. Bound 24-bit.
    const int q=fine<0?-int(near_raw(unsigned(-fine))):int(near_raw(unsigned(fine)));
    double c;
    if constexpr(Ddl)c=-4546.0*(std::pow(2.0,semi/12.0+q/1536.0)-1.0);
    else c=8388608.0*(std::pow(2.0,semi/12.0)-1.0)+std::pow(2.0,semi/12.0)*q*(q<0?3677.0:3892.0);
    w[0]={Gpr,std::uint32_t(std::llround(std::clamp(c,-8388608.0,8388607.0)))&0xffffffu};n=1;return true;
}
template<unsigned A,unsigned B>
inline bool voice_pan(int pan,int vol,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(pan,w,cap,n,2,-99,99)||vol<0||vol>99)return false;
    // Complementary indices into the existing 128-word sine table.
    // Checkpoint 3644f77: all 128 directly recovered words.
    // Eight full-volume pitch pairs reproduced; keep prior index policy.
    // Display-to-raw pan index and intermediate volume remain provisional.
    const unsigned i=unsigned((pan+99)*127+99)/198u;
    const unsigned volume=unsigned(vol*32767+49)/99u;
    w[0]={A,(unsigned(verified_calculations::kSharedSine[127-i])*volume)>>7};
    w[1]={B,(unsigned(verified_calculations::kSharedSine[i])*volume)>>7};n=2;return true;
}
template<unsigned A,unsigned B>
inline bool voice_vol(int vol,int pan,Write* w,std::size_t cap,std::size_t& n) noexcept {return voice_pan<A,B>(pan,vol,w,cap,n);}

namespace rom09 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==25){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x350000u};w[1]={0x7d,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==26){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x370000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    if(v==25){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x350000u};w[1]={0x7b,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_decay(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==26){if(!domain(v,w,cap,n,4,0,99))return false;w[0]={0x6e,0x210000u};w[1]={0x71,0x210000u};w[2]={0x72,0xdf0000u};w[3]={0x73,0x777dffu};n=4;return true;}
    if(v==25){if(!domain(v,w,cap,n,4,0,99))return false;w[0]={0x6e,0x200000u};w[1]={0x71,0x200000u};w[2]={0x72,0xe00000u};w[3]={0x73,0x77ffffu};n=4;return true;}
    return rotor_decay(v,w,cap,n);
}
inline bool encode_damp(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==26){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x01,0x210000u};w[1]={0x02,0x5effffu};n=2;return true;}
    if(v==25){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x01,0x200000u};w[1]={0x02,0x5fffffu};n=2;return true;}
    return rotor_damp(v,w,cap,n);
}
inline bool encode_diff(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==26){if(!domain(v,w,cap,n,3,0,99))return false;w[0]={0x5a,0x210000u};w[1]={0x5b,0xdf0000u};w[2]={0x5c,0x777dffu};n=3;return true;}
    if(v==25){if(!domain(v,w,cap,n,3,0,99))return false;w[0]={0x5a,0x200000u};w[1]={0x5b,0xe00000u};w[2]={0x5c,0x77ffffu};n=3;return true;}
    return batch01::rev_diffuse(v,w,cap,n);
}
inline bool encode_dist_in(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==26){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x04,0x038100u};n=1;return true;}
    if(v==25){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x04,0x034f00u};n=1;return true;}
    return batch04::nonlinear_level<0x04>(v,w,cap,n);
}
inline bool encode_dist_out(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==51){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x05,0x157d00u};n=1;return true;}
    if(v==50){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x05,0x14e100u};n=1;return true;}
    return batch04::nonlinear_level<0x05>(v,w,cap,n);
}
inline bool encode_speaker(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==32){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x06,0x290000u};n=1;return true;}
    if(v==31){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x06,0x280000u};n=1;return true;}
    return scalar<0x06,65536,0,99,true>(v,w,cap,n);
}
inline bool encode_filter(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==90){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x07,0x730000u};n=1;return true;}
    if(v==89){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x07,0x720000u};n=1;return true;}
    return scalar<0x07,65536,0,99,true>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,13> kMappings{{
    {"bus1","B1 Mix","",0,99,25,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,25,nullptr,0,&encode_bus2},
    {"decay","Rev Decay","",0,99,25,nullptr,0,&encode_decay},
    {"damp","HF Damp","",0,99,25,nullptr,0,&encode_damp},
    {"diff","Diffusion","",0,99,25,nullptr,0,&encode_diff},
    {"dist_in","Dist In","",0,99,25,nullptr,0,&encode_dist_in},
    {"dist_out","Dist Out","",0,99,50,nullptr,0,&encode_dist_out},
    {"speaker","Spkr Gain","",0,99,31,nullptr,0,&encode_speaker},
    {"filter","Dist Filt","",0,99,89,nullptr,0,&encode_filter},
    {"rotor_fast","Rotor Fast","",0,99,75,nullptr,0,nullptr,nullptr,nullptr,{},true,96,1},
    {"rotor_slow","Rotor Slow","",0,99,1,nullptr,0,nullptr,nullptr,nullptr,{},true,1,2},
    {"rotor_inertia","Rotor Inertia","",0,99,39,nullptr,0,nullptr,nullptr,nullptr,{},true,50,3},
    {"rotor_switch","Rotor Fast/Slow","",0,1,0,nullptr,0,nullptr,nullptr,nullptr,{},false,INT32_MIN,4}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"ROTORY OVERDRIVE","CLEAN 122","PRESSURE SWITCH","PATCH SEL SWITCH"}};
inline constexpr std::array<std::array<int,13>,4> kVariationDefaults{{
    {{25,25,25,25,25,25,50,31,89,75,1,39,0}},
    {{25,25,25,25,25,50,0,68,50,75,1,39,0}},
    {{25,25,25,25,25,25,50,31,89,75,1,39,0}},
    {{25,25,25,25,25,19,94,25,50,75,5,50,0}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom26 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==51){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x7a0000u};n=2;return true;}
    if(v==50){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x7d0000u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_bus3(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x019500u};w[1]={0x79,0x7ffc00u};n=2;return true;}
    if(v==0){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x78,0x000000u};w[1]={0x79,0x7fff00u};n=2;return true;}
    return batch01::panmix<0x78,0x79>(v,w,cap,n);
}
inline bool encode_delay_l(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==17){if(!domain(v,w,cap,n,1,0,845))return false;w[0]={0x6a,0x020700u};n=1;return true;}
    if(v==16){if(!domain(v,w,cap,n,1,0,845))return false;w[0]={0x6a,0x01e900u};n=1;return true;}
    return delay<0x6a,9,845>(v,w,cap,n);
}
inline bool encode_delay_r(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==26){if(!domain(v,w,cap,n,1,0,845))return false;w[0]={0x6b,0x031500u};n=1;return true;}
    if(v==25){if(!domain(v,w,cap,n,1,0,845))return false;w[0]={0x6b,0x02f700u};n=1;return true;}
    return delay<0x6b,9,845>(v,w,cap,n);
}
inline bool encode_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==32){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x90,0x00015du};n=1;return true;}
    if(v==31){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x90,0x000145u};n=1;return true;}
    return rate<0x90>(v,w,cap,n);
}
inline bool encode_width(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==3){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x005d00u};n=1;return true;}
    if(v==2){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x003e00u};n=1;return true;}
    return scalar<0x8d,7936,0,99,false>(v,w,cap,n);
}
inline bool encode_lr_lfo_phase(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,0,1))return false;w[0]={0x91,0x010101u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,0,1))return false;w[0]={0x91,0x000000u};n=1;return true;}
    return phase(v,w,cap,n);
}
inline bool encode_regen(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8a,0x010000u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8a,0x000000u};n=1;return true;}
    return scalar<0x8a,65536,-99,99,true>(v,w,cap,n);
}
inline bool encode_cross(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x89,0x010000u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x89,0x000000u};n=1;return true;}
    return scalar<0x89,65536,-99,99,true>(v,w,cap,n);
}
inline bool encode_damping(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0xa0,0x010000u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0xa0,0x000000u};n=1;return true;}
    return scalar<0xa0,65536,0,99,true>(v,w,cap,n);
}
inline bool encode_bass_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x56,0x008f00u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,-48,24))return false;w[0]={0x56,0x008000u};n=1;return true;}
    return batch04::db_gain<0x56,0xff,-48,24>(v,w,cap,n);
}
inline bool encode_treble_fc(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==2){if(!domain(v,w,cap,n,2,1,15))return false;w[0]={0x67,0x52d1d1u};w[1]={0x68,0xad2e2fu};n=2;return true;}
    if(v==1){if(!domain(v,w,cap,n,2,1,15))return false;w[0]={0x67,0x677995u};w[1]={0x68,0x98866bu};n=2;return true;}
    return batch04::treble_freq(v,w,cap,n);
}
inline bool encode_treble_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x65,0x008f00u};w[1]={0x66,0xff7100u};n=2;return true;}
    if(v==0){if(!domain(v,w,cap,n,2,-48,24))return false;w[0]={0x65,0x008000u};w[1]={0x66,0xff8000u};n=2;return true;}
    return batch04::db_gain<0x65,0x66,-48,24>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,13> kMappings{{
    {"bus2","B2 Mix","",0,99,50,nullptr,0,&encode_bus2},
    {"bus3","B3 Mix","",0,99,0,nullptr,0,&encode_bus3},
    {"delay_l","Delay L","ms",0,845,16,nullptr,0,&encode_delay_l},
    {"delay_r","Delay R","ms",0,845,25,nullptr,0,&encode_delay_r},
    {"rate","Rate","",0,99,31,nullptr,0,&encode_rate},
    {"width","Width","",0,99,2,nullptr,0,&encode_width},
    {"lr_lfo_phase","L/R LFO","",0,1,0,nullptr,0,&encode_lr_lfo_phase},
    {"regen","Regen","",-99,99,0,nullptr,0,&encode_regen},
    {"cross","Cross Regen","",-99,99,0,nullptr,0,&encode_cross},
    {"damping","Regen Damp","",0,99,0,nullptr,0,&encode_damping},
    {"bass_gain","Bass Gain","dB",-48,24,0,nullptr,0,&encode_bass_gain},
    {"treble_fc","Treble FC","kHz",1,15,1,nullptr,0,&encode_treble_fc},
    {"treble_gain","Treble Gain","dB",-48,24,0,nullptr,0,&encode_treble_gain}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"WIDE SPREAD","PING PONG","SLAPS","DAMPED"}};
inline constexpr std::array<std::array<int,13>,4> kVariationDefaults{{
    {{50,0,16,25,31,2,0,0,0,0,0,1,0}},
    {{30,0,500,500,31,2,0,0,67,0,0,1,0}},
    {{30,0,80,101,31,2,0,0,67,0,0,1,0}},
    {{24,0,250,250,31,2,0,0,68,66,0,1,0}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom37 {
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==86){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x1b0000u};n=2;return true;}
    if(v==85){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x1d0000u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==31){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8e,0x000145u};n=1;return true;}
    if(v==30){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8e,0x00012fu};n=1;return true;}
    return rate<0x8e>(v,w,cap,n);
}
inline bool encode_width(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==80){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x670000u};n=1;return true;}
    if(v==79){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x660000u};n=1;return true;}
    return scalar<0x8d,65536,0,99,true>(v,w,cap,n);
}
inline bool encode_center(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==-20){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8c,0xe60000u};n=1;return true;}
    if(v==-21){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8c,0xe50000u};n=1;return true;}
    return scalar<0x8c,65536,-99,99,true>(v,w,cap,n);
}
inline bool encode_phase_fb(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==84){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8a,0x6c0000u};n=1;return true;}
    if(v==83){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x8a,0x6b0000u};n=1;return true;}
    return scalar<0x8a,65536,-99,99,true>(v,w,cap,n);
}
inline bool encode_notch(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==81){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x98,0x686868u};n=1;return true;}
    if(v==80){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x98,0x676767u};n=1;return true;}
    if(!domain(v,w,cap,n,1,-99,99))return false;
    // Original selector 16 replicates the unsigned raw byte into all three lanes.
    // Keep existing display-to-raw selection; correct only payload packing.
    const auto raw = v < 0 ? -static_cast<int>(near_raw(-v)) : static_cast<int>(near_raw(v));
    w[0]={0x98,(static_cast<unsigned>(raw)&255u)*0x010101u};n=1;return true;
}
inline bool encode_sample_hold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,0,100))return false;w[0]={0x99,0x000005u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,0,100))return false;w[0]={0x99,0x7fffffu};n=1;return true;}
    return sample_hold(v,w,cap,n);
}
inline bool encode_delay_l(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==751){if(!domain(v,w,cap,n,1,0,1600))return false;w[0]={0x02,0x580b00u};n=1;return true;}
    if(v==750){if(!domain(v,w,cap,n,1,0,1600))return false;w[0]={0x02,0x57ed00u};n=1;return true;}
    return delay<0x02,9,1600>(v,w,cap,n);
}
inline bool encode_delay_r(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==501){if(!domain(v,w,cap,n,1,0,1600))return false;w[0]={0x47,0x3abf00u};n=1;return true;}
    if(v==500){if(!domain(v,w,cap,n,1,0,1600))return false;w[0]={0x47,0x3aa100u};n=1;return true;}
    return delay<0x47,9,1600>(v,w,cap,n);
}
inline bool encode_feedback(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==25){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x89,0x200000u};n=1;return true;}
    if(v==24){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x89,0x1f0000u};n=1;return true;}
    return scalar<0x89,65536,-99,99,true>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,10> kMappings{{
    {"bus2","B2 Mix","",0,99,85,nullptr,0,&encode_bus2},
    {"rate","Rate","",0,99,30,nullptr,0,&encode_rate},
    {"width","Phaser Width","",0,99,79,nullptr,0,&rom08::raw_scalar<0x8d>,nullptr,nullptr,{},true,101},
    {"center","Phaser Center","",-99,99,-21,nullptr,0,&rom08::raw_scalar<0x8c,true>,nullptr,nullptr,{},true,-27},
    {"phase_fb","Phaser Feedback","",-99,99,83,nullptr,0,&rom08::raw_scalar<0x8a,true>,nullptr,nullptr,{},true,107},
    {"notch","Notch Depth","",-99,99,80,nullptr,0,&rom08::raw_scalar<0x98,true,true>,nullptr,nullptr,{},true,103},
    {"sample_hold","S/H Rate","",0,100,0,nullptr,0,&encode_sample_hold},
    {"delay_l","Delay L","ms",0,1600,750,nullptr,0,&encode_delay_l},
    {"delay_r","Delay R","ms",0,1600,500,nullptr,0,&encode_delay_r},
    {"feedback","Delay Feedback","",-99,99,24,nullptr,0,&rom08::raw_scalar<0x89,true>,nullptr,nullptr,{},true,31}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"JUST A PHASE","CLAV PHASE","SUBTLE PHASE","WILD SOLO"}};
inline constexpr std::array<std::array<int,10>,4> kVariationDefaults{{
    {{85,30,79,-21,83,80,0,750,500,24}},
    {{83,32,62,-16,79,99,0,738,369,14}},
    {{84,28,13,75,51,99,0,500,1000,0}},
    {{91,79,69,3,90,78,73,369,246,4}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom38 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==52){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x7fff00u};w[1]={0x7d,0x750000u};n=2;return true;}
    return batch01::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==6){if(!domain(v,w,cap,n,8,0,99))return false;w[0]={0x90,0x00037cu};w[1]={0x91,0x00057fu};w[2]={0x92,0x0003a9u};w[3]={0x93,0x000419u};w[4]={0x94,0x000500u};w[5]={0x95,0x000520u};w[6]={0x96,0x0005beu};w[7]={0x97,0x000475u};n=8;return true;}
    if(v==5){if(!domain(v,w,cap,n,8,0,99))return false;w[0]={0x90,0x00033cu};w[1]={0x91,0x00051au};w[2]={0x92,0x000366u};w[3]={0x93,0x0003ceu};w[4]={0x94,0x0004a5u};w[5]={0x95,0x0004c3u};w[6]={0x96,0x000555u};w[7]={0x97,0x000423u};n=8;return true;}
    return eight_rate(v,w,cap,n);
}
inline bool encode_width(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==81){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x006800u};n=1;return true;}
    if(v==80){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x006700u};n=1;return true;}
    return scalar<0x8d,256,0,99,true>(v,w,cap,n);
}
inline bool encode_chor_regen(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==14){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8a,0xededeeu};n=1;return true;}
    if(v==13){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8a,0xeeeeefu};n=1;return true;}
    return batch01::regen<0x8a,0>(v,w,cap,n);
}
inline bool encode_regen_l(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==301){if(!domain(v,w,cap,n,1,0,800))return false;w[0]={0x45,0x234e00u};n=1;return true;}
    if(v==300){if(!domain(v,w,cap,n,1,0,800))return false;w[0]={0x45,0x233000u};n=1;return true;}
    return delay<0x45,8,800>(v,w,cap,n);
}
inline bool encode_regen_r(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==301){if(!domain(v,w,cap,n,1,0,800))return false;w[0]={0x43,0xa34700u};n=1;return true;}
    if(v==300){if(!domain(v,w,cap,n,1,0,800))return false;w[0]={0x43,0xa32900u};n=1;return true;}
    return delay<0x43,32769,800>(v,w,cap,n);
}
inline bool encode_delay_regen(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==48){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x89,0xc1c1c2u};n=1;return true;}
    if(v==47){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x89,0xc2c2c3u};n=1;return true;}
    return batch01::regen<0x89,0>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,8> kMappings{{
    {"bus1","B1 Mix","",0,99,52,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,99,nullptr,0,&encode_bus2},
    {"rate","Rate","",0,99,5,nullptr,0,&encode_rate},
    {"width","Width","",0,99,80,nullptr,0,&encode_width},
    {"chor_regen","Chor Regen","",0,99,13,nullptr,0,&encode_chor_regen},
    {"regen_l","Regen L","ms",0,800,300,nullptr,0,&encode_regen_l},
    {"regen_r","Regen R","ms",0,800,300,nullptr,0,&encode_regen_r},
    {"delay_regen","Delay Regen","",0,99,47,nullptr,0,&encode_delay_regen}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"WET CHORUS","FUSION BASS","CLASSIC CHORUS","CHORUS N DELAY"}};
inline constexpr std::array<std::array<int,8>,4> kVariationDefaults{{
    {{52,99,5,80,13,300,300,47}},
    {{99,91,27,19,8,100,105,24}},
    {{58,99,0,60,0,45,34,0}},
    {{57,99,36,9,75,397,378,50}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom39 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==40){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x5f0000u};w[1]={0x7d,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_semi1(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1&&peer==-5){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x60,0x072f94u};n=1;return true;}
    if(v==0&&peer==-5){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x60,0xff9b75u};n=1;return true;}
    if(v==0&&peer==-4){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x60,0xffa9d2u};n=1;return true;}
    return pitch_candidate<0x60,false>(v,peer,w,cap,n);
}
inline bool encode_fine1(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==-5&&peer==1){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x60,0x072f94u};n=1;return true;}
    if(v==-5&&peer==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x60,0xff9b75u};n=1;return true;}
    if(v==-4&&peer==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x60,0xffa9d2u};n=1;return true;}
    return pitch_candidate<0x60,false>(peer,v,w,cap,n);
}
inline bool encode_vol1(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==99&&peer==-98){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x71,0x7ffb00u};w[1]={0x73,0x0194fcu};n=2;return true;}
    if(v==99&&peer==-99){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x71,0x7ffe00u};w[1]={0x73,0x000000u};n=2;return true;}
    return voice_pan<0x71,0x73>(peer,v,w,cap,n);
}
inline bool encode_pan1(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==-98&&peer==99){if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0x71,0x7ffb00u};w[1]={0x73,0x0194fcu};n=2;return true;}
    if(v==-99&&peer==99){if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0x71,0x7ffe00u};w[1]={0x73,0x000000u};n=2;return true;}
    return voice_pan<0x71,0x73>(v,peer,w,cap,n);
}
inline bool encode_semi2(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1&&peer==4){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x63,0x07eaa5u};n=1;return true;}
    if(v==0&&peer==5){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x63,0x006a6cu};n=1;return true;}
    return pitch_candidate<0x63,false>(v,peer,w,cap,n);
}
inline bool encode_fine2(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==4&&peer==1){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x63,0x07eaa5u};n=1;return true;}
    if(v==5&&peer==0){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x63,0x006a6cu};n=1;return true;}
    return pitch_candidate<0x63,false>(peer,v,w,cap,n);
}
inline bool encode_vol2(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return voice_pan<0x74,0x72>(peer,v,w,cap,n);
}
inline bool encode_pan2(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return voice_pan<0x74,0x72>(v,peer,w,cap,n);
}
inline bool encode_quality(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,6,0,1))return false;w[0]={0x04,0x03cfe1u};w[1]={0x07,0x03cfe1u};w[2]={0x0a,0x004f40u};w[3]={0xa0,0x7fffcfu};w[4]={0x61,0x028978u};w[5]={0x64,0x028978u};n=6;return true;}
    if(v==0){if(!domain(v,w,cap,n,6,0,1))return false;w[0]={0x04,0x0667deu};w[1]={0x07,0x0667deu};w[2]={0x0a,0x002f1fu};w[3]={0xa0,0x7fffeeu};w[4]={0x61,0x044446u};w[5]={0x64,0x044446u};n=6;return true;}
    return quality(v,w,cap,n);
}
inline bool encode_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==31){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x90,0x000145u};n=1;return true;}
    if(v==30){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x90,0x00012fu};n=1;return true;}
    return rate<0x90>(v,w,cap,n);
}
inline bool encode_width(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==5){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x00a000u};n=1;return true;}
    if(v==4){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x008000u};n=1;return true;}
    return scalar<0x8d,8192,0,99,false>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,13> kMappings{{
    {"bus1","B1 Mix","",0,99,40,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,99,nullptr,0,&encode_bus2},
    {"semi1","V1 Semi","st",-12,12,0,nullptr,0,nullptr,nullptr,&encode_semi1,"fine1"},
    {"fine1","V1 Fine","",-99,99,-5,nullptr,0,nullptr,nullptr,&encode_fine1,"semi1"},
    {"vol1","V1 Vol","",0,99,99,nullptr,0,nullptr,nullptr,&encode_vol1,"pan1"},
    {"pan1","V1 Pan","",-99,99,-99,nullptr,0,nullptr,nullptr,&encode_pan1,"vol1"},
    {"semi2","V2 Semi","st",-12,12,0,nullptr,0,nullptr,nullptr,&encode_semi2,"fine2"},
    {"fine2","V2 Fine","",-99,99,4,nullptr,0,nullptr,nullptr,&encode_fine2,"semi2"},
    {"vol2","V2 Vol","",0,99,99,nullptr,0,nullptr,nullptr,&encode_vol2,"pan2"},
    {"pan2","V2 Pan","",-99,99,99,nullptr,0,nullptr,nullptr,&encode_pan2,"vol2"},
    {"quality","Quality","",0,1,0,nullptr,0,&encode_quality},
    {"rate","Rate","",0,99,30,nullptr,0,&encode_rate},
    {"width","Width","",0,99,4,nullptr,0,&encode_width}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"VOCAL SPREAD","WIDE SPREAD","VIBRATO SHIFT","PAIN"}};
inline constexpr std::array<std::array<int,13>,4> kVariationDefaults{{
    {{40,99,0,-5,99,-99,0,4,99,99,0,30,4}},
    {{50,99,0,-12,99,-99,0,-4,99,99,1,0,0}},
    {{99,75,0,3,99,-99,0,3,99,99,1,86,15}},
    {{50,99,-5,-16,99,-99,3,0,99,99,0,13,10}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom40 {
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==73){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x7fff00u};w[1]={0x7d,0x370000u};n=2;return true;}
    return batch01::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==74){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x350000u};n=2;return true;}
    if(v==73){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x370000u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_semi1(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==9&&peer==0){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x90,0xfff3e4u};n=1;return true;}
    if(v==8&&peer==0){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x90,0xfff592u};n=1;return true;}
    if(v==8&&peer==1){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x90,0xfff58fu};n=1;return true;}
    return pitch_candidate<0x90,true>(v,peer,w,cap,n);
}
inline bool encode_fine1(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==0&&peer==9){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x90,0xfff3e4u};n=1;return true;}
    if(v==0&&peer==8){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x90,0xfff592u};n=1;return true;}
    if(v==1&&peer==8){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x90,0xfff58fu};n=1;return true;}
    return pitch_candidate<0x90,true>(peer,v,w,cap,n);
}
inline bool encode_vol1(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==99&&peer==1){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x0b,0x59f14cu};w[1]={0x0d,0x5b1049u};n=2;return true;}
    if(v==99&&peer==0){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x0b,0x59f14cu};w[1]={0x0d,0x5b1049u};n=2;return true;}
    return voice_pan<0x0b,0x0d>(peer,v,w,cap,n);
}
inline bool encode_pan1(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1&&peer==99){if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0x0b,0x59f14cu};w[1]={0x0d,0x5b1049u};n=2;return true;}
    if(v==0&&peer==99){if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0x0b,0x59f14cu};w[1]={0x0d,0x5b1049u};n=2;return true;}
    return voice_pan<0x0b,0x0d>(v,peer,w,cap,n);
}
inline bool encode_semi2(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==-7&&peer==0){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x91,0x0005e8u};n=1;return true;}
    if(v==-8&&peer==0){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x91,0x000693u};n=1;return true;}
    if(v==-8&&peer==1){if(!domain(v,w,cap,n,1,-12,12))return false;w[0]={0x91,0x000692u};n=1;return true;}
    return pitch_candidate<0x91,true>(v,peer,w,cap,n);
}
inline bool encode_fine2(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==0&&peer==-7){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x91,0x0005e8u};n=1;return true;}
    if(v==0&&peer==-8){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x91,0x000693u};n=1;return true;}
    if(v==1&&peer==-8){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x91,0x000692u};n=1;return true;}
    return pitch_candidate<0x91,true>(peer,v,w,cap,n);
}
inline bool encode_vol2(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==99&&peer==1){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x0c,0x59f14cu};w[1]={0x0e,0x5b1049u};n=2;return true;}
    if(v==99&&peer==0){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x0c,0x59f14cu};w[1]={0x0e,0x5b1049u};n=2;return true;}
    return voice_pan<0x0c,0x0e>(peer,v,w,cap,n);
}
inline bool encode_pan2(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1&&peer==99){if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0x0c,0x59f14cu};w[1]={0x0e,0x5b1049u};n=2;return true;}
    if(v==0&&peer==99){if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0x0c,0x59f14cu};w[1]={0x0e,0x5b1049u};n=2;return true;}
    return voice_pan<0x0c,0x0e>(v,peer,w,cap,n);
}
inline bool encode_dry_ddl(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==22){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x99,0x021700u};n=1;return true;}
    if(v==21){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x99,0x01dc00u};n=1;return true;}
    return batch04::nonlinear_level<0x99>(v,w,cap,n);
}
inline bool encode_delay_l(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==101){if(!domain(v,w,cap,n,1,0,1500))return false;w[0]={0x49,0x0bdf00u};n=1;return true;}
    if(v==100){if(!domain(v,w,cap,n,1,0,1500))return false;w[0]={0x49,0x0bc100u};n=1;return true;}
    return delay<0x49,9,1500>(v,w,cap,n);
}
inline bool encode_delay_r(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==101){if(!domain(v,w,cap,n,1,0,1500))return false;w[0]={0x4b,0x0bdf00u};n=1;return true;}
    if(v==100){if(!domain(v,w,cap,n,1,0,1500))return false;w[0]={0x4b,0x0bc100u};n=1;return true;}
    return delay<0x4b,9,1500>(v,w,cap,n);
}
inline bool encode_delay_mix(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==31){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x0f,0x450000u};w[1]={0x01,0x7fff00u};n=2;return true;}
    if(v==30){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x0f,0x430000u};w[1]={0x01,0x7fff00u};n=2;return true;}
    return batch01::busmix<0x0f,0x01>(v,w,cap,n);
}
inline bool encode_regen(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    // OS 3.53 ROM40 V1: 199/199 values, both directions, evidence 866c5c8.
    if(!domain(v,w,cap,n,1,-99,99))return false;
    w[0]={0x89,verified_calculations::direct_signed_q16(v)};n=1;return true;
}
inline constexpr std::array<FactoryMappedParameter,15> kMappings{{
    {"bus1","B1 Mix","",0,99,73,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,73,nullptr,0,&encode_bus2},
    {"semi1","V1 Semi","st",-12,12,8,nullptr,0,nullptr,nullptr,&encode_semi1,"fine1"},
    {"fine1","V1 Fine","",-99,99,0,nullptr,0,nullptr,nullptr,&encode_fine1,"semi1"},
    {"vol1","V1 Vol","",0,99,99,nullptr,0,nullptr,nullptr,&encode_vol1,"pan1"},
    {"pan1","V1 Pan","",-99,99,0,nullptr,0,nullptr,nullptr,&encode_pan1,"vol1"},
    {"semi2","V2 Semi","st",-12,12,-8,nullptr,0,nullptr,nullptr,&encode_semi2,"fine2"},
    {"fine2","V2 Fine","",-99,99,0,nullptr,0,nullptr,nullptr,&encode_fine2,"semi2"},
    {"vol2","V2 Vol","",0,99,99,nullptr,0,nullptr,nullptr,&encode_vol2,"pan2"},
    {"pan2","V2 Pan","",-99,99,0,nullptr,0,nullptr,nullptr,&encode_pan2,"vol2"},
    {"dry_ddl","Dry to DDL","",0,99,21,nullptr,0,&encode_dry_ddl},
    {"delay_l","Delay L","ms",0,1500,100,nullptr,0,&encode_delay_l},
    {"delay_r","Delay R","ms",0,1500,100,nullptr,0,&encode_delay_r},
    {"delay_mix","Delay Mix","",0,99,30,nullptr,0,&encode_delay_mix},
    {"regen","Regen","",-99,99,-99,nullptr,0,&encode_regen}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"CHIME FX","TAPE STOP FX","HOLY ASCEND DDL","CARTOON"}};
inline constexpr std::array<std::array<int,15>,4> kVariationDefaults{{
    {{73,73,8,0,99,0,-8,0,99,0,21,100,100,30,-99}},
    {{99,99,-4,0,99,-99,-5,1,99,99,99,10,8,0,97}},
    {{99,99,1,14,99,-99,0,40,99,99,48,547,217,51,-99}},
    {{51,51,2,3,99,-99,-1,10,99,99,99,213,30,62,99}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}

namespace rom41 {
inline bool fast_fine_1(int f,Write* w,std::size_t cap,std::size_t& n) noexcept {return pitch_candidate<0x60,false>(0,f,w,cap,n);}
inline bool fast_fine_2(int f,Write* w,std::size_t cap,std::size_t& n) noexcept {return pitch_candidate<0x63,false>(0,f,w,cap,n);}
inline bool encode_bus1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==50){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7c,0x7fff00u};w[1]={0x7d,0x7d0000u};n=2;return true;}
    return batch01::busmix<0x7c,0x7d>(v,w,cap,n);
}
inline bool encode_bus2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==71){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x3d0000u};n=2;return true;}
    if(v==70){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x7a,0x7fff00u};w[1]={0x7b,0x3f0000u};n=2;return true;}
    return batch01::busmix<0x7a,0x7b>(v,w,cap,n);
}
inline bool encode_fine1(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==-10){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x60,0xff4547u};n=1;return true;}
    if(v==-11){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x60,0xff36eau};n=1;return true;}
    return fast_fine_1(v,w,cap,n);
}
inline bool encode_vol1(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==99&&peer==-98){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x71,0x7ffb00u};w[1]={0x73,0x0194fcu};n=2;return true;}
    if(v==99&&peer==-99){if(!domain(v,w,cap,n,2,0,99))return false;w[0]={0x71,0x7ffe00u};w[1]={0x73,0x000000u};n=2;return true;}
    return voice_pan<0x71,0x73>(peer,v,w,cap,n);
}
inline bool encode_pan1(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==-98&&peer==99){if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0x71,0x7ffb00u};w[1]={0x73,0x0194fcu};n=2;return true;}
    if(v==-99&&peer==99){if(!domain(v,w,cap,n,2,-99,99))return false;w[0]={0x71,0x7ffe00u};w[1]={0x73,0x000000u};n=2;return true;}
    return voice_pan<0x71,0x73>(v,peer,w,cap,n);
}
inline bool encode_fine2(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==11){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x63,0x00d4d8u};n=1;return true;}
    if(v==10){if(!domain(v,w,cap,n,1,-99,99))return false;w[0]={0x63,0x00c5a4u};n=1;return true;}
    return fast_fine_2(v,w,cap,n);
}
inline bool encode_vol2(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return voice_pan<0x74,0x72>(peer,v,w,cap,n);
}
inline bool encode_pan2(int v,int peer,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return voice_pan<0x74,0x72>(v,peer,w,cap,n);
}
inline bool encode_rate(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x90,0x000008u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x90,0x000005u};n=1;return true;}
    return rate<0x90>(v,w,cap,n);
}
inline bool encode_width(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(v==1){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x002000u};n=1;return true;}
    if(v==0){if(!domain(v,w,cap,n,1,0,99))return false;w[0]={0x8d,0x000000u};n=1;return true;}
    return scalar<0x8d,8192,0,99,false>(v,w,cap,n);
}
inline constexpr std::array<FactoryMappedParameter,10> kMappings{{
    {"bus1","B1 Mix","",0,99,50,nullptr,0,&encode_bus1},
    {"bus2","B2 Mix","",0,99,70,nullptr,0,&encode_bus2},
    {"fine1","V1 Fine","",-99,99,-11,nullptr,0,&encode_fine1},
    {"vol1","V1 Vol","",0,99,99,nullptr,0,nullptr,nullptr,&encode_vol1,"pan1"},
    {"pan1","V1 Pan","",-99,99,-99,nullptr,0,nullptr,nullptr,&encode_pan1,"vol1"},
    {"fine2","V2 Fine","",-99,99,10,nullptr,0,&encode_fine2},
    {"vol2","V2 Vol","",0,99,99,nullptr,0,nullptr,nullptr,&encode_vol2,"pan2"},
    {"pan2","V2 Pan","",-99,99,99,nullptr,0,nullptr,nullptr,&encode_pan2,"vol2"},
    {"rate","Rate","",0,99,0,nullptr,0,&encode_rate},
    {"width","Width","",0,99,0,nullptr,0,&encode_width}
}};
inline constexpr std::array<const char*,4> kVariationNames{{"SPREADER","DETUNE LFO","STRUNG OUT","OUT OF HAND"}};
inline constexpr std::array<std::array<int,10>,4> kVariationDefaults{{
    {{50,70,-11,99,-99,10,99,99,0,0}},
    {{60,30,-16,99,99,7,99,-99,16,5}},
    {{50,42,-16,99,99,10,99,-99,92,17}},
    {{50,40,99,99,99,-99,99,-99,59,73}}
}};
inline constexpr int variationDefault(std::size_t v,std::string_view id) noexcept {
    if(v>=kVariationDefaults.size())return 0;for(std::size_t i=0;i<kMappings.size();++i)if(kMappings[i].id==id)return kVariationDefaults[v][i];return 0;
}
}
} // namespace trollfx::es5510::batch05

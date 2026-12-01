// SPDX-License-Identifier: GPL-3.0-only
// ROM-35 listening-candidate mappings from befe4e1 evidence.
// Delay/echo: shared OS 3.53 selector 07 handler FFF979CC, ROM-35
// addend inferred as 8 from all four 300/301 ms forward/reverse pairs.
// Feedback: signed-byte scaling inferred from selector 01 at FFF9787C.
// Both families require endpoint and settled-state verification locally.
// Phase: both documented states directly observed and restored.
#pragma once
#include "trollfx/factory_program_controller.hpp"
#include "trollfx/rom10_delay_time.hpp"
#include "trollfx/rom10_mix_coefficients.hpp"
#include "trollfx/rom35_variation_defaults.hpp"
#include <array>
#include <cmath>
namespace trollfx::es5510::rom35 {
using Write=ParameterPoint::RegisterWrite;
template<std::uint8_t Gpr>
inline bool encode_time(std::int32_t ms,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0;
    if(!out || !cap || ms<0 || ms>1500) return false;
    out[0]={Gpr,rom10::delay_time_value24(static_cast<std::uint16_t>(ms),8)};
    n=1; return true;
}
template<std::uint8_t Gpr>
inline bool encode_feedback(std::int32_t v,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0;
    if(!out || !cap || v < -99 || v > 99) return false;
    // Provisional UI-to-signed-byte scaling. Matches ROM-35 captures at -35,-34,0,+1.
    // Round magnitude to nearest; actual firmware direction behavior is not yet recovered.
    const auto magnitude=(static_cast<std::uint32_t>(v<0?-v:v)*128u+50u)/100u;
    const auto raw=v<0?-static_cast<std::int32_t>(magnitude):static_cast<std::int32_t>(magnitude);
    out[0]={Gpr,(static_cast<std::uint32_t>(raw)&0xffu)<<16};
    n=1; return true;
}
inline bool encode_phase(std::int32_t v,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0;
    if(!out || !cap || v<0 || v>1) return false;
    out[0]={0x91,v?0x010101u:0x000000u};
    n=1; return true;
}
// Selector 0E trace FFF978C6: byte offsets E8/EA at display 90/91.
// The existing ROM-10 table B matches both ordered GPR pairs exactly.
// ROM-10's floor index does not match these ROM-35 observations.
// Ceil(v*127/99) is a bounded provisional inverse display conversion;
// verify full raw domain and table identity on the local original firmware.
inline constexpr std::uint32_t bus2_index(std::uint32_t v) noexcept {
    return (v*127u+98u)/99u;
}
inline bool encode_bus2_mix(std::int32_t v,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0;
    if(!out || cap<2 || v<0 || v>99) return false;
    const auto i=bus2_index(static_cast<std::uint32_t>(v));
    out[0]={0x7a,static_cast<std::uint32_t>(rom10::kMixTableB[i])<<8};
    out[1]={0x7b,static_cast<std::uint32_t>(rom10::kMixTableB[127u-i])<<8};
    n=2; return true;
}
static_assert(bus2_index(90)==116 && bus2_index(91)==117);
static_assert(rom10::kMixTableB[127-bus2_index(90)]==0x1200);
static_assert(rom10::kMixTableB[127-bus2_index(91)]==0x1000);
// Listening-only reconstruction from 1321f9a sweep; rows exhibit a one-step
// correlation error. Re-index ascending/descending spans, pin exact 31/32,
// interpolate missing 29. Not a recovered original firmware lookup table.
inline constexpr std::array<std::uint16_t,100> kPreviewRate{{
    0x0005u, 0x0008u, 0x000bu, 0x000fu, 0x0013u, 0x0017u, 0x001cu, 0x0021u, 0x0026u, 0x002cu,
    0x0032u, 0x0039u, 0x0040u, 0x0047u, 0x004fu, 0x0058u, 0x0061u, 0x006bu, 0x0075u, 0x0080u,
    0x008cu, 0x0098u, 0x00a5u, 0x00b3u, 0x00c2u, 0x00d1u, 0x00e2u, 0x00f4u, 0x0106u, 0x011bu,
    0x012fu, 0x0145u, 0x015du, 0x0176u, 0x0190u, 0x01acu, 0x01c9u, 0x01e8u, 0x0209u, 0x022bu,
    0x0250u, 0x0277u, 0x029fu, 0x02cau, 0x02f8u, 0x0328u, 0x035au, 0x038fu, 0x03c7u, 0x0403u,
    0x0441u, 0x0482u, 0x04c8u, 0x0511u, 0x055du, 0x05aeu, 0x0603u, 0x065du, 0x06bbu, 0x071eu,
    0x0787u, 0x07f4u, 0x0868u, 0x08e1u, 0x0961u, 0x09e8u, 0x0a75u, 0x0b09u, 0x0ba6u, 0x0c4au,
    0x0cf6u, 0x0dacu, 0x0e6au, 0x0f32u, 0x1004u, 0x10e1u, 0x11c9u, 0x12bcu, 0x13bcu, 0x14c9u,
    0x15e3u, 0x170bu, 0x1841u, 0x1987u, 0x1adeu, 0x1c45u, 0x1dbeu, 0x1f49u, 0x20e8u, 0x229bu,
    0x2464u, 0x2643u, 0x283au, 0x2a49u, 0x2c71u, 0x2eb5u, 0x3114u, 0x3392u, 0x362eu, 0x38eau,
}};
inline bool encode_rate(std::int32_t v,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0;
    if(!out || !cap || v<0 || v>99) return false;
    out[0]={0x90,kPreviewRate[static_cast<std::size_t>(v)]};
    n=1; return true;
}
static_assert(kPreviewRate[31]==0x145 && kPreviewRate[32]==0x15d);
// V0.3 listening-only estimates, not recovered full-domain firmware laws.
// ROM33/34/35 echo 0/1; ROM36 echo 70/71 (same selector and GPR).
// Piecewise interpolation in the integer coefficient domain, with a
// provisional unity endpoint. Never exceed positive signed Q1.23 range.
inline bool encode_echo_level(std::int32_t v,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0; if(!out || !cap || v<0 || v>99) return false;
    constexpr int x[]={0,1,70,71,99};
    constexpr unsigned y[]={0,0x000b,0x2c21,0x2d6b,0x7fff};
    unsigned word=0;
    if(v<=1) word=y[v];
    else if(v<=70) {
        // Curved transition, exact at the captured endpoints.
        const unsigned t=static_cast<unsigned>(v-1);
        word=y[1]+((y[2]-y[1])*t*t+2380u)/4761u;
    } else {
        const int i=v<=71?2:3;
        const unsigned d=static_cast<unsigned>(x[i+1]-x[i]);
        word=y[i]+((y[i+1]-y[i])*static_cast<unsigned>(v-x[i])+d/2)/d;
    }
    out[0]={0x8a,word<<8}; n=1; return true;
}
// Shared selector 09, coupled WIDTH/CENTER. Matches width 4->5 and
// center 1->2 committed values, but not all reverse/pre-edit states.
// Bounds retain a nonnegative center offset; no claim of original law.
inline bool encode_width_center(std::int32_t width,std::int32_t center,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0; if(!out || cap<3 || width<0 || width>99 || center<0 || center>99) return false;
    const auto w=static_cast<std::uint32_t>(8*width+17)<<8;
    const auto c=w+(static_cast<std::uint32_t>(center?16*center-1:0)<<8);
    out[0]={0x8d,w}; out[1]={0x6a,c}; out[2]={0x6b,(c+0xe31d00u)&0xffffffu};
    n=3; return true;
}
inline bool encode_center_width(std::int32_t center,std::int32_t width,Write* out,std::size_t cap,std::size_t& n) noexcept {
    return encode_width_center(width,center,out,cap,n);
}
inline bool encode_notch(std::int32_t v,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0; if(!out || !cap || v< -99 || v>99) return false;
    const auto mag=(static_cast<unsigned>(v<0?-v:v)*128u+99u)/100u;
    const auto b=static_cast<unsigned>(v<0?-static_cast<int>(mag):static_cast<int>(mag))&255u;
    out[0]={0x99,b*0x010101u}; n=1; return true;
}
inline bool encode_sample_hold(std::int32_t v,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0; if(!out || !cap || v<0 || v>100) return false;
    // Exact OFF and first enabled point. Reuse the preview rate curve
    // as an unverified positive-domain estimate.
    out[0]={0x98,v==0?0x7fffffu:static_cast<unsigned>(kPreviewRate[static_cast<std::size_t>(v-1)])};
    n=1; return true;
}
// Approximate shelving coefficient curves, anchored at observed points.
// No original firmware frequency or gain table has been recovered.
inline bool encode_bass_fc(std::int32_t v,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0; if(!out || cap<2 || v<0 || v>1000) return false;
    const int x[]={0,100,101,120,121,193,194,200,201,500,501,1000};
    const unsigned y[]={0x7fffff,0x7d5e06,0x7d574a,0x7cd74f,0x7cd092,0x7aeb97,0x7ae4da,0x7abc70,0x7ab5b4,0x732964,0x7322fe,0x67a000};
    std::size_t i=0; while(i+1<11 && v>x[i+1]) ++i;
    const auto d=static_cast<unsigned>(x[i+1]-x[i]);
    const auto a=y[i]-static_cast<unsigned>((static_cast<std::uint64_t>(y[i]-y[i+1])*(v-x[i])+d/2)/d);
    out[0]={0x57,a}; out[1]={0x58,(0u-a)&0xffffffu}; n=2; return true;
}
inline bool encode_treble_fc(std::int32_t v,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0; if(!out || cap<2 || v<1 || v>15) return false;
    const auto a=v==1?0x677995u:v==2?0x52d1d1u:static_cast<unsigned>(std::llround(0x52d1d1u*std::pow(0x52d1d1u/double(0x677995u),v-2)));
    out[0]={0x67,a}; out[1]={0x68,(0u-a)&0xffffffu}; n=2; return true;
}
template<bool Treble>
inline bool encode_eq_gain(std::int32_t v,Write* out,std::size_t cap,std::size_t& n) noexcept {
    n=0; if(!out || cap<(Treble?2u:1u) || v< -48 || v>24) return false;
    const auto a=v==0?0x8000u:v==1?0x8f00u:static_cast<unsigned>(std::llround(128.0*std::pow(10.0,v/20.0)))<<8;
    out[0]={Treble?0x65:0x56,a};
    if(Treble) out[1]={0x66,(0u-a)&0xffffffu};
    n=Treble?2:1; return true;
}
// Stable ordering for this experimental mapped candidate. Do not insert
// additional controls ahead of these when expanding the VST parameter list.
inline constexpr std::array<FactoryMappedParameter,18> kMappings{{
    {"dly_time_l","Delay Time L","ms",0,1500,300,nullptr,0,&encode_time<0x34>},
    {"dly_time_r","Delay Time R","ms",0,1500,300,nullptr,0,&encode_time<0x47>},
    {"echo_time_l","Echo Time L","ms",0,1500,300,nullptr,0,&encode_time<0x4a>},
    {"echo_time_r","Echo Time R","ms",0,1500,300,nullptr,0,&encode_time<0x4b>},
    {"delay_feedback","Delay Feedback","",-99,99,0,nullptr,0,&encode_feedback<0x89>},
    {"flange_feedback","Flange Feedback","",-99,99,-35,nullptr,0,&encode_feedback<0x96>},
    {"lr_lfo_phase","L/R LFO","",0,1,0,nullptr,0,&encode_phase},
    {"bus2_mix","Bus 2 Mix","",0,99,90,nullptr,0,&encode_bus2_mix},
    {"flange_rate","Flange Rate (preview)","",0,99,31,nullptr,0,&encode_rate},
    {"echo_level","Echo Level (preview)","",0,99,0,nullptr,0,&encode_echo_level},
    {"width","Width (preview)","",0,99,4,nullptr,0,nullptr,nullptr,&encode_width_center,"flange_center"},
    {"flange_center","Flange Center (preview)","",0,99,1,nullptr,0,nullptr,nullptr,&encode_center_width,"width"},
    {"notch_depth","Notch Depth (preview)","",-99,99,-99,nullptr,0,&encode_notch},
    {"sample_hold_rate","Sample Hold Rate (preview)","",0,100,0,nullptr,0,&encode_sample_hold},
    {"bass_fc","Bass FC (preview)","Hz",0,1000,500,nullptr,0,&encode_bass_fc},
    {"bass_gain","Bass Gain (preview)","dB",-48,24,0,nullptr,0,&encode_eq_gain<false>},
    {"treble_fc","Treble FC (preview)","kHz",1,15,1,nullptr,0,&encode_treble_fc},
    {"treble_gain","Treble Gain (preview)","dB",-48,24,0,nullptr,0,&encode_eq_gain<true>}
}};
constexpr bool defaultsMatch() noexcept {
    for(const auto& m:kMappings) {
        bool found=false;
        for(std::size_t i=0;i<kVariationControlIds.size();++i) {
            if(kVariationControlIds[i]!=m.id) continue;
            found=true;
            if(kVariationDefaults[0][i]!=m.default_value) return false;
            for(const auto& row:kVariationDefaults)
                if(row[i]<m.minimum || row[i]>m.maximum) return false;
        }
        if(!found) return false;
    }
    return true;
}
static_assert(defaultsMatch());
static_assert(rom10::delay_time_value24(300,8)==0x233100);
static_assert(rom10::delay_time_value24(301,8)==0x234f00);
}

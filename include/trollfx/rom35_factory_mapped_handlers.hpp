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
    out[0]={Gpr,(static_cast<std::uint32_t>(v)&0xffu)<<16};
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
// Stable ordering for this experimental mapped candidate. Do not insert
// additional controls ahead of these when expanding the VST parameter list.
inline constexpr std::array<FactoryMappedParameter,8> kMappings{{
    {"dly_time_l","D Time L","ms",0,1500,300,nullptr,0,&encode_time<0x34>},
    {"dly_time_r","D Time R","ms",0,1500,300,nullptr,0,&encode_time<0x47>},
    {"echo_time_l","E Time L","ms",0,1500,300,nullptr,0,&encode_time<0x4a>},
    {"echo_time_r","E Time R","ms",0,1500,300,nullptr,0,&encode_time<0x4b>},
    {"delay_feedback","D FB","",-99,99,0,nullptr,0,&encode_feedback<0x89>},
    {"flange_feedback","F FB","",-99,99,-35,nullptr,0,&encode_feedback<0x96>},
    {"lr_lfo_phase","L/R LFO","",0,1,0,nullptr,0,&encode_phase},
    {"bus2_mix","Bus 2 Mix","",0,99,90,nullptr,0,&encode_bus2_mix}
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

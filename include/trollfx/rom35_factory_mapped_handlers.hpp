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
// Stable ordering for this experimental mapped candidate. Do not insert
// additional controls ahead of these when expanding the VST parameter list.
inline constexpr std::array<FactoryMappedParameter,7> kMappings{{
    {"dly_time_l","D Time L","ms",0,1500,300,nullptr,0,&encode_time<0x34>},
    {"dly_time_r","D Time R","ms",0,1500,300,nullptr,0,&encode_time<0x47>},
    {"echo_time_l","E Time L","ms",0,1500,300,nullptr,0,&encode_time<0x4a>},
    {"echo_time_r","E Time R","ms",0,1500,300,nullptr,0,&encode_time<0x4b>},
    {"delay_feedback","D FB","",-99,99,0,nullptr,0,&encode_feedback<0x89>},
    {"flange_feedback","F FB","",-99,99,-35,nullptr,0,&encode_feedback<0x96>},
    {"lr_lfo_phase","L/R LFO","",0,1,0,nullptr,0,&encode_phase}
}};
static_assert(rom10::delay_time_value24(300,8)==0x233100);
static_assert(rom10::delay_time_value24(301,8)==0x234f00);
}

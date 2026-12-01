// SPDX-License-Identifier: GPL-3.0-only
// Batch 03 reusable numerical handlers; not yet connected to plugin targets.
// Source: research 7e584ef and isolated transaction audit bbb0251.
// Coefficients direct; display labels inferred except observed anchors.
#pragma once
#include "trollfx/pc_batch02_handlers.hpp"
namespace trollfx::es5510::batch03 {
using batch02::Write;
using rom08::domain;
inline constexpr std::array<unsigned,63> kEnvelopeCoefficient{{
    0x0469eeu, 0x0234f7u, 0x011a7bu, 0x008d3du, 0x0070feu, 0x00387fu, 0x0025aau, 0x001c3fu, 0x001699u,
    0x000f10u, 0x000b4cu, 0x00090au, 0x000788u, 0x000674u, 0x0005a6u, 0x000505u, 0x000485u, 0x00041bu,
    0x0003c4u, 0x00037au, 0x00033au, 0x000303u, 0x0002d3u, 0x0002a8u, 0x000282u, 0x000260u, 0x000242u,
    0x00021eu, 0x0001ffu, 0x0001e2u, 0x0001c8u, 0x0001b2u, 0x00019du, 0x000181u, 0x000169u, 0x000154u,
    0x000141u, 0x000130u, 0x000121u, 0x000113u, 0x000106u, 0x0000fbu, 0x0000f1u, 0x0000e7u, 0x0000deu,
    0x0000ceu, 0x0000c0u, 0x0000b4u, 0x0000aau, 0x0000a0u, 0x000098u, 0x000090u, 0x000073u, 0x000060u,
    0x000052u, 0x000048u, 0x000040u, 0x000039u, 0x000030u, 0x000029u, 0x000024u, 0x000020u, 0x00001cu
}};
inline constexpr std::array<int,63> kEnvelopeCandidateMs{{
    1, 2, 4, 8, 10, 20, 30, 40, 50,
    75, 100, 125, 150, 175, 200, 225, 250, 275,
    300, 325, 350, 375, 400, 425, 450, 475, 500,
    533, 566, 600, 633, 666, 700, 750, 800, 850,
    900, 950, 1000, 1050, 1100, 1150, 1200, 1250, 1300,
    1400, 1500, 1600, 1700, 1800, 1900, 2000, 2500, 3000,
    3500, 4000, 4500, 5000, 6000, 7000, 8000, 9000, 10000
}};
// Full millisecond UI domain; snap to nearest candidate table entry.
// Legal display/index mapping and tie policy not yet firmware-confirmed.
template<unsigned Gpr>
inline bool envelope(int ms,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(ms,w,cap,n,1,1,10000))return false;
    std::size_t i=0;
    while(i+1<kEnvelopeCandidateMs.size() &&
          2*ms>kEnvelopeCandidateMs[i]+kEnvelopeCandidateMs[i+1])++i;
    w[0]={Gpr,kEnvelopeCoefficient[i]};n=1;return true;
}
// Delay offsets independently reproduced from two distinct observations per group.
// Max ranges are manual-derived; physical delay RAM bounds remain unverified.
inline constexpr auto rom20_pre_trigger_time = &batch02::time_pair<0x02,0x11,23535,44536,530>;
inline constexpr auto rom21_slapback = &batch02::time_pair<0x37,0x38,23535,44536,500>;
inline constexpr auto rom22_refl1_time = &batch02::time_pair<0x06,0x19,8,25359,600>;
inline constexpr auto rom22_refl2_time = &batch02::time_pair<0x07,0x1a,8,25359,600>;
inline constexpr auto rom23_refl1_time = &batch02::time_pair<0x06,0x19,58440,61966,85>;
inline constexpr auto rom24_refl1_time = &batch02::time_pair<0x06,0x19,8,25359,600>;
inline constexpr auto rom24_refl2_time = &batch02::time_pair<0x07,0x1a,8,25359,600>;
} // namespace trollfx::es5510::batch03

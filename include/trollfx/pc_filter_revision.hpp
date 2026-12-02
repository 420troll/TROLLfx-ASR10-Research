// SPDX-License-Identifier: GPL-3.0-only
// Original ten guitar LP records, ROM30 full display binding 657b8ff.
// Shared ROM28/29/30 groups agree at all captured transitions.
// Continuous detector curves below remain provisional.
#pragma once
#include "trollfx/pc_batch04_shared_handlers.hpp"
namespace trollfx::es5510::filter_revision {
using rom08::Write;
using rom08::domain;
inline constexpr std::array<std::uint8_t,8> kGuitarRegisters{{0xa0,0xa2,0xa1,0xa3,0xa4,0xa5,0xb6,0xb7}};
inline constexpr std::array<int,10> kGuitarCutoffHz{{2000,2500,3000,3500,4000,4500,5000,6000,8000,15000}};
inline constexpr std::array<const char*,10> kGuitarCutoffLabels{{"2.0","2.5","3.0","3.5","4.0","4.5","5.0","6.0","8.0","15.0"}};
inline constexpr std::array<std::array<std::uint32_t,8>,10> kGuitarLowPass{{
    {{0x029b49u,0x053693u,0x025078u,0x04a0f1u,0xd426ebu,0xd69717u,0x616bedu,0x602705u}},
    {{0x038f16u,0x071e2cu,0x03ab06u,0x07560cu,0xd76265u,0xdc1f0du,0x5a6141u,0x5534dbu}},
    {{0x052abbu,0x0a5576u,0x04acabu,0x095957u,0xdbf921u,0xdf97bcu,0x4f5bf3u,0x4db594u}},
    {{0x0654f6u,0x0ca9ecu,0x064ad3u,0x0c95a6u,0xdee1d8u,0xe48899u,0x47ca4du,0x424c18u}},
    {{0x082ca8u,0x105950u,0x076a80u,0x0ed501u,0xe30df1u,0xe7adafu,0x3c3f6cu,0x3aa84du}},
    {{0x0970efu,0x12e1deu,0x091ffdu,0x123ffau,0xe5b9c0u,0xec36d2u,0x348282u,0x2f4939u}},
    {{0x0b5b73u,0x16b6e6u,0x0a4136u,0x14826du,0xe997b0u,0xef2365u,0x28fa83u,0x27d7c1u}},
    {{0x0e765fu,0x1cecbeu,0x0ced33u,0x19da67u,0xefbd2au,0xf63162u,0x166957u,0x1619cfu}},
    {{0x138d0au,0x271a14u,0x10d3f8u,0x21a7f0u,0xfb53bbu,0x03c8ccu,0xf6781bu,0xf8e753u}},
    {{0x000000u,0x3fffffu,0x000000u,0x3fffffu,0x000000u,0x000000u,0x000000u,0x000000u}}
}};
// Keep Hz-valued parameter IDs and saved values compatible with earlier builds.
// Arbitrary host automation values snap to the nearest authentic record.
// The dedicated editor should offer kGuitarCutoffLabels, not intermediate Hz.
inline bool guitar_lowpass(int hz,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(hz,w,cap,n,8,2000,15000))return false;
    std::size_t best=0;
    for(std::size_t i=1;i<kGuitarCutoffHz.size();++i)
        if(std::abs(hz-kGuitarCutoffHz[i])<std::abs(hz-kGuitarCutoffHz[best]))best=i;
    for(std::size_t k=0;k<8;++k)w[k]={kGuitarRegisters[k],kGuitarLowPass[best][k]};
    n=8;return true;
}
struct PoleAnchor {int hz;std::uint32_t word;};
// Observed display-correlated words from a5a8de7. Interpolation is provisional;
// unsigned 24-bit patterns retain the original high-frequency sign bit.
inline constexpr std::array<PoleAnchor,10> kDetectorHp{{{4,0x201eu},{5,0x2631u},{210,0x58ef2u},{250,0x6955eu},{600,0xf2337u},{700,0x11cfc2u},{850,0x14ebd6u},{1000,0x18866au},{6725,0x76580fu},{8000,0x879191u}}};
// 100 Hz is a nominal one-pole extrapolation, not a recovered original word.
inline constexpr std::array<PoleAnchor,5> kDetectorLp{{{100,0x2a58au},{1400,0x20d48au},{1700,0x25ec9au},{13000,0x69aeefu},{15000,0x6a09e5u}}};
template<unsigned R,std::size_t N>
inline bool detector_pole(int hz,Write* w,std::size_t cap,std::size_t& n,
    const std::array<PoleAnchor,N>& table) noexcept {
    if(!domain(hz,w,cap,n,1,table.front().hz,table.back().hz))return false;
    for(std::size_t i=1;i<table.size();++i){
        const auto a=table[i-1],b=table[i];
        if(hz<=b.hz){
            const auto c=std::int64_t(a.word)+(std::int64_t(b.word)-a.word)*(hz-a.hz)/(b.hz-a.hz);
            w[0]={R,std::uint32_t(c)&0xffffffu};n=1;return true;
        }
    }
    return false;
}
template<unsigned R>
inline bool detector_highpass(int hz,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return detector_pole<R>(hz,w,cap,n,kDetectorHp);
}
template<unsigned R>
inline bool detector_lowpass(int hz,Write* w,std::size_t cap,std::size_t& n) noexcept {
    return detector_pole<R>(hz,w,cap,n,kDetectorLp);
}
} // namespace trollfx::es5510::filter_revision

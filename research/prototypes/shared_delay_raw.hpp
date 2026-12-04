// Research candidate only; integration owned by production.
#pragma once
#include <array>
#include <cstdint>
#include "trollfx/rom10_mix_coefficients.hpp"
namespace trollfx::es5510::shared_delay_raw {
struct Preset { int mix1,feedback1,mix2,feedback2,left1,right1,left2,right2; };
inline constexpr std::array<Preset,4> rom4{{{32,24,30,32,350,700,50,60},{54,127,30,32,1999,2000,50,150},{20,24,30,32,30,50,50,60},{20,70,30,32,800,100,50,60}}};
inline constexpr std::array<Preset,4> rom5{{{32,24,30,32,350,700,50,60},{54,127,30,32,1299,1300,50,150},{32,24,30,32,30,50,50,60},{32,70,30,32,800,100,50,60}}};
constexpr bool valid_raw(int q) noexcept {return q>=0&&q<=127;}
constexpr std::uint32_t feedback(unsigned q) noexcept {return (0u-q*0x010101u)&0xffffffu;}
constexpr std::array<std::uint32_t,2> mix(unsigned q) noexcept {return q<=127?std::array<std::uint32_t,2>{std::uint32_t(rom10::kMixTableB[q])<<8,std::uint32_t(rom10::kMixTableB[127-q])<<8}:std::array<std::uint32_t,2>{};}
constexpr bool time_word(unsigned rom,unsigned bus,int ms,std::uint32_t& out) noexcept {if((rom!=4&&rom!=5)||(bus!=1&&bus!=2)||ms<0||ms>(bus==2?150:rom==4?2000:1300))return false;out=((unsigned(ms)*(rom==4?30u:44u)+(bus==1?1u:rom==4?60002u:57202u))<<8)&0xffffffu;return true;}
static_assert(feedback(24)==0xe7e7e8u&&feedback(25)==0xe6e6e7u);
static_assert(mix(32)[0]==0x350000u&&mix(32)[1]==0x7fff00u);
}

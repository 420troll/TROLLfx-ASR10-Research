#pragma once
#include <array>
#include <cstdint>
#include "trollfx/original_parameter_conversion.hpp"
namespace trollfx::es5510::original_pitch {
inline constexpr std::array<int32_t,25> large{{-4193536,-3945216,-3681024,-3400832,-3103872,-2790144,-2457088,-2103936,-1730688,-1326336,-914432,-470656,0,498176,1026688,1587072,2180992,2808448,3474560,4180864,4927360,5720960,6559872,7447296,8371712}};
inline constexpr std::array<int32_t,25> small{{2273,2138,1995,1843,1683,1512,1332,1141,938,719,496,256,0,-270,-556,-860,-1181,-1522,-1882,-2265,-2670,-3100,-3554,-4035,-4541}};
inline constexpr auto& display=original_parameter::kDisplay;
constexpr int fine_display(int raw) noexcept {return raw < -127 || raw > 127 ? -1000 : raw<0?-display[-raw]:display[raw];}
constexpr bool encode(int rom,int semi,int raw,uint32_t& out) noexcept {if((rom!=39&&rom!=40&&rom!=41)||semi<-12||semi>12||raw<-127||raw>127||(rom==41&&semi!=0))return false;int k=(semi+12)*128+raw;k=k<0?0:k>3072?3072:k;const auto& t=rom==40?small:large;int i=k/128,f=k%128;int64_t v=t[i];if(f)v+=(int64_t(t[i+1])-t[i])*f/128;out=uint32_t(v)&0xffffffu;return true;}
struct Vector{int rom,semi,raw;uint32_t word;};
inline constexpr std::array<Vector,26> observed{{{39,1,-7,470932u},{39,0,-7,16751477u},{39,0,-6,16755154u},{39,0,-7,16751477u},{39,1,5,518821u},{39,0,5,19460u},{39,0,7,27244u},{39,0,6,23352u},{40,9,0,16774116u},{40,8,0,16774546u},{40,8,1,16774543u},{40,8,0,16774546u},{40,9,0,16774116u},{40,8,0,16774546u},{40,8,1,16774543u},{40,8,0,16774546u},{40,-7,0,1512u},{40,-8,0,1683u},{40,-8,1,1682u},{40,-8,0,1683u},{41,0,-13,16729415u},{41,0,-14,16725738u},{41,0,-13,16729415u},{41,0,-14,16725738u},{41,0,14,54488u},{41,0,13,50596u}}};
inline constexpr std::array<Vector,24> factory_predictions{{{39,0,-7,16751477u},{39,0,5,19460u},{39,0,-15,16722061u},{39,0,-5,16758831u},{39,0,4,15568u},{39,0,4,15568u},{39,-5,-21,14615341u},{39,3,0,1587072u},{40,8,0,16774546u},{40,-8,0,1683u},{40,-4,0,938u},{40,-5,1,1140u},{40,1,18,16776906u},{40,0,52,16777107u},{40,2,4,16776651u},{40,-1,13,230u},{41,0,-14,16725738u},{41,0,13,50596u},{41,0,-21,16699999u},{41,0,9,35028u},{41,0,-21,16699999u},{41,0,13,50596u},{41,0,127,494284u},{41,0,-127,16310237u}}};
template<std::size_t N> constexpr bool check(const std::array<Vector,N>& a) noexcept {for(auto v:a){uint32_t w=0;if(!encode(v.rom,v.semi,v.raw,w)||w!=v.word)return false;}return true;}
static_assert(check(observed));static_assert(check(factory_predictions));
}

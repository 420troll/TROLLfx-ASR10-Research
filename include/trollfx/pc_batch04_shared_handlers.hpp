// SPDX-License-Identifier: GPL-3.0-only
// Batch 04 shared EQ register adapters; exact observed bindings only.
// Q table: 73884c5 / ddeafd7. Frequency family: e60cfd7.
#pragma once
#include "trollfx/shared_eq_coefficients.hpp"
#include "trollfx/shared_level_coefficients.hpp"
#include "trollfx/rom08_factory_mapped_handlers.hpp"
namespace trollfx::es5510::batch04 {
using rom08::Write;
using rom08::domain;
template<unsigned A,unsigned B>
inline bool eq_q(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2,1,18))return false;
    std::uint32_t c=0;if(!shared_eq::q_observed(v,c))return false;
    w[0]={A,c};w[1]={B,shared_eq::negate(c)};n=2;return true;
}
template<unsigned A,unsigned B>
inline bool eq_mid(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2,0,9999))return false;
    const auto c=shared_eq::mid(v);
    w[0]={A,c};w[1]={B,shared_eq::negate(c)};n=2;return true;
}
template<unsigned A,unsigned B>
inline bool eq_bass(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,2,0,1000))return false;
    const auto c=shared_eq::bass(v);
    w[0]={A,c};w[1]={B,shared_eq::negate(c)};n=2;return true;
}
template<unsigned A,unsigned B=0xff,int Min=-48,int Max=24>
inline bool db_gain(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,B==0xff?1:2,Min,Max))return false;
    const auto c=shared_level::gain(v);w[0]={A,c};n=1;
    if constexpr(B!=0xff){w[1]={B,shared_eq::negate(c)};n=2;}return true;
}
template<unsigned A>
inline bool db_threshold(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1,-96,0))return false;
    w[0]={A,shared_level::threshold(v)};n=1;return true;
}
template<unsigned A>
inline bool nonlinear_level(int v,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(v,w,cap,n,1))return false;
    w[0]={A,shared_level::nonlinear(unsigned(v))};n=1;return true;
}
namespace rom28_eq {
inline constexpr auto pre_eq_fc = &eq_mid<0x5b,0x5c>;
inline constexpr auto pre_eq_q = &eq_q<0x5d,0x5e>;
inline constexpr auto eq1_fc = &eq_mid<0x61,0x62>;
inline constexpr auto eq1_q = &eq_q<0x63,0x64>;
inline constexpr auto eq2_fc = &eq_mid<0xa8,0xa9>;
inline constexpr auto eq2_q = &eq_q<0xaa,0xab>;
}
namespace rom29_eq {
inline constexpr auto pre_eq_fc = &eq_mid<0x5b,0x5c>;
inline constexpr auto pre_eq_q = &eq_q<0x5d,0x5e>;
inline constexpr auto eq1_fc = &eq_mid<0x61,0x62>;
inline constexpr auto eq1_q = &eq_q<0x63,0x64>;
inline constexpr auto eq2_fc = &eq_mid<0xa8,0xa9>;
inline constexpr auto eq2_q = &eq_q<0xaa,0xab>;
}
namespace rom30_eq {
inline constexpr auto pre_eq_fc = &eq_mid<0x5b,0x5c>;
inline constexpr auto pre_eq_q = &eq_q<0x5d,0x5e>;
inline constexpr auto eq1_fc = &eq_mid<0x61,0x62>;
inline constexpr auto eq1_q = &eq_q<0x63,0x64>;
inline constexpr auto eq2_fc = &eq_mid<0xa8,0xa9>;
inline constexpr auto eq2_q = &eq_q<0xaa,0xab>;
}
namespace rom45_eq {
inline constexpr auto bass_fc = &eq_bass<0x57,0x58>;
}
namespace rom46_eq {
inline constexpr auto mid1_fc = &eq_mid<0x5b,0x5c>;
inline constexpr auto mid1_q = &eq_q<0x5d,0x5e>;
inline constexpr auto mid2_fc = &eq_mid<0x61,0x62>;
inline constexpr auto mid2_q = &eq_q<0x63,0x64>;
}
namespace rom47_eq {
inline constexpr auto bass_fc = &eq_bass<0x57,0x58>;
inline constexpr auto mid1_fc = &eq_mid<0x5b,0x5c>;
inline constexpr auto mid1_q = &eq_q<0x5d,0x5e>;
inline constexpr auto mid2_fc = &eq_mid<0x61,0x62>;
inline constexpr auto mid2_q = &eq_q<0x63,0x64>;
}
namespace rom49_eq {
inline constexpr auto bass_fc = &eq_bass<0x57,0x58>;
inline constexpr auto mid1_fc = &eq_mid<0x5b,0x5c>;
inline constexpr auto mid1_q = &eq_q<0x5d,0x5e>;
inline constexpr auto mid2_fc = &eq_mid<0x61,0x62>;
inline constexpr auto mid2_q = &eq_q<0x63,0x64>;
}
} // namespace trollfx::es5510::batch04

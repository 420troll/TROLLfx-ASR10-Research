// SPDX-License-Identifier: GPL-3.0-only
// Batch 04 dynamics families, evidence 2b1e2ae. All 70 published observations
// independently reproduced. Full legal domains/rounding remain provisional.
#pragma once
#include "trollfx/pc_batch04_shared_handlers.hpp"
namespace trollfx::es5510::batch04 {
inline constexpr std::array<std::uint32_t,35> kCompressorRatio{{8388607,7625820,6990249,6452597,5991789,5592148,5242879,4934218,4659995,4414813,4194303,3994611,3812910,3647142,3494996,3355186,3226170,3106663,2995894,2892322,2796202,2097151,1677721,1398101,1198409,1048575,931896,838860,559240,419430,335390,279620,239784,209715,0}};
// UI integer ratio in tenths; 0 represents infinity. Nearest captured choice.
inline constexpr std::array<int,35> kRatioTenths{{10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,40,50,60,70,80,90,100,150,200,250,300,350,400,0}};
inline constexpr std::array<std::uint32_t,97> kInverseThreshold{{8076254,7197968,6415196,5717549,5095771,4541611,4047715,3607530,3215214,2865563,2553935,2276197,2028663,1808048,1611424,1436183,1280000,1140801,1016740,906170,807625,719796,641519,571754,509577,454161,404771,360753,321521,286556,255393,227619,202866,180804,161142,143618,128000,114080,101674,90617,80762,71979,64151,57175,50957,45416,40477,36075,32152,28655,25539,22761,20286,18080,16114,14361,12800,11408,10167,9061,8076,7197,6415,5717,5095,4541,4047,3607,3215,2865,2553,2276,2028,1808,1611,1436,1280,1140,1016,906,807,719,641,571,509,454,404,360,321,286,255,227,202,180,161,143,128}};
inline constexpr unsigned ratio_index(int tenths) noexcept {
    if(tenths==0)return 34;
    unsigned i=0;
    while(i+1<34&&2*tenths>kRatioTenths[i]+kRatioTenths[i+1])++i;
    return i;
}
template<unsigned Gpr,bool Expansion=false>
inline bool dynamics_ratio(int tenths,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(tenths,w,cap,n,1,0,400)|| (tenths>0&&tenths<10))return false;
    const auto c=kCompressorRatio[ratio_index(tenths)];
    w[0]={Gpr,Expansion?c>>8:c};n=1;return true;
}
template<unsigned Gpr,int MinUs,int MaxUs>
inline bool dynamics_time_us(int us,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(us,w,cap,n,1,MinUs,MaxUs)||us<=0)return false;
    const auto delta=281000000u/unsigned(us);
    const auto c=delta>=8388608u?0u:8388608u-delta;
    w[0]={Gpr,c};n=1;return true;
}
template<unsigned Gpr>
inline bool inverse_time_ms(int ms,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(ms,w,cap,n,1,1,10000))return false;
    w[0]={Gpr,289262u/unsigned(ms)};n=1;return true;
}
inline bool expander_threshold(int db,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(db,w,cap,n,2,-96,0))return false;
    w[0]={0x89,shared_level::threshold(db)};
    w[1]={0x8e,kInverseThreshold[db+96]};n=2;return true;
}
// No ratio destinations assumed for ROM43/44; key routing still unknown.
} // namespace trollfx::es5510::batch04

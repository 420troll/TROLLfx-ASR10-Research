#pragma once
#include <array>
#include <cstdint>
namespace trollfx::es5510::original_vcf_filter {
inline constexpr std::array<std::uint32_t,26> q{{8388607,8388607,7625820,6990249,6452597,5991789,5592148,5242879,4934218,4659995,4414813,4194303,3994611,3812910,3647142,3494996,3355186,3226170,3106663,2995894,2892322,2796202,2097151,1677721,1398101,1198409}};
inline constexpr std::array<int,32> guitar_hp_hz{{4,5,6,7,9,11,13,15,18,22,26,31,37,44,52,62,74,88,100,125,150,175,210,250,300,350,420,500,600,700,850,1000}};
inline constexpr std::array<std::uint32_t,32> guitar_hp{{8380429,8379086,8377039,8374679,8372242,8368902,8365183,8360954,8355653,8349312,8341965,8333095,8322569,8309994,8294994,8277215,8255962,8230603,8200372,8164318,8121198,8069671,8007995,7934081,7845413,7738830,7610500,7455619,7268203,7040743,6763696,6424907}};
inline constexpr std::array<std::uint32_t,5> rom27_hp{{8388508,7432039,6372914,5208062,3936067}};
constexpr bool resonance(int v,std::uint32_t& out) noexcept {if(v<1||v>25)return false;out=q[v];return true;}
constexpr bool pre_hp(int v,std::uint32_t& out) noexcept {if(v<0||v>1000)return false;auto i=v/256;out=std::uint32_t(std::int64_t(rom27_hp[i])+(std::int64_t(rom27_hp[i+1])-rom27_hp[i])*(v%256)/256);return true;}
constexpr bool guitar_highpass(int hz,std::uint32_t& out) noexcept {for(unsigned i=0;i<guitar_hp_hz.size();++i)if(guitar_hp_hz[i]==hz){out=guitar_hp[i];return true;}return false;}
static_assert(q[21]==0x2aaaaau&&q[22]==0x1fffffu);
}

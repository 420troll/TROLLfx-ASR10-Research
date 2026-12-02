// SPDX-License-Identifier: GPL-3.0-only
// Hybrid original-record / provisional listening candidate.
// 27fe518: 9 direct original records. Display mapping 4/4.5/5/6/8 kHz
// confirmed by captured before/after writes and DSP consumers; 2/2.5/3/3.5
// inferred from frequency reconstruction, not isolated LCD edits.
// Other values interpolate or use previous bounded analytic candidates.
// Record 9 at FB6320 is unresolved (two 0x3fffff words), not used.
// One-pole bindings unchanged: 4b3955a.
#pragma once
#include "trollfx/pc_batch04_shared_handlers.hpp"
namespace trollfx::es5510::filter_revision {
using rom08::Write;
using rom08::domain;
inline constexpr std::array<std::uint8_t,8> kGuitarRegisters{{0xa0,0xa2,0xa1,0xa3,0xa4,0xa5,0xb6,0xb7}};
inline constexpr std::array<std::array<int,8>,27> kGuitarLowPass{{
    {{170825, 341651, 151672, 303345, -2873621, -2713833, 6384621, 6301445}},
    {{233238, 466476, 240390, 480780, -2661787, -2351347, 5923137, 5584091}},
    {{338619, 677238, 306347, 612695, -2361055, -2123844, 5200883, 5092756}},
    {{414966, 829932, 412371, 824742, -2170408, -1800039, 4704845, 4344856}},
    {{535720, 1071440, 486016, 972033, -1896975, -1593937, 3948396, 3844173}},
    {{618735, 1237470, 598013, 1196026, -1721920, -1296686, 3441282, 3098937}},
    {{744307, 1488614, 672054, 1344109, -1468496, -1105051, 2685571, 2611137}},
    {{846057, 1692114, 759605, 1519210, -1267091, -873884, 2077165, 2029768}},
    {{947807, 1895614, 847155, 1694311, -1065686, -642718, 1468759, 1448399}},
    {{1031178, 2062356, 911076, 1822153, -875826, -420035, 945416, 970032}},
    {{1114549, 2229097, 974998, 1949996, -685965, -197353, 422073, 491665}},
    {{1197919, 2395839, 1038919, 2077838, -496105, 25330, -101270, 13298}},
    {{1281290, 2562580, 1102840, 2205680, -306245, 248012, -624613, -465069}},
    {{1411118, 2822236, 1217062, 2434124, -349060, 209884, -1101109, -883828}},
    {{1548322, 3096645, 1338931, 2677861, -416451, 147128, -1582535, -1308546}},
    {{1693807, 3387615, 1469602, 2939203, -509809, 58152, -2071116, -1742255}},
    {{1848648, 3697297, 1610482, 3220965, -631108, -59368, -2569181, -2188258}},
    {{2014122, 4028245, 1763294, 3526587, -782986, -208628, -3079200, -2650242}},
    {{2191748, 4383496, 1930155, 3860310, -968869, -393894, -3603820, -3132422}},
    {{2383334, 4766669, 2113703, 4227407, -1193128, -620786, -4145905, -3639724}},
    {{2591045, 5182090, 2317254, 4634508, -1461301, -896685, -4708575, -4178027}},
    {{2817481, 5634962, 2545029, 5090057, -1780374, -1231309, -5295245, -4754502}},
    {{3065784, 6131569, 2802485, 5604969, -2159172, -1637561, -5909661, -5378073}},
    {{3339775, 6679549, 3096795, 6193590, -2608870, -2132779, -6555924, -6060096}},
    {{3644121, 7288242, 3437573, 6875146, -3143692, -2740638, -7238489, -6815350}},
    {{3972567, 7945134, 3837997, 7675994, -3758677, -3494116, -7937288, -7663569}},
    {{3972567, 7945134, 3911733, 7823466, -3758677, -3636888, -7937288, -7815739}}
}};
inline bool guitar_lowpass(int hz,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(hz,w,cap,n,8,2000,15000))return false;
    const auto i=std::min(25,(hz-2000)/500);
    const auto r=hz-2000-i*500;
    for(std::size_t k=0;k<8;++k){
        const auto a=kGuitarLowPass[i][k],b=kGuitarLowPass[i+1][k];
        const auto c=a+int((std::int64_t(b)-a)*r/500);
        w[k]={kGuitarRegisters[k],std::uint32_t(c)&0xffffffu};
    }
    n=8;return true;
}
struct PoleAnchor {int hz;std::uint32_t word;};
// The final 8000 Hz word is ROM46 initialization inference, not an isolated
// ROM47 edit. Preserve the full 24-bit pattern, including the sign bit.
inline constexpr std::array<PoleAnchor,7> kDetectorHp{{{4,8222u},{5,9777u},{210,364274u},{250,431454u},{850,1371094u},{1000,1607274u},{8000,8884625u}}};
template<unsigned R>
inline bool detector_highpass(int hz,Write* w,std::size_t cap,std::size_t& n) noexcept {
    if(!domain(hz,w,cap,n,1,4,8000))return false;
    for(std::size_t i=1;i<kDetectorHp.size();++i){
        const auto a=kDetectorHp[i-1],b=kDetectorHp[i];
        if(hz<=b.hz){
            const auto c=a.word+std::uint32_t((std::uint64_t(b.word-a.word)*unsigned(hz-a.hz))/unsigned(b.hz-a.hz));
            w[0]={R,c};n=1;return true;
        }
    }
    return false;
}
} // namespace trollfx::es5510::filter_revision

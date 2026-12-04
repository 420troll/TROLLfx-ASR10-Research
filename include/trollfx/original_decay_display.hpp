// SPDX-License-Identifier: GPL-3.0-only
// Derived numerical display values, evidence ba59aab41683b54086199200cd5beab8d82869b9.
// ROM17 shares ROM14's table provisionally (pointer confirmation outstanding).
#pragma once
#include <array>
namespace trollfx::es5510::original_decay {
inline constexpr std::array<int,128> kRom14{{
    20,36,39,41,43,45,46,48,49,50,51,53,54,55,56,57,
    58,60,61,62,63,64,65,67,68,69,70,71,73,74,75,76,
    78,79,80,82,83,84,86,87,89,90,92,93,95,97,98,100,
    102,103,105,107,109,111,113,115,117,119,121,123,126,128,130,133,
    135,138,141,144,146,149,153,156,159,162,166,170,173,177,182,186,
    190,195,200,205,210,215,221,227,234,240,247,254,262,270,279,288,
    298,308,320,331,344,358,372,388,405,424,444,466,491,518,548,581,
    619,662,711,767,833,910,1000,1120,1260,1440,1690,2030,2540,3390,5100,10000,
}};
inline constexpr std::array<int,128> kRom15{{
    20,27,31,35,38,40,42,45,47,49,51,53,55,57,59,61,
    63,64,66,68,70,72,74,76,78,80,82,84,86,88,90,92,
    94,96,98,100,102,105,107,109,112,114,117,119,122,124,127,130,
    133,135,138,141,144,147,151,154,157,161,164,168,172,175,179,183,
    188,192,196,201,206,210,215,221,226,231,237,243,249,256,262,269,
    277,284,292,300,309,318,327,337,347,358,369,381,394,407,421,436,
    452,469,487,506,527,549,573,598,626,656,689,725,765,809,858,912,
    974,1040,1120,1210,1320,1450,1600,1780,2010,2310,2710,3260,4090,5480,8250,15000,
}};
inline constexpr std::array<int,128> kRom16{{
    70,81,88,93,97,101,105,108,112,115,118,121,124,127,130,133,
    136,139,141,144,147,150,153,156,159,162,165,168,171,174,177,180,
    184,187,190,193,197,200,204,207,211,215,219,222,226,230,234,239,
    243,247,252,256,261,266,271,276,281,286,291,297,303,308,315,321,
    327,334,340,347,355,362,370,378,386,394,403,412,422,432,442,452,
    463,475,487,499,512,526,540,555,571,588,605,623,643,663,685,707,
    732,758,785,815,846,880,916,956,998,1040,1100,1150,1210,1280,1350,1440,
    1530,1640,1760,1900,2060,2250,2490,2770,3120,3580,4190,5030,6310,8430,12000,25000,
}};
inline constexpr std::array<int,128> kRom18{{
    40,43,46,49,52,54,56,58,60,61,63,65,66,68,70,71,
    73,74,76,78,79,81,82,84,86,87,89,91,92,94,96,98,
    99,101,103,105,107,109,111,113,115,117,119,121,123,125,127,130,
    132,135,137,140,142,145,147,150,153,156,159,162,165,168,172,175,
    179,182,186,190,194,198,202,207,211,216,221,226,231,236,242,248,
    254,260,267,274,281,289,297,305,314,323,332,342,353,364,376,389,
    402,417,432,448,466,484,504,526,550,575,603,634,667,705,746,792,
    844,903,970,1050,1140,1240,1370,1530,1720,1980,2310,2780,3480,4660,7000,14000,
}};
constexpr const std::array<int,128>* table(unsigned slot) noexcept {
    switch(slot){case 14:case 17:case 21:return &kRom14;case 15:return &kRom15;
    case 16:return &kRom16;case 18:return &kRom18;default:return nullptr;}
}
constexpr unsigned nearest(const std::array<int,128>& t,int value) noexcept {
    if(value<=t[0])return 0;
    if(value>=t[127])return 127;
    unsigned lo=0,hi=127;
    while(hi-lo>1){const auto mid=(hi+lo)/2;if(t[mid]<value)lo=mid;else hi=mid;}
    return value-t[lo]<=t[hi]-value?lo:hi;
}
constexpr unsigned index(unsigned slot,int value) noexcept {
    const auto* t=table(slot);return t?nearest(*t,value):0;
}
constexpr bool verify() noexcept {
    for(unsigned slot:{14u,15u,16u,17u,18u,21u}){
        const auto& t=*table(slot);
        for(unsigned i=0;i<128;++i){
            if(i&&t[i]<=t[i-1])return false;
            if(nearest(t,t[i])!=i)return false;
        }
    }
    return true;
}
static_assert(verify(),"Original decay table roundtrip");
static_assert(index(14,79)==33);
static_assert(index(14,78)==32);
static_assert(index(14,78)==32);
static_assert(index(14,78)==32);
static_assert(index(14,95)==44);
static_assert(index(14,71)==27);
static_assert(index(15,102)==36);
static_assert(index(15,100)==35);
static_assert(index(15,100)==35);
static_assert(index(15,175)==61);
static_assert(index(15,38)==4);
static_assert(index(15,407)==93);
static_assert(index(16,286)==57);
static_assert(index(16,281)==56);
static_assert(index(16,281)==56);
static_assert(index(16,327)==64);
static_assert(index(16,243)==48);
static_assert(index(16,347)==67);
static_assert(index(17,73)==28);
static_assert(index(17,71)==27);
static_assert(index(17,71)==27);
static_assert(index(17,372)==102);
static_assert(index(17,20)==0);
static_assert(index(17,424)==105);
static_assert(index(18,267)==82);
static_assert(index(18,260)==81);
static_assert(index(18,260)==81);
static_assert(index(18,202)==70);
static_assert(index(18,94)==29);
static_assert(index(18,504)==102);
static_assert(index(21,177)==77);
static_assert(index(21,173)==76);
static_assert(index(21,173)==76);
static_assert(index(21,270)==93);
static_assert(index(21,320)==98);
static_assert(index(21,20)==0);
}

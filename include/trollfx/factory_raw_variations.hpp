// Exact lookup-backed retained raw factory aliases, original OS trace 588c13f.
// Only current raw-enabled bindings are included; no inferred hidden values.
#pragma once
#include <array>
#include <string_view>
#include <cstddef>
namespace trollfx::es5510::factory_raw_variations {
inline constexpr std::array<std::string_view,8> ids7{{"bus1_mix","bus2_mix","hf_damping","hf_bandwidth","detune_amt","center","width","depth"}};
inline constexpr std::array<std::array<int,8>,4> raw7{{{{32,32,10,110,12,0,96,127}},{{32,32,10,110,12,32,7,127}},{{32,32,10,110,12,96,15,127}},{{32,32,10,110,12,0,52,127}}}};
inline constexpr std::array<std::string_view,8> ids8{{"bus1_mix","bus2_mix","hf_damping","hf_bandwidth","detune_amt","center","width","depth"}};
inline constexpr std::array<std::array<int,8>,4> raw8{{{{32,32,0,110,16,25,25,127}},{{32,32,0,110,16,8,6,127}},{{32,32,0,110,16,64,127,127}},{{32,32,0,110,16,64,7,127}}}};
inline constexpr std::array<std::string_view,5> ids37{{"width","center","phase_fb","notch","feedback"}};
inline constexpr std::array<std::array<int,5>,4> raw37{{{{101,-27,107,103,31}},{{80,-21,102,127,18}},{{17,96,65,127,0}},{{88,4,116,100,6}}}};
constexpr bool lookup(unsigned slot,std::size_t variation,std::string_view id,int& out) noexcept {
    if(variation>=4)return false;
    if((slot==39||slot==40||slot==41)&&(id=="fine1"||id=="fine2")){
        constexpr int pitch[3][4][2]={{{-7,5},{-15,-5},{4,4},{-21,0}},{{0,0},{0,1},{18,52},{4,13}},{{-14,13},{-21,9},{-21,13},{127,-127}}};
        out=pitch[slot-39][variation][id=="fine2"];return true;
    }
    // Original OS all eight variation initialization captures, 467ff450.
    if(slot==4||slot==5){
        constexpr int mix[2][4]={{32,54,20,20},{32,54,32,32}};
        constexpr int feedback[4]={24,127,24,70};
        if(id=="bus1"){out=mix[slot-4][variation];return true;}
        if(id=="feedback"){out=feedback[variation];return true;}
        if(id=="bus2"){out=30;return true;}
        if(id=="feedback2"){out=32;return true;}
    }
    if(slot==7) { for(std::size_t i=0;i<ids7.size();++i) if(ids7[i]==id){out=raw7[variation][i];return true;} }
    if(slot==8) { for(std::size_t i=0;i<ids8.size();++i) if(ids8[i]==id){out=raw8[variation][i];return true;} }
    if(slot==9){
        if(id=="rotor_fast"){out=96;return true;}
        if(id=="rotor_slow"){out=variation==3?7:1;return true;}
        if(id=="rotor_inertia"){out=variation==3?64:50;return true;}
    }
    if(slot==37) { for(std::size_t i=0;i<ids37.size();++i) if(ids37[i]==id){out=raw37[variation][i];return true;} }
    return false;
}
}

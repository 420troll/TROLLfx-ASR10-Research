// SPDX-License-Identifier: GPL-3.0-only
// Display-domain defaults, OS 3.53 editor inventory V04.
// Source: research/all-rom-firmware-evidence:research/evidence/rom35/variations.json
// Blob ecfeabf2d0a9e606f435fc13565ed90065301b04. Raw program/initialization/routing equivalence is unresolved.
#pragma once
#include "trollfx/rom10_variation_modulation.hpp"
#include <array>
#include <string_view>
namespace trollfx::es5510::rom35 {
inline constexpr std::array<const char*,4> kVariationNames{{"1 PAN A FLANGE", "2 KEYS FLANGE", "3 PSYCHO FLANGE", "4 SAMPLE AND HOLD"}};
inline constexpr std::array<std::string_view,20> kVariationControlIds{{
    "dly_time_l", "dly_time_r", "echo_time_l", "echo_time_r", "delay_feedback", "flange_feedback", "lr_lfo_phase", "bus1_mix", "bus2_mix", "flange_rate", "width", "flange_center", "notch_depth", "sample_hold_rate", "echo_level", "bass_fc", "bass_gain", "treble_fc", "treble_gain", "eq_trim"
}};
using FullVariationRows=std::array<std::array<int,20>,4>;
inline constexpr FullVariationRows kVariationDefaults{{
    {{300, 300, 300, 300, 0, -35, 0, 99, 90, 31, 4, 1, -99, 0, 0, 500, 0, 1, 0, 0}},
    {{375, 500, 1250, 1500, 10, -32, 0, 98, 86, 33, 9, 4, -82, 0, 24, 64, -3, 5, 0, 0}},
    {{500, 750, 1250, 1500, 18, 74, 0, 99, 85, 24, 32, 6, 0, 0, 0, 129, -6, 5, 0, 0}},
    {{500, 750, 1250, 1500, 10, 99, 0, 99, 50, 61, 20, 1, 23, 79, 50, 129, -6, 5, 0, 0}}
}};
// First seven columns match the current mapped preview. Other columns
// retain authentic defaults without presenting inactive host controls.
using Rom35VariationBuffers=rom10::VariationBuffers<FullVariationRows>;
constexpr int variationDefault(std::size_t variation,std::string_view id) noexcept {
    if(variation>=kVariationDefaults.size()) return 0;
    for(std::size_t i=0;i<kVariationControlIds.size();++i)
        if(kVariationControlIds[i]==id) return kVariationDefaults[variation][i];
    return 0;
}
}

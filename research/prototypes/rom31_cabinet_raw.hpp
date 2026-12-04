#pragma once
#include <array>
#include <cstdint>
#include "trollfx/rom10_mix_coefficients.hpp"
namespace trollfx::es5510::rom31_research {
struct Preset {int mix1,mix2,gain;};
inline constexpr std::array<Preset,4> presets{{{127,127,16},{96,127,16},{64,96,16},{32,77,19}}};
constexpr bool mix_words(int raw,std::array<std::uint32_t,2>& w) noexcept {if(raw<0||raw>127)return false;w={std::uint32_t(rom10::kMixTableB[raw])<<8,std::uint32_t(rom10::kMixTableB[127-raw])<<8};return true;}
}

// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace trollfx::es5510::fx_unit {
enum class InsertRoute { PackageSingle, LegacySplit, Bus1Verified };
// ROM07/08 all four variations: 179948d503788802b7424e1e31d70236b8c5740d.
// BUS1 is our stereo insert policy, not a claim about original voice patch defaults.
constexpr InsertRoute insert_route(unsigned slot) noexcept {
    // Single stereo insert follows the primary serial processing chain.
    // ROM06/09/11/13 variation 1: measured primary processing on SER0.
    // ROM12 primary distortion/modulation path verified on SER0.
    // ROM10 has three independently processed paths; retain its existing split.
    // ROM04/05: user-selected one-bus insert, BUS1 long-delay path.
    if (slot == 4 || slot == 5 || slot == 6 || slot == 7 || slot == 8 || slot == 9 || slot == 11 || slot == 12 || slot == 13)
        return InsertRoute::Bus1Verified;
    if (slot == 1 ||
        (slot >= 33 && slot <= 36) || slot == 42 ||
        (slot >= 43 && slot <= 49)) return InsertRoute::PackageSingle;
    return InsertRoute::LegacySplit;
}
constexpr std::uint8_t kBus1Serial = 0;
constexpr std::uint8_t kBus2Serial = 2;
constexpr std::uint8_t kBus3Serial = 3;
constexpr std::uint8_t kMainOutputSerial = 1;
static_assert(insert_route(4) == InsertRoute::Bus1Verified);
static_assert(insert_route(5) == InsertRoute::Bus1Verified);
static_assert(insert_route(12) == InsertRoute::Bus1Verified);
static_assert(insert_route(10) == InsertRoute::LegacySplit);
static_assert(insert_route(7) == InsertRoute::Bus1Verified);
static_assert(insert_route(8) == InsertRoute::Bus1Verified);
static_assert(insert_route(1) == InsertRoute::PackageSingle);
}

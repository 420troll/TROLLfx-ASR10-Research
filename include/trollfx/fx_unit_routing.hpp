// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
namespace trollfx::es5510::fx_unit {
enum class InsertRoute { PackageSingle, LegacySplit, Bus1VerifiedV1 };
// ROM07/08 isolated variation-1 evidence: 21441c5ceaf3628e96dde1d7898155571553a6c8.
// BUS1 is our stereo insert policy, not a claim about original voice patch defaults.
constexpr InsertRoute insert_route(unsigned slot) noexcept {
    if (slot == 7 || slot == 8) return InsertRoute::Bus1VerifiedV1;
    if (slot == 1 || slot == 4 || slot == 5 || slot == 6 ||
        (slot >= 33 && slot <= 36) || slot == 42 ||
        (slot >= 43 && slot <= 49)) return InsertRoute::PackageSingle;
    return InsertRoute::LegacySplit;
}
constexpr std::uint8_t kBus1Serial = 0;
constexpr std::uint8_t kBus2Serial = 2;
constexpr std::uint8_t kBus3Serial = 3;
constexpr std::uint8_t kMainOutputSerial = 1;
static_assert(insert_route(7) == InsertRoute::Bus1VerifiedV1);
static_assert(insert_route(8) == InsertRoute::Bus1VerifiedV1);
static_assert(insert_route(1) == InsertRoute::PackageSingle);
}

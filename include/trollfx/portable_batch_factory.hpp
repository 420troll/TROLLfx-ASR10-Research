// SPDX-License-Identifier: GPL-3.0-only
// One host-independent factory for every slot. Keep approved specializations
// until their behavior has been demonstrated equivalent to generic processing.
#pragma once
#include "trollfx/fx_unit_registry.hpp"
#include "trollfx/room_effect_controller.hpp"
#include "trollfx/small_plate_effect_controller.hpp"
#include "trollfx/dual_delays_effect_controller.hpp"
#include <memory>
namespace trollfx::es5510::portable_batch {
enum class Path { Generic, Room, DualDelays, SmallPlate };
inline constexpr Path path(EffectSlot slot) noexcept {
    return slot==3?Path::Room:slot==4?Path::DualDelays:
           slot==17?Path::SmallPlate:Path::Generic;
}
// Control thread only. Every instance has its own runtime and mutable state.
inline std::unique_ptr<EffectController> create(EffectSlot slot) {
    const auto* d=fx_unit::find(slot);
    if(!d||!fx_unit::validate(*d)) return {};
    switch(path(slot)) {
    case Path::Room: return std::make_unique<RoomEffectController>();
    case Path::DualDelays: return std::make_unique<DualDelaysEffectController>();
    case Path::SmallPlate: return std::make_unique<SmallPlateEffectController>();
    case Path::Generic: return std::make_unique<FactoryProgramController>(d->mappings,d->mapping_count);
    }
    return {};
}
// Generic registry metadata is not authoritative for specialized controllers.
// Host must use their own approved definitions. Hall requires its existing
// compatibility preparation path; no automatic migration of Hall is claimed.
}

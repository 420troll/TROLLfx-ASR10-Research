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
enum class Path { Generic, Hall, Room, DualDelays, SmallPlate };
inline constexpr Path path(EffectSlot slot) noexcept {
    return slot==1?Path::Hall:slot==3?Path::Room:slot==4?Path::DualDelays:
           slot==17?Path::SmallPlate:Path::Generic;
}
// Use the exact listening-approved Hall compatibility routine at 48 kHz.
// Reject the in-memory overload until it supports the same raw-state path.
class HallController final : public EffectController {
    FactoryProgramController engine_{batch06::rom01::kMappings.data(),batch06::rom01::kMappings.size()};
public:
    bool prepare(const ValidatedEffectPackage& p,double rate) override {
#if TROLLFX_ENABLE_HALL_DECAY_COMPAT
        return engine_.prepareHallCompatibility(p,rate);
#else
        (void)p;(void)rate;return false;
#endif
    }
    bool prepare(const ValidatedEffectPackage&,std::shared_ptr<const es5510_capture::State>,double) override {return false;}
    bool setParameter(std::string_view id,std::int32_t v) noexcept override {return engine_.setParameter(id,v);}
    void setMix(float v) noexcept override {engine_.setMix(v);}
    bool reset() noexcept override {return engine_.reset();}
    void process(const float* const* in,float* const* out,std::size_t n) noexcept override {engine_.process(in,out,n);}
    RuntimeRealtimeStatus getRealtimeStatus() const noexcept override {return engine_.getRealtimeStatus();}
};
// Control thread only. Every instance has its own runtime and mutable state.
inline std::unique_ptr<EffectController> create(EffectSlot slot) {
    const auto* d=fx_unit::find(slot);
    if(!d||!fx_unit::validate(*d)) return {};
    switch(path(slot)) {
    case Path::Hall: return std::make_unique<HallController>();
    case Path::Room: return std::make_unique<RoomEffectController>();
    case Path::DualDelays: return std::make_unique<DualDelaysEffectController>();
    case Path::SmallPlate: return std::make_unique<SmallPlateEffectController>();
    case Path::Generic: return std::make_unique<FactoryProgramController>(d->mappings,d->mapping_count);
    }
    return {};
}
// Generic registry metadata is not authoritative for specialized controllers.
// Host must use their own approved definitions. Hall uses its compatibility
// preparation path; in-memory checkpoint preparation is deliberately unsupported.
}

// SPDX-License-Identifier: GPL-3.0-only
#include "SmallPlateBackend.h"

namespace {
const FactoryEffectIdentity kSmallPlateIdentity{
    17, "SMALL PLATE", "784a67346a1c850ee6d5e78d0168a0230149fc19b41dda81ff7ab4b69f3ec72b",
    89, 88, 29761.895, 1, {0x48, 2, 1, true}
};
}

SmallPlateBackend::SmallPlateBackend() : provider_(kSmallPlateIdentity) {}

bool SmallPlateBackend::prepare(double host_rate_hz) noexcept {
    const auto* package = provider_.package();
    controller_.enableProductionRouting();
    return package && controller_.prepare(*package, host_rate_hz);
}

bool SmallPlateBackend::set_parameter(trollfx::es5510::SmallPlateParameter parameter,
                                      int mapping_value) noexcept {
    return controller_.setParameter(parameter, mapping_value);
}

void SmallPlateBackend::set_mix(float percent) noexcept { controller_.setMix(percent); }

trollfx::es5510::RuntimeRealtimeStatus SmallPlateBackend::runtime_status() const noexcept {
    return controller_.getRealtimeStatus();
}

void SmallPlateBackend::process(const float* const* inputs, float* const* outputs,
                                std::size_t frames) noexcept {
    controller_.process(inputs, outputs, frames);
}

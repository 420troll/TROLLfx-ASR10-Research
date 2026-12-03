// SPDX-License-Identifier: GPL-3.0-only
#include "ASR10RoomBackend.h"

bool ASR10RoomBackend::prepare(double host_rate_hz) noexcept {
    const auto* package = provider_->room_package();
    controller_.enableProductionRouting();
    return package && controller_.prepare(*package, host_rate_hz);
}

bool ASR10RoomBackend::set_parameter(trollfx::es5510::RoomParameter parameter,
                                     int display_value) noexcept {
    return controller_.setParameter(parameter, display_value);
}

void ASR10RoomBackend::set_mix(float wet_percent) noexcept {
    controller_.setMix(wet_percent);
}

trollfx::es5510::RuntimeRealtimeStatus ASR10RoomBackend::runtime_status() const noexcept {
    return controller_.getRealtimeStatus();
}

void ASR10RoomBackend::process(const float* const* inputs, float* const* outputs,
                               std::size_t frames) noexcept {
    controller_.process(inputs, outputs, frames);
}

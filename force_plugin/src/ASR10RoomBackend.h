// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ASR10RoomPackageProvider.h"
#include "trollfx/room_effect_controller.hpp"
#include <cstddef>
class ASR10RoomBackend final {
public:
    bool prepare(double host_rate_hz) noexcept;
    bool set_parameter(trollfx::es5510::RoomParameter parameter, int display_value) noexcept;
    void set_mix(float wet_percent) noexcept;
    trollfx::es5510::RuntimeRealtimeStatus runtime_status() const noexcept;
    void process(const float* const* inputs, float* const* outputs, std::size_t frames) noexcept;
private:
    const ASR10RoomPackageProvider* provider_ = &ASR10RoomPackageProvider::instance();
    trollfx::es5510::RoomEffectController controller_;
};

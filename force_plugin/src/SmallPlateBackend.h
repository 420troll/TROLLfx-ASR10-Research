// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "FactoryPackageProvider.h"
#include "trollfx/small_plate_effect_controller.hpp"
#include <cstddef>

class SmallPlateBackend final {
public:
    SmallPlateBackend();
    bool prepare(double host_rate_hz) noexcept;
    bool set_parameter(trollfx::es5510::SmallPlateParameter parameter, int mapping_value) noexcept;
    void set_mix(float percent) noexcept;
    trollfx::es5510::RuntimeRealtimeStatus runtime_status() const noexcept;
    void process(const float* const* inputs, float* const* outputs, std::size_t frames) noexcept;
private:
    FactoryPackageProvider provider_;
    trollfx::es5510::SmallPlateEffectController controller_;
};

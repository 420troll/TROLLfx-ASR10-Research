// ROM-10 V0.5 factory variation edit buffers and host modulation preview.
// Factory displayed defaults: OS 3.53 live editor inventory V04, slot 10,
// blob 18b2ac5a8273c028dc467ad3b180af0e1c7f1b83.
// Transfer function is provisional: original OS indirect modulation math is
// not yet recovered. Original DSP regeneration path remains GPR 06.
#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace trollfx::es5510::rom10 {
enum class ModSource : int {
    Wheel, PBend, Pressure, Pedal, XCtrl, Keyboard, Velocity, KeyDown,
    Sustain, FootSwitchL, Patch, Off
};
inline constexpr std::array<const char*,12> kModNames{{
    "WHEEL","PBEND","PRESS","PEDAL","XCTRL","KBD","VEL","KEYDN","SUSTN","FSW-L","PATCH","OFF"
}};
inline constexpr std::array<const char*,11> kModInputNames{{
    "M Wheel","M Bend","M Press","M Pedal","M XCtrl","M Kbd","M Vel","M KeyDn","M Sustn","M FswL","M Patch"
}};
inline constexpr std::array<const char*,4> kVariationNames{{
    "1 Warm Chorus","2 Fat Chorus","3 Wide Police","4 Wheel-Delay"
}};
// Parameter order is exactly the desktop kMappings order, then source, amount.
// Host controls are deliberately outside the variation buffers.
inline constexpr std::array<std::array<int,17>,4> kVariationDefaults{{
    {{1,36,12,10,28,25,25,25,50,100,200,0,24,5,25,0,0}},
    {{1,36,12,24,28,25,25,25,99,100,200,0,24,5,25,0,0}},
    {{1,36,12,1,62,25,25,25,50,100,200,50,24,5,25,0,0}},
    {{1,36,12,30,4,25,25,25,99,100,200,0,24,5,0,0,99}}
}};
inline constexpr std::array<double,11> kModInputDefaults{{0,0.5,0,0,0,0,0,0,0,0,0}};
inline int modulated_feedback(int base,int source,int amount,
        const std::array<double,11>& inputs) noexcept {
    base=std::clamp(base,0,99);
    amount=std::clamp(amount,-99,99);
    if (source<0 || source>=static_cast<int>(ModSource::Off) || amount==0) return base;
    auto v=inputs[static_cast<std::size_t>(source)];
    if (!std::isfinite(v)) return base;
    v=std::clamp(v,0.0,1.0);
    if (source==static_cast<int>(ModSource::PBend)) v=v*2.0-1.0;
    // Switch sources are binary. PATCH retains an automatable continuous input
    // until original patch encoding is recovered.
    if (source==static_cast<int>(ModSource::KeyDown) ||
        source==static_cast<int>(ModSource::Sustain) ||
        source==static_cast<int>(ModSource::FootSwitchL)) v=v>=0.5?1.0:0.0;
    return std::clamp(base+static_cast<int>(std::lround(amount*v)),0,99);
}
}

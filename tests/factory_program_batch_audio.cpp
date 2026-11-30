// Offline batch smoke test for generated program-only identities.
// Requires the local, trusted FactoryAssets tree in TROLLFX_FACTORY_PACKAGES_DIR.
#include "FactoryPackageProvider.h"
#include "factory_program_identities.hpp"
#include "trollfx/factory_program_controller.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

int main() {
    constexpr int frames = 22050;
    std::vector<float> left(frames), right(frames), wet_left(frames), wet_right(frames),
        dry_left(frames), dry_right(frames);
    for (int i = 0; i < frames; ++i) {
        const float x = static_cast<float>(i);
        left[i] = 0.18f * std::sin(0.0213f * x) + 0.07f * std::sin(0.071f * x);
        right[i] = 0.16f * std::sin(0.0191f * x + 0.7f) + 0.05f * std::sin(0.053f * x);
    }
    auto identities = factory_program_identities();
    for (const auto& identity : identities) {
        FactoryPackageProvider provider(identity);
        const auto* package = provider.package();
        if (!package) {
            std::fprintf(stderr, "slot %u package validation failed\n", identity.slot);
            return 1;
        }
        trollfx::es5510::FactoryProgramController controller;
        if (!controller.prepare(*package, 44100.0)) {
            std::fprintf(stderr, "slot %u runtime prepare failed\n", identity.slot);
            return 1;
        }
        controller.setMix(100.0f);
        const float* inputs[2] = {left.data(), right.data()};
        float* outputs[2] = {wet_left.data(), wet_right.data()};
        controller.process(inputs, outputs, frames);
        trollfx::es5510::FactoryProgramController dry_controller;
        if (!dry_controller.prepare(*package, 44100.0)) {
            std::fprintf(stderr, "slot %u dry reference prepare failed\n", identity.slot);
            return 1;
        }
        dry_controller.setMix(0.0f);
        float* dry_outputs[2] = {dry_left.data(), dry_right.data()};
        dry_controller.process(inputs, dry_outputs, frames);
        double energy = 0.0;
        double wet_dry_delta = 0.0;
        float peak = 0.0f;
        for (int i = 0; i < frames; ++i) {
            for (const float sample : {wet_left[i], wet_right[i]}) {
                if (!std::isfinite(sample)) {
                    std::fprintf(stderr, "slot %u produced non-finite audio\n", identity.slot);
                    return 1;
                }
                peak = std::max(peak, std::abs(sample));
                energy += static_cast<double>(sample) * sample;
            }
            wet_dry_delta += std::abs(static_cast<double>(wet_left[i] - dry_left[i]));
            wet_dry_delta += std::abs(static_cast<double>(wet_right[i] - dry_right[i]));
        }
        if (energy < 1.0e-10 || peak > 8.0f || wet_dry_delta < 1.0) {
            std::fprintf(stderr, "slot %u audio bounds/wet-path failed: peak=%g energy=%g wet-dry-delta=%g\n",
                         identity.slot, peak, energy, wet_dry_delta);
            return 1;
        }
        std::printf("slot=%02u name=%s peak=%.6f rms=%.6f wet-dry-delta=%.3f\n", identity.slot,
                    identity.name.c_str(), peak, std::sqrt(energy / (2.0 * frames)), wet_dry_delta);
    }
    std::puts("FACTORY_PROGRAM_BATCH_AUDIO_PASS slots=50 original_dsp=active mix=100");
    return 0;
}

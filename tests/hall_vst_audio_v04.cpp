// Focused audio A/B test for the dedicated V0.4 HALL VST2.
#include "mpc_vst2_abi.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <dlfcn.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int kRate = 48000, kBlock = 256, kFrames = 48000;
struct Host { int rate = kRate, block = kBlock; } host;
VstIntPtr callback(AEffect*, VstInt32 op, VstInt32, VstIntPtr, void*, float) {
    if (op == audioMasterVersion) return 2400;
    if (op == audioMasterGetSampleRate) return host.rate;
    if (op == audioMasterGetBlockSize) return host.block;
    return 0;
}
using Entry = AEffect*(*)(audioMasterCallback);
struct Plugin {
    void* so = nullptr; AEffect* fx = nullptr;
    explicit Plugin(const char* path) {
        so = dlopen(path, RTLD_NOW | RTLD_LOCAL); if (!so) throw std::runtime_error(dlerror());
        auto entry = reinterpret_cast<Entry>(dlsym(so, "VSTPluginMain"));
        if (!entry) throw std::runtime_error("VSTPluginMain missing");
        fx = entry(callback);
        if (!fx || fx->magic != kEffectMagic || fx->numInputs != 2 || fx->numOutputs != 2 ||
            fx->numParams != 8 || !fx->processReplacing)
            throw std::runtime_error("V0.4 must be an eight-parameter stereo VST2");
        fx->dispatcher(fx, effOpen, 0, 0, nullptr, 0);
        fx->dispatcher(fx, effSetSampleRate, 0, 0, nullptr, float(kRate));
        fx->dispatcher(fx, effSetBlockSize, 0, kBlock, nullptr, 0);
        fx->dispatcher(fx, effMainsChanged, 0, 1, nullptr, 0);
    }
    ~Plugin() { if (fx) { fx->dispatcher(fx, effMainsChanged, 0, 0, nullptr, 0); fx->dispatcher(fx, effClose, 0, 0, nullptr, 0); } if (so) dlclose(so); }
    void set(int index, float plain, float max) { fx->setParameter(fx, index, plain / max); }
};
struct Render { std::vector<float> samples; float peak = 0, rms = 0; };
Render render(const char* path, int index = -1, float value = 0, float max = 1,
              int second = -1, float second_value = 0, float second_max = 1) {
    Plugin p(path);
    p.set(7, 100, 100);
    if (index >= 0) p.set(index, value, max);
    if (second >= 0) p.set(second, second_value, second_max);
    std::array<float, kBlock> il{}, ir{}, ol{}, orr{};
    std::uint32_t seed = 0xa5102026u;
    Render out; out.samples.reserve(kFrames * 2);
    double energy = 0;
    for (int base = 0; base < kFrames; base += kBlock) {
        for (int i = 0; i < kBlock; ++i) {
            seed = 1664525u * seed + 1013904223u;
            const float n = (float((seed >> 8) & 0xffffu) / 32768.0f - 1.0f) * 0.035f;
            const float t = float(base + i) / kRate;
            il[i] = 0.12f * std::sin(2.0f * 3.14159265358979323846f * 440.0f * t) + n;
            ir[i] = 0.10f * std::sin(2.0f * 3.14159265358979323846f * 660.0f * t) - n;
        }
        float* inputs[] = {il.data(), ir.data()}; float* outputs[] = {ol.data(), orr.data()};
        p.fx->processReplacing(p.fx, inputs, outputs, kBlock);
        for (int i = 0; i < kBlock; ++i) for (int c = 0; c < 2; ++c) {
            const float y = c ? orr[i] : ol[i];
            if (!std::isfinite(y)) throw std::runtime_error("nonfinite output");
            out.peak = std::max(out.peak, std::abs(y)); energy += double(y) * y; out.samples.push_back(y);
        }
    }
    out.rms = std::sqrt(energy / out.samples.size());
    return out;
}
double delta(const Render& a, const Render& b) {
    double energy = 0;
    for (std::size_t i = 0; i < a.samples.size(); ++i) { const double d = a.samples[i] - b.samples[i]; energy += d*d; }
    return std::sqrt(energy / a.samples.size());
}
}
int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("usage: hall_vst_audio_v04 PLUGIN.so");
    const auto baseline = render(argv[1]);
    if (!(baseline.rms > 1e-6) || baseline.peak >= 0.999f) throw std::runtime_error("baseline is silent or unsafe");
    struct Case { const char* label; int index; float value; float max; };
    const Case cases[] = {
        {"DECAY 40->80", 0, 80, 99}, {"DIFFUSION 78->79", 1, 79, 99},
        {"LFD +6->+7", 2, 106, 198}, {"HFD 31->50", 3, 50, 99},
        {"DETUNE RATE 26->50", 4, 50, 99}, {"DETUNE AMT 9->50", 5, 50, 99},
        {"PRE-DELAY 30->250ms", 6, 250, 500}, {"MIX 35->75%", 7, 75, 100}
    };
    bool failed = false;
    for (const auto& c : cases) {
        const auto changed = render(argv[1], c.index, c.value, c.max);
        const double difference = delta(baseline, changed);
        const bool pass = difference > 1e-6 && changed.peak < 0.999f;
        std::cout << c.label << " rms_delta=" << difference << " peak=" << changed.peak << " " << (pass ? "PASS" : "FAIL") << '\n';
        failed |= !pass;
    }
    const auto lfd_nondefault_decay = render(argv[1], 0, 20, 99, 2, 106, 198);
    const auto decay_only = render(argv[1], 0, 20, 99);
    const double joint = delta(lfd_nondefault_decay, decay_only);
    std::cout << "LFD at DECAY 20 rms_delta=" << joint << " " << (joint > 1e-6 ? "PASS" : "FAIL") << '\n';
    failed |= joint <= 1e-6;
    if (failed) throw std::runtime_error("a supported V0.4 control failed the native audio A/B check");
    std::cout << "HALL_VST_V04_AUDIO_PASS deterministic stereo stimulus; active native SDK VST2; finite unclipped output\n";
    return 0;
} catch (const std::exception& error) { std::cerr << "HALL_VST_V04_AUDIO_FAIL " << error.what() << '\n'; return 1; }

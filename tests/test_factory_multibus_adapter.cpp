#include "trollfx/stereo_insert_adapter.hpp"

#include <array>
#include <cstdio>
#include <cstdint>

namespace {
struct MockRuntime {
    std::array<std::uint8_t, 4> ports{};
    std::array<float, 8> last_input{};
    std::size_t bus_count = 0;

    bool processStereoBuses(const float* input, const std::uint8_t* serial_ports,
                            std::size_t count, float* output, std::size_t frames,
                            double) noexcept {
        bus_count = count;
        for (std::size_t b = 0; b < count; ++b) ports[b] = serial_ports[b];
        for (std::size_t i = 0; i < frames; ++i) {
            float left = 0.0f, right = 0.0f;
            for (std::size_t b = 0; b < count; ++b) {
                const auto l = input[i * count * 2 + b * 2];
                const auto r = input[i * count * 2 + b * 2 + 1];
                if (i == 0) { last_input[b * 2] = l; last_input[b * 2 + 1] = r; }
                left += l; right += r;
            }
            output[2 * i] = left;
            output[2 * i + 1] = right;
        }
        return true;
    }
};

int failures = 0;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (false)

void run_case(const bool* solos, const std::array<float, 6>& expected) {
    MockRuntime runtime;
    const std::uint8_t ports[] = {0, 2, 3};
    const float levels[] = {1.0f, 0.5f, 0.0f};
    const float left[] = {1.0f};
    const float right[] = {2.0f};
    const float* inputs[] = {left, right};
    float out_l[1]{}, out_r[1]{};
    float* outputs[] = {out_l, out_r};
    std::array<std::array<float, 64>, 2> delay{};
    std::size_t pos = 0;
    trollfx::es5510::process_stereo_insert_buses(runtime, true, 48000.0, 0, 100.0f,
        inputs, outputs, 1, ports, 3, levels, solos, delay, pos);
    CHECK(runtime.bus_count == 3);
    CHECK(runtime.ports[0] == 0 && runtime.ports[1] == 2 && runtime.ports[2] == 3);
    for (std::size_t i = 0; i < expected.size(); ++i)
        CHECK(runtime.last_input[i] == expected[i]);
}
}

int main() {
    const bool no_solo[] = {false, false, false};
    run_case(no_solo, {{1.0f, 2.0f, 0.5f, 1.0f, 0.0f, 0.0f}});
    const bool bus2_solo[] = {false, true, false};
    run_case(bus2_solo, {{0.0f, 0.0f, 0.5f, 1.0f, 0.0f, 0.0f}});
    if (failures) return 1;
    std::puts("Factory multi-bus input and solo checks passed");
    return 0;
}

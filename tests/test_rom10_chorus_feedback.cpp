#include "trollfx/rom10_chorus_feedback.hpp"

#include <array>
#include <cstdint>
#include <cstdio>

namespace {
int failures = 0;
#define CHECK(condition) do { \
    if (!(condition)) { \
        std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        ++failures; \
    } \
} while (false)
}

int main() {
    using trollfx::es5510::ParameterPoint;
    using trollfx::es5510::rom10::encode_chorus_feedback;

    for (std::int32_t value = -99; value <= 99; ++value) {
        for (const std::int32_t previous : {value == -99 ? -98 : value - 1,
                                            value == 99 ? 98 : value + 1}) {
            std::array<ParameterPoint::RegisterWrite, 1> write{};
            std::size_t count = 0;
            CHECK(encode_chorus_feedback(value, previous, write.data(), write.size(), count));
            CHECK(count == 1);
            CHECK(write[0].gpr == 0x86);
            CHECK(write[0].value24 <= 0x00ffffffu);
            CHECK((write[0].value24 & 0xffffu) == 0);
        }
    }

    std::array<ParameterPoint::RegisterWrite, 1> write{};
    std::size_t count = 0;
    CHECK(encode_chorus_feedback(1, 0, write.data(), write.size(), count));
    CHECK(write[0].value24 == 0x00010000u);
    CHECK(encode_chorus_feedback(1, 2, write.data(), write.size(), count));
    CHECK(write[0].value24 == 0x00020000u);
    CHECK(encode_chorus_feedback(9, 8, write.data(), write.size(), count));
    CHECK(write[0].value24 == 0x000c0000u);
    CHECK(encode_chorus_feedback(10, 9, write.data(), write.size(), count));
    CHECK(write[0].value24 == 0x000d0000u);
    CHECK(encode_chorus_feedback(-99, -98, write.data(), write.size(), count));
    CHECK(write[0].value24 == 0x00810000u);
    CHECK(encode_chorus_feedback(99, 98, write.data(), write.size(), count));
    CHECK(write[0].value24 == 0x007f0000u);

    CHECK(!encode_chorus_feedback(-100, 0, write.data(), write.size(), count));
    CHECK(!encode_chorus_feedback(100, 0, write.data(), write.size(), count));
    CHECK(!encode_chorus_feedback(0, -100, write.data(), write.size(), count));
    CHECK(!encode_chorus_feedback(0, 100, write.data(), write.size(), count));

    if (failures) return 1;
    std::puts("ROM-10 chorus feedback transition mapping checks passed");
    return 0;
}

#include "trollfx/rom10_ddl_feedback.hpp"

#include <array>
#include <cstdio>

using trollfx::es5510::rom10::DdlFeedbackCoefficientUpdate;
using trollfx::es5510::rom10::encode_ddl_feedback;

#define CHECK(condition) do { \
    if (!(condition)) { \
        std::fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (false)

int main() {
    std::array<DdlFeedbackCoefficientUpdate, 2> writes{};
    for (const auto& sample : std::array<std::array<unsigned, 3>, 5>{{
             {{0, 0x000000, 0x7fffff}},
             {{25, 0x190000, 0x66ffff}},
             {{50, 0x320000, 0x4dffff}},
             {{75, 0x4b0000, 0x34ffff}},
             {{99, 0x630000, 0x1cffff}}}}) {
        CHECK(encode_ddl_feedback(static_cast<std::int32_t>(sample[0]), writes));
        CHECK(writes[0].operation_index == 0x60 && writes[0].value24 == sample[1]);
        CHECK(writes[1].operation_index == 0x00 && writes[1].value24 == sample[2]);
    }
    CHECK(!encode_ddl_feedback(-1, writes));
    CHECK(!encode_ddl_feedback(100, writes));
    CHECK(encode_ddl_feedback(26, writes));
    CHECK(writes[0].operation_index == 0x60 && writes[0].value24 == 0x1a0000);
    CHECK(writes[1].operation_index == 0x00 && writes[1].value24 == 0x65ffff);
}

#undef CHECK

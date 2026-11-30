#include "trollfx/rom10_ddl_feedback.hpp"

#include <array>
#include <cassert>

using trollfx::es5510::ParameterPoint;
using trollfx::es5510::rom10::encode_ddl_feedback;

int main() {
    std::array<ParameterPoint::RegisterWrite, 2> writes{};
    for (const auto& sample : std::array<std::array<unsigned, 3>, 5>{{
             {{0, 0x000000, 0x7fffff}},
             {{25, 0x190000, 0x66ffff}},
             {{50, 0x320000, 0x4dffff}},
             {{75, 0x4b0000, 0x34ffff}},
             {{99, 0x630000, 0x1cffff}}}}) {
        assert(encode_ddl_feedback(static_cast<std::int32_t>(sample[0]), 0x21, 0x22, writes));
        assert(writes[0].gpr == 0x21 && writes[0].value24 == sample[1]);
        assert(writes[1].gpr == 0x22 && writes[1].value24 == sample[2]);
    }
    assert(!encode_ddl_feedback(-1, 0x21, 0x22, writes));
    assert(!encode_ddl_feedback(100, 0x21, 0x22, writes));
    assert(encode_ddl_feedback(26, 0x22, 0x21, writes));
    assert(writes[0].gpr == 0x22 && writes[0].value24 == 0x1a0000);
    assert(writes[1].gpr == 0x21 && writes[1].value24 == 0x65ffff);
}

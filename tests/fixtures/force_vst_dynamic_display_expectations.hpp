#pragma once

// Literal display expectations independently captured from the real plugin
// formatter for ROOM's fixed dynamic edit bank. Keep these separate from the
// production formatValue() code so tests fail if presentation changes.
namespace trollfx::test {

struct DynamicDisplayExpectation {
    int vst_parameter_index;
    int canonical_parameter_index;
    const char* parameter_id;
    const char* lower;
    const char* upper;
};

inline constexpr DynamicDisplayExpectation kRoomDynamicDisplayExpectations[] = {
    {46, 33, "decay_time", "DECAY TIME 64/65:64", "DECAY TIME 64/65:65"},
    {47, 34, "diffusion", "DIFFUSION 50/51:50", "DIFFUSION 50/51:51"},
    {48, 35, "hi_freq_damping", "HI FREQ DAMPING 9/10:9", "HI FREQ DAMPING 9/10:10"},
};

inline constexpr DynamicDisplayExpectation kRom02DynamicDisplayExpectations[] = {
    {46, 31, "reverb_mix_bus1", "REVERB MIX BUS1 25/26:25", "REVERB MIX BUS1 25/26:26"},
    {47, 32, "reverb_mix_bus2", "REVERB MIX BUS2 25/26:25", "REVERB MIX BUS2 25/26:26"},
};

} // namespace trollfx::test

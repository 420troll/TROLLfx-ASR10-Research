#include "trollfx/portable_parameter_state.hpp"

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <vector>

// Always evaluate test expressions, including in Release/NDEBUG builds.
#define CHECK(expression) do { \
    if (!(expression)) { \
        std::fprintf(stderr, "CHECK failed at line %d: %s\n", __LINE__, #expression); \
        return EXIT_FAILURE; \
    } \
} while (false)

int main() {
    using namespace trollfx::es5510;
    PortableEffectState source;
    source.factory_slot = 3;
    source.variation = 1;
    source.program_sha256 = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    source.parameters = {{"decay_time", 64.0}, {"mix", 42.5}, {"low_freq_decay", -31.0}};

    std::vector<std::uint8_t> encoded;
    CHECK(serialize_portable_effect_state(source, encoded));
    std::vector<std::uint8_t> second;
    CHECK(serialize_portable_effect_state(source, second));
    CHECK(encoded == second); // deterministic host-state chunk

    PortableEffectState restored;
    CHECK(deserialize_portable_effect_state(encoded.data(), encoded.size(), restored));
    CHECK(restored.factory_slot == source.factory_slot);
    CHECK(restored.variation == source.variation);
    CHECK(restored.program_sha256 == source.program_sha256);
    CHECK(restored.parameters.size() == source.parameters.size());
    for (std::size_t i = 0; i < source.parameters.size(); ++i) {
        CHECK(restored.parameters[i].id == source.parameters[i].id);
        CHECK(restored.parameters[i].value == source.parameters[i].value);
    }

    auto trailing = encoded;
    trailing.push_back(0);
    CHECK(!deserialize_portable_effect_state(trailing.data(), trailing.size(), restored));
    auto malformed = encoded;
    CHECK(malformed.size() > 46);
    malformed[46] = 0; // empty first stable ID
    CHECK(!deserialize_portable_effect_state(malformed.data(), malformed.size(), restored));
    source.parameters.push_back(source.parameters.front());
    CHECK(!serialize_portable_effect_state(source, second)); // duplicate IDs are rejected
}

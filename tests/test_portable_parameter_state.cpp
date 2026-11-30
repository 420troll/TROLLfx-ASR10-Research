#include "trollfx/portable_parameter_state.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <vector>

int main() {
    using namespace trollfx::es5510;
    PortableEffectState source;
    source.factory_slot = 3;
    source.variation = 1;
    source.program_sha256 = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
    source.parameters = {{"decay_time", 64.0}, {"mix", 42.5}, {"low_freq_decay", -31.0}};

    std::vector<std::uint8_t> encoded;
    assert(serialize_portable_effect_state(source, encoded));
    std::vector<std::uint8_t> second;
    assert(serialize_portable_effect_state(source, second));
    assert(encoded == second); // deterministic host-state chunk

    PortableEffectState restored;
    assert(deserialize_portable_effect_state(encoded.data(), encoded.size(), restored));
    assert(restored.factory_slot == source.factory_slot);
    assert(restored.variation == source.variation);
    assert(restored.program_sha256 == source.program_sha256);
    assert(restored.parameters.size() == source.parameters.size());
    for (std::size_t i = 0; i < source.parameters.size(); ++i) {
        assert(restored.parameters[i].id == source.parameters[i].id);
        assert(restored.parameters[i].value == source.parameters[i].value);
    }

    auto trailing = encoded;
    trailing.push_back(0);
    assert(!deserialize_portable_effect_state(trailing.data(), trailing.size(), restored));
    auto malformed = encoded;
    malformed[46] = 0; // empty first stable ID
    assert(!deserialize_portable_effect_state(malformed.data(), malformed.size(), restored));
    source.parameters.push_back(source.parameters.front());
    assert(!serialize_portable_effect_state(source, second)); // duplicate IDs are rejected
}

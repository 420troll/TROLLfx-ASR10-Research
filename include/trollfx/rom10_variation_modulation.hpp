// ROM-10 factory variation defaults: OS 3.53 live editor inventory V04,
// slot 10, blob 18b2ac5a8273c028dc467ad3b180af0e1c7f1b83.
// Performance modulation is deliberately delegated to host automation.
// The internal ES5510 chorus and reverb modulation are unaffected.
#pragma once
#include <array>
#include <cstddef>
namespace trollfx::es5510::rom10 {
inline constexpr std::array<const char*,4> kVariationNames{{
    "1 Warm Chorus","2 Fat Chorus","3 Wide Police","4 Wheel-Delay"
}};
// Parameter order matches desktop kMappings. Host sends, solos, mix and
// bypass are global and deliberately not part of these edit buffers.
inline constexpr std::array<std::array<int,15>,4> kVariationDefaults{{
    {{1,36,12,10,28,25,25,25,50,100,200,0,24,5,25}},
    {{1,36,12,24,28,25,25,25,99,100,200,0,24,5,25}},
    {{1,36,12,1,62,25,25,25,50,100,200,50,24,5,25}},
    {{1,36,12,30,4,25,25,25,99,100,200,0,24,5,0}}
}};
// Reusable fixed-size edit buffers: no heap allocation or DSP duplication.
template<class Rows> class VariationBuffers {
public:
    explicit constexpr VariationBuffers(const Rows& defaults) noexcept : rows_(defaults) {}
    constexpr std::size_t active() const noexcept { return active_; }
    constexpr const auto& row(std::size_t v) const noexcept { return rows_[v]; }
    constexpr const auto& current() const noexcept { return rows_[active_]; }
    constexpr bool select(std::size_t v) noexcept {
        if(v>=rows_.size()) return false;
        active_=v; return true;
    }
    constexpr bool edit(std::size_t i,int value) noexcept {
        if(i>=rows_[active_].size()) return false;
        rows_[active_][i]=value; return true;
    }
    constexpr bool restore(const Rows& rows,std::size_t v) noexcept {
        if(v>=rows.size()) return false;
        rows_=rows; active_=v; return true;
    }
private:
    Rows rows_;
    std::size_t active_=0;
};
using Rom10VariationBuffers = VariationBuffers<std::array<std::array<int,15>,4>>;
}

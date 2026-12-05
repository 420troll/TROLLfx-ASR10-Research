// Original CPU callback arithmetic, isolated from production runtime until
// raw control bindings and startup ownership are established.
// Evidence: 8a22fdb7d4c9e90ba1922935bad4ebe173508c5f.
#pragma once
#include <array>
#include <cstdint>
#include <algorithm>

namespace trollfx::es5510::cpu_background {
struct Write { std::uint8_t gpr; std::uint32_t value24; };
constexpr std::uint32_t word24(std::int64_t x) noexcept {
    return static_cast<std::uint32_t>(x) & 0xffffffu;
}
// Portable arithmetic right shift (floor), without implementation-defined
// negative signed shifts or signed overflow.
constexpr std::int32_t asr(std::int64_t x, unsigned bits) noexcept {
    const std::int64_t divisor = std::int64_t{1} << bits;
    const auto q = x / divisor;
    return static_cast<std::int32_t>(q - ((x < 0 && x % divisor != 0) ? 1 : 0));
}
constexpr std::int32_t clamp32(std::int32_t x, std::int32_t lo,
                               std::int32_t hi) noexcept {
    return x < lo ? lo : x > hi ? hi : x;
}
constexpr std::int32_t signed_byte(std::uint8_t x) noexcept {
    return x < 128 ? x : static_cast<int>(x) - 256;
}
constexpr std::int32_t feedback_target(std::int16_t k, std::uint8_t scale,
                                      std::uint8_t base) noexcept {
    return clamp32(asr(2LL * k * signed_byte(scale), 16) + signed_byte(base), -128, 127);
}
struct Slew {
    std::int32_t current = 0; // initialize from actual retained CPU state
    constexpr bool tick(std::int32_t target) noexcept {
        target = clamp32(target,-128,127);
        if (current == target) return false;
        current += current < target ? 1 : -1;
        return true;
    }
    constexpr Write feedback() const noexcept { return {0x86,word24(current * 65536LL)}; }
    constexpr Write compressor() const noexcept { return {0x86,word24(current * 8192LL)}; }
};
struct Rotor {
    std::int32_t state = 0x0104; // captured lower bound, not a universal initial state
    // Raw speed bounds are high bytes of original stacked words.
    // Their low bytes are not universally established: callers must provide
    // observed complete words, never infer a constant low byte.
    constexpr bool tick_bounded(std::uint16_t target_word, std::uint8_t inertia_byte,
                                std::uint16_t bound_a, std::uint16_t bound_b) noexcept {
        const auto lo = std::min(bound_a, bound_b);
        const auto hi = std::max(bound_a, bound_b);
        if (hi > 0x7fffu) return false; // outside recovered signed-positive state domain
        const auto step = (0xa0u - static_cast<unsigned>(inertia_byte)) & 255u;
        state = clamp32(state + (target_word >= 0x4000 ? static_cast<int>(step) :
                                 -static_cast<int>(step)), lo, hi);
        return true;
    }
    constexpr void tick(std::uint16_t target_word, std::uint8_t inertia_byte) noexcept {
        (void)tick_bounded(target_word, inertia_byte, 0x0104, 0x6000);
    }
    constexpr std::array<Write,5> coefficients() const noexcept {
        return {{{0x6c,word24(asr(2LL * 0x3cf0 * state,16) + 0x310)},
                 {0x6a,word24(asr(3276LL * state,7) + 0x599998)},
                 {0x69,word24(asr(-3276LL * state,7) + 0x26665d)},
                 {0x03,word24(asr(-1638LL * state,7) + 0x399999)},
                 {0x96,word24(asr(-16LL * state,7) + 0x1900)}}};
    }
};
// ROM12 observed recurrence. Accept a decoded target; nonzero source
// modulation target construction is not enabled by this helper.
constexpr std::int32_t quarter_step(std::int32_t current, std::int32_t target) noexcept {
    return asr(clamp32(target,0,0x7fffff) + 3LL * current,2);
}
constexpr Write rom13_mix(std::uint8_t raw) noexcept {
    return {0x91,word24(static_cast<std::int64_t>(raw)*65536)};
}
// ROM11/12/13 instruction-derived operand arithmetic, aa204790.
// A zero selector offset means no callback calculation. Callers must supply
// captured live operands; no host modulation bindings are inferred here.
constexpr std::uint8_t source_offset(unsigned slot,unsigned selector) noexcept {
    constexpr std::uint8_t offsets[]{0x0a,0x08,0x16,0x10,0x0e,0x1a,0x18,0x1c,0x14,0x1e,0x0c,0};
    if(selector>=12 || (slot!=11 && slot!=12 && slot!=13)) return 0;
    return slot==13 && selector==9 ? 0x14 : offsets[selector];
}
constexpr std::int32_t rom11_target(std::int16_t source,std::uint8_t scale,
                                    std::uint8_t base) noexcept {
    return feedback_target(source,scale,base);
}
// VAR1 and captured relocated VAR3 use signed MULS.W and base addition.
// VAR3 neutral vector confirmed b9d817d; nonzero modulation bindings remain unverified.
constexpr std::int32_t rom12_target(std::int16_t source,std::uint8_t scale,
                                    std::uint8_t base) noexcept {
    return clamp32(static_cast<std::int32_t>(2LL*source*signed_byte(scale)
                    +65536LL*base),0,0x7fffff);
}
// ROM12 factory operand anchors, original OS 5ed65b208e60fa594c3c50219e688fe0c002234d.
// Source is signed MULS.W; source values are snapshots, never a fixed modulation input.
struct Rom12FactoryOperand {
    std::uint8_t selector, scale, base;
    std::int16_t captured_source;
};
inline constexpr std::array<Rom12FactoryOperand,4> rom12_factory_operands{{
    {0x00,0x00,0x17,0}, {0x00,0x00,0x12,0},
    {0x05,0x20,0x03,0}, {0x03,0x40,0x06,0x1200}
}};
constexpr std::int32_t rom12_captured_target(unsigned variation) noexcept {
    if(variation<1 || variation>4)return -1;
    const auto& p=rom12_factory_operands[variation-1];
    return rom12_target(p.captured_source,p.scale,p.base);
}
static_assert(rom12_captured_target(1)==0x170000);
static_assert(rom12_captured_target(2)==0x120000);
static_assert(rom12_captured_target(3)==0x030000);
static_assert(rom12_captured_target(4)==0x0f0000);
static_assert(rom12_target(0,0x40,0x06)==0x060000); // neutral, not captured pedal position
constexpr std::int32_t rom13_target(std::int16_t source,std::uint8_t scale,
                                    std::uint8_t base,std::uint8_t floor) noexcept {
    return std::max(feedback_target(source,scale,base),-static_cast<int>(floor));
}
struct Rom12Smoothing {
    std::int32_t current=0;
    constexpr bool update(std::int32_t target,Write& out) noexcept {
        target=clamp32(target,0,0x7fffff);
        if(target==current)return false;
        current=quarter_step(current,target);
        out={0x85,word24(current)};
        return true; // original compares target before recurrence, even at a rounded fixed point
    }
};
constexpr bool verify_rom11_13_operands() noexcept {
    if(source_offset(11,9)!=0x1e || source_offset(13,9)!=0x14 ||
       source_offset(12,11)!=0 || source_offset(12,12)!=0)return false;
    if(rom11_target(-1,1,0)!=-1 || rom11_target(-32768,128,127)!=127)return false;
    if(rom12_target(32767,127,255)!=0x7fffff ||
       rom12_target(-32768,127,1)!=0 || rom12_target(-10241,0x20,0x03)!=0 || rom12_target(0,0,23)!=0x170000)return false;
    if(rom13_target(0,0,128,24)!=-24 || rom13_target(0,0,35,24)!=35)return false;
    Rom12Smoothing s{};
    Write w{};
    if(!s.update(0x7fffff,w)||w.gpr!=0x85||w.value24!=0x1fffff)return false;
    if(!s.update(0x7fffff,w)||w.value24!=0x37ffff)return false;
    s.current=0x7fffff;
    if(!s.update(0,w)||w.value24!=0x5fffff)return false;
    s.current=0x16fffd;
    if(!s.update(0x170000,w)||w.value24!=0x16fffd)return false;
    return !s.update(0x16fffd,w);
}
static_assert(verify_rom11_13_operands(),"Original ROM11/12/13 operand arithmetic");
// Nominal cadence only: 357 frames at 29761.895 Hz, not cycle-exact OS
// scheduling. Use only after captured startup writes hand over ownership.
struct NominalClock {
    std::uint64_t next_frame = 0;
    static constexpr std::uint64_t interval = 357;
    constexpr void reset(std::uint64_t first_frame) noexcept { next_frame = first_frame; }
    constexpr bool due(std::uint64_t frame) noexcept {
        if(frame != next_frame) return false;
        next_frame += interval;
        return true;
    }
};

// A runtime-owned neutral-source feedback callback. Adopt the actual last
// coefficient only after the captured startup schedule has completed.
// Display-to-base conversion remains with the effect's existing encoder.
struct FeedbackCallback {
    Slew slew{};
    NominalClock clock{};
    std::int32_t target=0;
    bool active=false;
    constexpr void reset() noexcept { *this=FeedbackCallback{}; }
    constexpr bool adopt(std::uint32_t coefficient,std::uint64_t first_frame) noexcept {
        if(coefficient>0xffffffu||(coefficient&0xffffu)!=0)return false;
        slew.current=signed_byte(static_cast<std::uint8_t>(coefficient>>16));
        target=slew.current;clock.reset(first_frame);active=true;return true;
    }
    constexpr void set_target(std::uint32_t coefficient) noexcept {
        target=signed_byte(static_cast<std::uint8_t>(coefficient>>16));
    }
    constexpr bool tick(std::uint64_t frame,Write& out) noexcept {
        if(!active||!clock.due(frame)||!slew.tick(target))return false;
        out=slew.feedback();return true;
    }
};
// Raw-operand rotor callback for the recovered fixed-bound ROM09 path.
// Not a mapping from displayed Fast/Slow/Inertia to CPU operands.
// A caller must supply an exact five-word state and known raw inertia.
struct RotorCallback {
    Rotor rotor{};
    NominalClock clock{};
    std::uint16_t target_word=0;
    std::uint8_t inertia_byte=0;
    bool active=false;
    constexpr void reset() noexcept { *this=RotorCallback{}; }
    static constexpr bool recover_state(const std::array<std::uint32_t,5>& words,
                                        std::int32_t& state) noexcept {
        // GPR6A is strictly increasing throughout the captured bounds.
        // Invert by integer binary search, then require all five words exact.
        int lo=0x0104,hi=0x6000;
        while(lo<=hi){
            const int mid=lo+(hi-lo)/2;
            const auto c=Rotor{mid}.coefficients();
            if(c[1].value24<words[1])lo=mid+1;
            else if(c[1].value24>words[1])hi=mid-1;
            else {
                for(unsigned i=0;i<5;++i)if(c[i].value24!=words[i])return false;
                state=mid;return true;
            }
        }
        return false;
    }
    constexpr bool adopt(const std::array<std::uint32_t,5>& words,
                         std::uint16_t target,std::uint8_t inertia,
                         std::uint64_t first_frame) noexcept {
        reset();
        std::int32_t recovered=0;
        if(!recover_state(words,recovered))return false;
        rotor.state=recovered;target_word=target;inertia_byte=inertia;
        clock.reset(first_frame);active=true;return true;
    }
    constexpr bool tick(std::uint64_t frame,std::array<Write,5>& out) noexcept {
        if(!active||!clock.due(frame))return false;
        rotor.tick(target_word,inertia_byte);
        out=rotor.coefficients();
        return true; // original callback emits even unchanged groups
    }
};
constexpr bool verify_rotor_vectors() noexcept {
    const auto a=Rotor{0x0104}.coefficients();
    const auto b=Rotor{0x0204}.coefficients();
    constexpr std::uint32_t av[]={0x00038b,0x59b396,0x264c5e,0x398c99,0x0018df};
    constexpr std::uint32_t bv[]={0x000405,0x59cd2e,0x2632c6,0x397fcd,0x0018bf};
    for(unsigned i=0;i<5;++i) if(a[i].value24!=av[i]||b[i].value24!=bv[i]) return false;
    return true;
}
constexpr bool verify_rotor_bound_operands() noexcept {
    Rotor r{0x0704};
    if (!r.tick_bounded(0x4000, 64, 0x6000, 0x0704) || r.state != 0x0764) return false;
    if (!r.tick_bounded(0, 64, 0x0704, 0x6000) || r.state != 0x0704) return false;
    if (!r.tick_bounded(0, 64, 0x0704, 0x6000) || r.state != 0x0704) return false;
    r.state = 0x5ff0;
    if (!r.tick_bounded(0x4000, 50, 0x0104, 0x6000) || r.state != 0x6000) return false;
    if (r.tick_bounded(0, 50, 0x0104, 0x8000) || r.state != 0x6000) return false;
    return true;
}
static_assert(verify_rotor_bound_operands(),"Rotor explicit bound operands");
static_assert(verify_rotor_vectors(),"Original rotor vectors");
static_assert(feedback_target(0,0,0x40)==64,"Original feedback base");
// Original relocated VAR3 trace b9d817d: 38fff7 is the weighted sum, not target.
static_assert(rom12_target(0,0x20,3)==0x030000,"ROM12 VAR3 neutral target");
static_assert(quarter_step(0x11fffd,0x030000)==0x0e3ffd,"ROM12 VAR3 earlier retained state");
static_assert(quarter_step(0x030111,0x030000)==0x0300cc,"ROM12 VAR3 later retained state");
static_assert(quarter_step(0,0x170000)==0x5c000,"Original ROM12 first update");
static_assert(quarter_step(0x16fffd,0x170000)==0x16fffd,"Original ROM12 fixed point");
static_assert(rom13_mix(0x40).value24==0x400000,"Original ROM13 output");
} // namespace trollfx::es5510::cpu_background

// Original 128-entry display lookup confirmed byte-for-byte at FFF825A9.
// ROM37 unsigned panel edit duplicate skipping verified dynamically at b58e021.
// Host absolute assignments and signed-domain editing remain separate policies.
// Source: modulation-differential-2026-12-02-sweeps.jsonl, ca85a2b.
// Independent reverb cross-check: CHATGPT_REVERB_RAW_DISPLAY_AUDIT.json, 4e091916.
#pragma once
#include <array>
#include <cstdint>

namespace trollfx::es5510::original_parameter {
inline constexpr std::array<std::uint8_t,128> kDisplay{{
    0, 1, 1, 2, 3, 4, 4, 5, 6, 7, 8, 8, 9, 10, 11, 12,
    12, 13, 14, 15, 15, 16, 17, 18, 19, 19, 20, 21, 22, 22, 23, 24,
    25, 26, 26, 27, 28, 29, 29, 30, 31, 32, 33, 33, 34, 35, 36, 36,
    37, 38, 39, 40, 40, 41, 42, 43, 44, 44, 45, 46, 47, 47, 48, 49,
    50, 51, 51, 52, 53, 54, 54, 55, 56, 57, 58, 58, 59, 60, 61, 62,
    62, 63, 64, 65, 65, 66, 67, 68, 69, 69, 70, 71, 72, 72, 73, 74,
    75, 76, 76, 77, 78, 79, 79, 80, 81, 82, 83, 83, 84, 85, 86, 86,
    87, 88, 89, 90, 90, 91, 92, 93, 94, 94, 95, 96, 97, 97, 98, 99,
}};

constexpr bool valid_raw(int q, bool bipolar) noexcept {
    return q >= (bipolar ? -127 : 0) && q <= 127;
}
constexpr bool valid_display(int d, bool bipolar) noexcept {
    return d >= (bipolar ? -99 : 0) && d <= 99;
}
// Domain intentionally excludes -128 until original behavior is established.
constexpr int display(int q) noexcept {
    if(q < -127 || q > 127) return 0;
    return q < 0 ? -int(kDisplay[unsigned(-q)]) : int(kDisplay[unsigned(q)]);
}
struct RawInterval {
    int lo, hi;
    constexpr bool contains(int q) const noexcept { return q >= lo && q <= hi; }
    constexpr bool valid() const noexcept { return lo <= hi; }
};
constexpr RawInterval raw_interval(int d, bool bipolar=false) noexcept {
    if(!valid_display(d,bipolar)) return {1,0};
    // The forward table is monotonic; binary search avoids a per-edit scan.
    const int magnitude=d<0?-d:d;
    int lo=0,hi=128;
    while(lo<hi) {
        const int mid=(lo+hi)/2;
        if(kDisplay[unsigned(mid)]<magnitude) lo=mid+1; else hi=mid;
    }
    const int first=lo;
    hi=128;
    while(lo<hi) {
        const int mid=(lo+hi)/2;
        if(kDisplay[unsigned(mid)]<=magnitude) lo=mid+1; else hi=mid;
    }
    return d<0?RawInterval{1-lo,-first}:RawInterval{first,lo-1};
}
// Host automation policy (NOT claimed original firmware behavior):
// Preserve the current raw alias if compatible; otherwise choose the closest
// valid raw value. No unintentional raw change on repeated host assignments.
constexpr int assign_display(int current,int target,bool bipolar=false) noexcept {
    if(!valid_raw(current,bipolar)) return current;
    const auto r=raw_interval(target,bipolar);
    if(!r.valid()) return current;
    return current < r.lo ? r.lo : current > r.hi ? r.hi : current;
}
// Panel step: the unsigned ROM37 path compares adjacent display bytes and
// pre-adjusts by one raw count if equal, then applies the outer +/-1 edit.
// Evidence: b58e021, FFF8AEBC..FFF8AECA, DB8E/DBBA; maximum plateau length two.
// The loop is equivalent for the full unsigned table with bounded endpoints.
// Signed-domain and other descriptor families still require execution evidence.
constexpr int step_display(int current,int direction,bool bipolar=false) noexcept {
    if(!valid_raw(current,bipolar) || direction==0) return current;
    const int sign=direction>0?1:-1, initial=display(current);
    int q=current;
    while(valid_raw(q+sign,bipolar)) {
        q+=sign;
        if(display(q)!=initial) break;
    }
    return q;
}
constexpr std::uint32_t shifted_byte(int q) noexcept {
    return (static_cast<std::uint32_t>(q)&255u)<<16;
}
constexpr std::uint32_t repeated_byte(int q) noexcept {
    return (static_cast<std::uint32_t>(q)&255u)*0x010101u;
}
constexpr bool check_domain() noexcept {
    for(int q=-127;q<=127;++q) {
        const int d=display(q);
        if(!raw_interval(d,true).contains(q)) return false;
        if(assign_display(q,d,true)!=q) return false;
        if(q<127 && display(q+1)<d) return false;
    }
    for(int d=-99;d<=99;++d)
        if(!raw_interval(d,true).valid()) return false;
    return true;
}
static_assert(check_domain(),"Original display table must round-trip all legal raw values");
static_assert(display(101)==79 && display(102)==79 && display(103)==80);
static_assert(step_display(101,1)==103 && step_display(103,-1)==102);
static_assert(step_display(102,-1)==100);
static_assert(step_display(0,-1)==0 && step_display(127,1)==127);
static_assert(repeated_byte(-1)==0xffffffu && repeated_byte(-127)==0x818181u);
} // namespace trollfx::es5510::original_parameter

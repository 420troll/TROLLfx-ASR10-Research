// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <atomic>
#include <memory>
namespace trollfx::es5510::fx_unit {
// Single control producer, single audio consumer. Destruction requires
// both threads stopped. A staged object becomes the active object only on
// the audio thread. A retired object is destroyed only by collect() on
// the control thread. At most two objects are owned.
template<class T> class SwitchMailbox final {
public:
    bool can_stage() const noexcept {
        return phase_.load(std::memory_order_acquire)==Idle;
    }
    bool stage(std::unique_ptr<T>&& next) noexcept {
        if(!next||!can_stage())return false;
        staged_=std::move(next);
        phase_.store(Ready,std::memory_order_release);
        return true;
    }
    bool ready() const noexcept {
        return phase_.load(std::memory_order_acquire)==Ready;
    }
    // Audio thread only; no allocation, deletion or blocking.
    bool activate() noexcept {
        if(!ready())return false;
        active_.swap(staged_);
        phase_.store(Retired,std::memory_order_release);
        return true;
    }
    T* active() noexcept {return active_.get();} // audio thread only
    bool collect() noexcept {
        if(phase_.load(std::memory_order_acquire)!=Retired)return false;
        staged_.reset();
        phase_.store(Idle,std::memory_order_release);
        return true;
    }
private:
    enum : unsigned {Idle,Ready,Retired};
    static_assert(std::atomic<unsigned>::is_always_lock_free);
    std::atomic<unsigned> phase_{Idle};
    std::unique_ptr<T> active_,staged_;
};
}

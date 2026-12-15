#pragma once
#include <chrono>
#include <cstdint>
#include <limits>
#include <optional>

namespace seneschal {
// Game-thread barrier only. Audio backend must attest actual playback drain,
// not merely synthesis completion or submission to an audio queue.
class NarrationGate {
public:
    using Clock=std::chrono::steady_clock;
    enum class State { idle, speaking, ready, blocked };
private:
    State state_=State::idle;
    std::uint64_t serial_=0;
    Clock::time_point deadline_{};
public:
    State state() const { return state_; }
    std::optional<std::uint64_t> begin(Clock::time_point now,std::chrono::milliseconds budget) {
        if(state_!=State::idle || budget.count()<=0 || budget>std::chrono::minutes(2) || serial_==std::numeric_limits<std::uint64_t>::max()) return {};
        deadline_=now+budget; state_=State::speaking; return ++serial_;
    }
    void tick(Clock::time_point now) {
        if((state_==State::speaking || state_==State::ready) && now>=deadline_) state_=State::blocked;
    }
    bool complete(std::uint64_t id,bool playback_drained,bool successful,Clock::time_point now) {
        tick(now);
        if(state_!=State::speaking || id!=serial_ || !playback_drained) return false;
        state_=successful?State::ready:State::blocked; return successful;
    }
    // Consume exactly once, immediately before trusted fresh-state validation.
    bool consume(std::uint64_t id,Clock::time_point now) {
        tick(now);
        if(state_!=State::ready || id!=serial_) return false;
        state_=State::idle; return true;
    }
    // Pause/takeover or changed observation invalidates the spoken proposal.
    // No automatic recovery or fallback to silent execution.
    void cancel() { state_=State::blocked; }
    bool reset(bool operator_approved,bool audio_drained) {
        if(state_!=State::blocked || !operator_approved || !audio_drained) return false;
        state_=State::idle; return true;
    }
};
} // namespace seneschal

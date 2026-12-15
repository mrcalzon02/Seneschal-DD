#pragma once
#include <cstdint>
#include <optional>

namespace seneschal {
// All calls are serialized on the game thread. No OS input is emitted here.
enum class Owner { paused, ai, human };
enum class Outcome { verified, uncertain };
struct Ticket {
    std::uint64_t epoch, revision;
};
class Control {
    Owner owner_ = Owner::paused;
    Owner requested_ = Owner::paused;
    std::uint64_t epoch_ = 0, revision_ = 0, next_id_ = 0;
    std::optional<std::uint64_t> flight_;
    bool uncertain_ = false, ready_ = false;
public:
    Owner owner() const { return owner_; }
    Owner requested() const { return requested_; }
    bool in_flight() const { return flight_.has_value(); }
    bool uncertain() const { return uncertain_; }
    bool human_input() const { return owner_ == Owner::human && !flight_; }
    // Called only after a fresh, authorized, stable observation.
    bool observe(std::uint64_t revision) {
        if (flight_ || revision < revision_) return false;
        if (!ready_ || revision != revision_) ++epoch_;
        revision_ = revision;
        ready_ = true;
        return true;
    }
    bool play() {
        if (owner_ != Owner::paused || flight_ || uncertain_ || !ready_) return false;
        ++epoch_; owner_ = requested_ = Owner::ai; return true;
    }
    void request(Owner target) {
        if (target == Owner::ai || (owner_ == Owner::human && target == Owner::paused)) return;
        ++epoch_; requested_ = target;
        if (!flight_) owner_ = target;
    }
    void invalidate() { ++epoch_; } // guidance changed: discard outstanding proposals
    std::optional<Ticket> propose() const {
        if (owner_ != Owner::ai || requested_ != Owner::ai || flight_ || uncertain_ || !ready_) return {};
        return Ticket{epoch_, revision_};
    }
    std::optional<std::uint64_t> dispatch(Ticket t) {
        auto current = propose();
        if (!current || t.epoch != current->epoch || t.revision != current->revision) return {};
        ++epoch_; flight_ = ++next_id_; return flight_;
    }
    // Adapter must drain/cancel synthesized input and establish the real outcome
    // before settling. Unknown outcome never grants further AI input.
    bool settle(std::uint64_t id, Outcome result, std::uint64_t revision) {
        if (!flight_ || *flight_ != id) return false;
        if (result == Outcome::verified && revision <= revision_) return false;
        flight_.reset(); ++epoch_;
        if (result == Outcome::uncertain) {
            uncertain_ = true; ready_ = false;
            if (requested_ == Owner::ai) requested_ = Owner::paused;
        } else { revision_ = revision; }
        owner_ = requested_; return true;
    }
    bool reconcile(std::uint64_t revision) {
        if (!human_input() || !uncertain_ || !observe(revision)) return false;
        uncertain_ = false; ++epoch_; return true;
    }
    bool handback(std::uint64_t revision) {
        if (!human_input() || uncertain_ || !observe(revision)) return false;
        ++epoch_; owner_ = requested_ = Owner::paused; return true;
    }
};
} // namespace seneschal

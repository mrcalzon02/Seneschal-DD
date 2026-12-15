#pragma once
#include "control.hpp"
#include <algorithm>
#include <vector>

namespace seneschal {
// Portable contract only. The trusted game adapter supplies player-visible
// observations and confirmed receipts; the model supplies a capability ID.
enum class Scene { unknown, combat, dungeon, loot, hamlet };
enum class Kind { combat_skill, move_room, collect_loot };
struct Action {
    std::uint64_t id, actor, target;
    Kind kind;
    unsigned slot;
    bool operator==(const Action& a) const {
        return id == a.id && actor == a.actor && target == a.target && kind == a.kind && slot == a.slot;
    }
};
struct Snapshot {
    std::uint64_t session, revision, turn, room;
    Scene scene;
    bool stable;
    std::vector<Action> legal;
    bool operator==(const Snapshot& s) const {
        return session == s.session && revision == s.revision && turn == s.turn && room == s.room && scene == s.scene && stable == s.stable && legal == s.legal;
    }
};
struct Proposal { std::uint64_t session; Ticket ticket; };
struct Command { std::uint64_t id, session; Ticket ticket; Action action; };
struct Receipt {
    std::uint64_t id, session;
    Action action;
    bool drained, confirmed; // trusted game event, not a model assertion
    Snapshot after;
};
class BridgeGate {
    Control control_;
    const std::uint64_t session_;
    std::optional<Snapshot> last_;
    std::optional<Command> pending_;
    bool fresh_ = false;
    bool valid(const Snapshot& s) const {
        if (!session_ || s.session != session_ || !s.stable || s.scene == Scene::unknown || s.legal.size() > 256) return false;
        if (last_ && (s.revision < last_->revision || (s.revision == last_->revision && !(s == *last_)))) return false;
        for (std::size_t i=0;i<s.legal.size();++i) {
            const auto& a=s.legal[i];
            if (!a.id || !a.target) return false;
            for (std::size_t j=0;j<i;++j) if (s.legal[j].id==a.id) return false;
            switch(a.kind) {
                case Kind::combat_skill: if (s.scene!=Scene::combat || !a.actor || a.slot<1 || a.slot>4) return false; break;
                case Kind::move_room: if (s.scene!=Scene::dungeon || a.actor || a.slot || !s.room || a.target==s.room) return false; break;
                case Kind::collect_loot: if (s.scene!=Scene::loot || a.actor || a.slot) return false; break;
                default: return false;
            }
        }
        return true;
    }
    bool effect(const Command& c, const Snapshot& s) const {
        if (!last_ || s.revision <= last_->revision) return false;
        switch(c.action.kind) {
            case Kind::combat_skill: return s.turn > last_->turn; // fixture contract; native turn semantics need audit
            case Kind::move_room: return s.room == c.action.target;
            case Kind::collect_loot: return std::none_of(s.legal.begin(),s.legal.end(),[&](const Action& a){return a.kind==Kind::collect_loot && a.target==c.action.target;});
        }
        return false;
    }
    void hold() { fresh_=false; control_.invalidate(); control_.request(Owner::paused); }
public:
    explicit BridgeGate(std::uint64_t session):session_(session) {}
    BridgeGate(const BridgeGate&)=delete;
    BridgeGate& operator=(const BridgeGate&)=delete;
    Owner owner() const { return control_.owner(); }
    bool uncertain() const { return control_.uncertain(); }
    bool human_input() const { return control_.human_input(); }
    bool observe(const Snapshot& s) {
        if (pending_) return false;
        if (!valid(s) || !control_.observe(s.revision)) { hold(); return false; }
        last_=s; fresh_=true; return true;
    }
    bool play() { return fresh_ && control_.play(); }
    void pause() { control_.request(Owner::paused); }
    void takeover() { control_.request(Owner::human); }
    void guidance_changed() { control_.invalidate(); }
    std::optional<Proposal> propose() const {
        auto t=control_.propose();
        if (!fresh_ || !t) return {};
        return Proposal{session_,*t};
    }
    std::optional<Command> dispatch(Proposal p,std::uint64_t capability) {
        if (p.session!=session_ || !fresh_ || !last_ || pending_) return {};
        auto a=std::find_if(last_->legal.begin(),last_->legal.end(),[&](const Action& x){return x.id==capability;});
        if (a==last_->legal.end()) return {};
        auto id=control_.dispatch(p.ticket);
        if (!id) return {};
        pending_=Command{*id,session_,p.ticket,*a}; return pending_;
    }
    // False means no verified success. Undrained/mismatched receipts leave the
    // flight pending. A matching drained but unverified receipt enters recovery.
    bool settle(const Receipt& r) {
        if (!pending_ || r.id!=pending_->id || r.session!=session_ || !r.drained) return false;
        bool ok=r.action==pending_->action && r.confirmed && valid(r.after) && effect(*pending_,r.after);
        if (!control_.settle(r.id,ok?Outcome::verified:Outcome::uncertain,r.after.revision)) return false;
        pending_.reset(); fresh_=ok;
        if (ok) last_=r.after;
        return ok;
    }
    bool reconcile(const Snapshot& s) {
        if (!valid(s) || !control_.reconcile(s.revision)) return false;
        last_=s; fresh_=true; return true;
    }
    bool handback(const Snapshot& s) {
        if (!valid(s) || !control_.handback(s.revision)) return false;
        last_=s; fresh_=true; return true;
    }
};
} // namespace seneschal

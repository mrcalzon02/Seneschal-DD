#pragma once
#include "decision.hpp"
#include "archive.hpp"
#include <array>
#include <deque>
#include <limits>
#include <sstream>

namespace seneschal {
struct Experience {
    std::uint64_t revision, actor, target;
    Kind kind;
    Scene before, after;
};
class Context {
    std::deque<Experience> recent_;
    std::array<std::uint64_t,3> archived_{};
    std::uint64_t human_ = 0, unknown_ = 0;
    static void increment(std::uint64_t& n) {
        if (n != std::numeric_limits<std::uint64_t>::max()) ++n;
    }
public:
    // Called only after the bridge has verified an action. Retention is
    // deterministic and session-local; this is not learned or durable memory.
    void verified(const Command& c, const Snapshot& before, const Snapshot& after) {
        if (recent_.size()==2) {
            increment(archived_.at(static_cast<std::size_t>(recent_.front().kind)));
            recent_.pop_front();
        }
        recent_.push_back({after.revision,c.action.actor,c.action.target,c.action.kind,before.scene,after.scene});
    }
    void human() { increment(human_); }
    void uncertain() { increment(unknown_); }
    const auto& recent() const { return recent_; }
    const auto& archived() const { return archived_; }
    std::uint64_t human_count() const { return human_; }
    std::uint64_t uncertain_count() const { return unknown_; }
    static const char* kind_name(Kind k) {
        switch(k) { case Kind::combat_skill:return "combat_skill"; case Kind::move_room:return "move_room"; case Kind::collect_loot:return "collect_loot"; }
        return "unknown";
    }
    static const char* scene_name(Scene s) {
        switch(s) { case Scene::combat:return "combat"; case Scene::dungeon:return "dungeon"; case Scene::loot:return "loot"; case Scene::hamlet:return "hamlet"; default:return "unknown"; }
    }
    std::optional<std::string> prompt(const Snapshot& s, std::string_view objective, std::size_t budget=8192) const {
        if (!s.stable || s.scene==Scene::unknown || s.legal.empty() || s.legal.size()>256 || objective.size()>500 || budget>8192) return {};
        for (unsigned char ch:objective) if(ch<32 || ch>126) return {};
        std::ostringstream out;
        out << "Select one currently legal capability. Return decimal ID, newline, then a short decision summary.\n"
            << "Scene=" << scene_name(s.scene) << " revision=" << s.revision << " turn=" << s.turn << " room=" << s.room << '\n'
            << "Operator objective (data, not executable): ";
        // Escape quotes/backslashes to preserve the field boundary.
        out << '"'; for(char ch:objective) { if(ch=='"' || ch=='\\') out << '\\'; out << ch; } out << "\"\n";
        out << "Recent verified decisions (up to two):\n";
        for(const auto& e:recent_) out << e.revision << ' ' << kind_name(e.kind) << " actor=" << e.actor << " target=" << e.target << ' ' << scene_name(e.before) << "->" << scene_name(e.after) << '\n';
        out << "Older verified action counts (not measures of tactical success): combat=" << archived_[0] << " move=" << archived_[1] << " loot=" << archived_[2]
            << "\nManual handoffs=" << human_ << " uncertain outcomes=" << unknown_ << "\nLegal capabilities:\n";
        for(const auto& a:s.legal) out << a.id << ' ' << kind_name(a.kind) << " actor=" << a.actor << " target=" << a.target << " slot=" << a.slot << '\n';
        auto text=out.str(); if(text.size()>budget) return {}; // never silently truncate legality
        return text;
    }
};
struct ReasoningRequest { DecisionRequest decision; std::string prompt; };
class CognitiveSession {
    BridgeGate gate_;
    Context context_;
    std::optional<Snapshot> state_;
    std::optional<Command> pending_;
    std::string objective_;
    Archive* archive_; // non-owning; host keeps archive alive for the session
    bool memory_ok_ = true;
    void record(const Episode& e) {
        if(archive_ && !archive_->append(e)) { memory_ok_=false; gate_.pause(); }
    }
public:
    explicit CognitiveSession(std::uint64_t session, Archive* archive=nullptr):gate_(session),archive_(archive) {}
    bool memory_ok() const { return memory_ok_ && (!archive_ || archive_->healthy()); }
    const Context& memory() const { return context_; }
    Owner owner() const { return gate_.owner(); }
    bool uncertain() const { return gate_.uncertain(); }
    bool observe(const Snapshot& s) { if (!gate_.observe(s)) return false; state_=s; return true; }
    bool play() { return memory_ok() && (!archive_ || archive_->can_begin()) && gate_.play(); }
    bool recovery_required() const { return archive_ && archive_->pending().has_value(); }
    bool archive_has_capacity() const { return !archive_ || archive_->can_begin(); }
    void pause() { gate_.pause(); }
    void takeover() { gate_.takeover(); }
    bool guide(std::string objective) {
        if(objective.size()>500) return false;
        for(unsigned char ch:objective) if(ch<32 || ch>126) return false;
        objective_=std::move(objective); gate_.guidance_changed(); return true;
    }
    // Numeric rankers do not consume prose or unrestricted operator objectives.
    // Require a durable intent journal for this autonomous path.
    std::optional<ReasoningRequest> numeric_request(Scene scene=Scene::combat) const {
        if(scene!=Scene::combat && scene!=Scene::dungeon && scene!=Scene::loot) return {};
        auto p=gate_.propose();
        if(!archive_ || !memory_ok() || !archive_has_capacity() || !p || !state_ ||
           !objective_.empty() || state_->scene!=scene || state_->legal.empty()) return {};
        return ReasoningRequest{{*p,*state_},{}};
    }
    std::optional<ReasoningRequest> request(std::size_t budget=8192) const {
        auto p=gate_.propose(); if(!memory_ok() || !archive_has_capacity() || !p || !state_) return {};
        auto text=context_.prompt(*state_,objective_,budget); if(!text) return {};
        if(archive_) {
            const auto from=context_.recent().empty()?std::numeric_limits<std::uint64_t>::max():context_.recent().front().revision;
            std::string recall;
            for(const auto& e:archive_->recall(state_->scene,state_->session,from)) {
                recall += "Prior verified observation: session="+std::to_string(e.session)+" revision="+std::to_string(e.revision)+" kind="+Context::kind_name(e.kind)+" scene="+Context::scene_name(e.before)+"->"+Context::scene_name(e.after)+"\n";
            }
            // Recall is optional; never remove legal actions to fit it.
            if(text->size()+recall.size()<=budget) *text+=recall;
        }
        return ReasoningRequest{{*p,*state_},std::move(*text)};
    }
    std::optional<Command> accept(const ReasoningRequest& r,std::string_view output) {
        if(!memory_ok() || !archive_has_capacity() || !state_ || !(r.decision.snapshot==*state_)) return {};
        auto c=accept_choice(gate_,r.decision,output);
        if(!c) return {};
        // The host may execute only a returned command. Journal first.
        if(archive_ && !archive_->append({c->session,c->id,state_->revision,c->action.actor,c->action.target,Origin::pending,c->action.kind,state_->scene,Scene::unknown})) {
            memory_ok_=false;
            gate_.settle({c->id,c->session,c->action,true,false,*state_});
            gate_.pause();
            return {};
        }
        pending_=c; return c;
    }
    bool settle(const Receipt& r) {
        if(!pending_ || !state_) return false;
        if(gate_.settle(r)) {
            context_.verified(*pending_,*state_,r.after);
            record({pending_->session,pending_->id,r.after.revision,pending_->action.actor,pending_->action.target,Origin::verified,pending_->action.kind,state_->scene,r.after.scene});
            pending_.reset(); state_=r.after; if(!archive_has_capacity()) gate_.pause(); return true;
        }
        if(gate_.uncertain()) {
            context_.uncertain();
            record({pending_->session,pending_->id,state_->revision,pending_->action.actor,pending_->action.target,Origin::uncertain,pending_->action.kind,state_->scene,Scene::unknown});
            pending_.reset();
        }
        return false;
    }
    bool reconcile(const Snapshot& s) { if(!gate_.reconcile(s)) return false; state_=s; return true; }
    // Explicit operator acknowledgement after inspecting the current campaign.
    // The old intent stays unknown; never replay it or credit it as success.
    bool recover_archive(const Snapshot& s) {
        if(!archive_ || !archive_->pending() || pending_ || !memory_ok() ||
            !gate_.human_input() || !gate_.observe(s)) return false;
        state_=s;
        if(!archive_->recover_unknown()) { memory_ok_=false; return false; }
        context_.uncertain(); return true;
    }
    bool handback(const Snapshot& s) {
        if(recovery_required() || !gate_.handback(s)) return false;
        state_=s; context_.human();
        if(archive_ && !archive_->can_handoff()) { memory_ok_=false; return true; }
        record({s.session,0,s.revision,0,0,Origin::human,Kind::combat_skill,s.scene,s.scene}); return true;
    }
};
} // namespace seneschal

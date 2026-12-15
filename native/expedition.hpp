#pragma once
#include "context.hpp"
#include "route.hpp"
#include <chrono>

namespace seneschal {
// Trusted adapter supplies visible facts only, never guessed map or item data.
// Prototype deterministic policy: not trained inference or a complete quest planner.
struct ExpeditionOption {
    std::uint64_t capability;
    bool known, safe, advances_goal, visited, fits_without_discard;
    unsigned value; // visible comparable value units, loot only
    bool operator==(const ExpeditionOption& o) const {
        return capability==o.capability && known==o.known && safe==o.safe &&
            advances_goal==o.advances_goal && visited==o.visited &&
            fits_without_discard==o.fits_without_discard && value==o.value;
    }
};
struct ExpeditionFrame {
    Snapshot snapshot;
    std::vector<ExpeditionOption> options; // exactly one per legal action, in menu order
    bool operator==(const ExpeditionFrame& f) const {
        return snapshot==f.snapshot && options==f.options;
    }
};
inline bool valid_expedition(const ExpeditionFrame& f) {
    const auto& s=f.snapshot;
    if(!s.session || !s.stable || !s.room ||
       (s.scene!=Scene::dungeon && s.scene!=Scene::loot) ||
       s.legal.empty() || s.legal.size()>256 || f.options.size()!=s.legal.size()) return false;
    for(std::size_t i=0;i<s.legal.size();++i) {
        const auto& a=s.legal[i];const auto& o=f.options[i];
        if(!a.id || !a.target || a.actor || a.slot || o.capability!=a.id || o.value>1000000000u) return false;
        for(std::size_t j=0;j<i;++j) if(s.legal[j].id==a.id || s.legal[j].target==a.target) return false;
        if(s.scene==Scene::dungeon) {
            if(a.kind!=Kind::move_room || a.target==s.room || o.value || o.fits_without_discard) return false;
        } else if(a.kind!=Kind::collect_loot || o.visited) return false;
    }
    return true;
}
inline std::optional<std::uint64_t> expedition_choice(const ExpeditionFrame& f) {
    if(!valid_expedition(f)) return {};
    std::optional<std::uint64_t> chosen;
    unsigned best=0;bool tied=false;
    for(const auto& o:f.options) {
        if(!o.known || !o.safe) continue;
        unsigned score=0;
        if(f.snapshot.scene==Scene::dungeon) {
            // Do not wander back through visited rooms unless explicitly advancing the goal.
            score=o.advances_goal?(o.visited?2u:3u):(!o.visited?1u:0u);
        } else if(o.fits_without_discard) {
            // Goal items outrank ordinary loot; zero-value ordinary items are held.
            score=o.advances_goal?1000000001u:o.value;
        }
        if(!score) continue;
        if(score>best) {best=score;chosen=o.capability;tied=false;}
        else if(score==best) tied=true;
    }
    return tied?std::nullopt:chosen;
}
// Nonblocking, visible-plan transaction. Same journal, ownership ticket and
// receipts as combat. Caller must render summary before acknowledging.
class ExpeditionTurn {
public:
    using Clock=ChoiceTree::Clock;
    enum class State { awaiting, reading, rejected, accepted };
private:
    CognitiveSession* owner_;
    ReasoningRequest request_;
    ExpeditionFrame frame_;
    std::uint64_t choice_;
    Clock::time_point deadline_,ready_{};
    std::chrono::milliseconds pace_;
    State state_=State::awaiting;
    ExpeditionTurn(CognitiveSession& owner,ReasoningRequest req,ExpeditionFrame frame,
                   std::uint64_t choice,Clock::time_point deadline,std::chrono::milliseconds pace)
        :owner_(&owner),request_(std::move(req)),frame_(std::move(frame)),choice_(choice),deadline_(deadline),pace_(pace) {}
public:
    ExpeditionTurn(const ExpeditionTurn&)=delete;
    ExpeditionTurn& operator=(const ExpeditionTurn&)=delete;
    ExpeditionTurn(ExpeditionTurn&& o) noexcept
        :owner_(o.owner_),request_(std::move(o.request_)),frame_(std::move(o.frame_)),choice_(o.choice_),
         deadline_(o.deadline_),ready_(o.ready_),pace_(o.pace_),state_(o.state_) {o.cancel();}
    static std::optional<ExpeditionTurn> begin(CognitiveSession& session,const ExpeditionFrame& f,
        Clock::time_point now,std::chrono::milliseconds budget,std::chrono::milliseconds pace) {
        if(budget.count()<=0 || budget>std::chrono::seconds(30) || pace.count()<0 ||
           pace>=budget || pace>std::chrono::seconds(5)) return {};
        auto r=session.numeric_request(f.snapshot.scene);
        if(!r || !(r->decision.snapshot==f.snapshot)) return {};
        auto id=expedition_choice(f);if(!id) return {};
        return ExpeditionTurn(session,std::move(*r),f,*id,now+budget,pace);
    }
    State state() const {return state_;}
    std::uint64_t preview() const {return choice_;}
    std::string summary() const {
        auto a=std::find_if(frame_.snapshot.legal.begin(),frame_.snapshot.legal.end(),[&](const Action& x){return x.id==choice_;});
        return std::string(frame_.snapshot.scene==Scene::dungeon?"Plan: move to visible room ":"Plan: collect visible loot ")+
            std::to_string(a->target)+". Prototype expedition policy; outcome not confirmed.";
    }
    void cancel() {if(state_==State::awaiting || state_==State::reading) state_=State::rejected;}
    bool presented(Clock::time_point now) {
        if(state_!=State::awaiting) return false;
        if(now>=deadline_ || now+pace_>=deadline_) {cancel();return false;}
        ready_=now+pace_;state_=State::reading;return true;
    }
    std::optional<Command> accept(CognitiveSession& session,const ExpeditionFrame& f,Clock::time_point now) {
        if(state_!=State::awaiting && state_!=State::reading) return {};
        auto current=session.numeric_request(frame_.snapshot.scene);
        if(now>=deadline_ || &session!=owner_ || !(frame_==f) || !current ||
           !(current->decision.snapshot==f.snapshot) ||
           current->decision.proposal.ticket.epoch!=request_.decision.proposal.ticket.epoch) {cancel();return {};}
        if(state_!=State::reading || now<ready_) return {};
        auto command=session.accept(request_,std::to_string(choice_)+"\n"+summary());
        state_=command?State::accepted:State::rejected;return command;
    }
};
} // namespace seneschal

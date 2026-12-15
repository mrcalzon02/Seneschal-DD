#pragma once
#include "combat_catalogue.hpp"
#include "context.hpp"
#include "route.hpp"

namespace seneschal {
// Host-owned, game-thread transaction. Numeric inference may run elsewhere
// on a copy of features; only the trusted host can accept the returned scores.
class RankedTurn {
public:
    using Clock=ChoiceTree::Clock;
    enum class State { scoring, preview, held, rejected, accepted };
private:
    CognitiveSession* session_;
    ReasoningRequest request_;
    BoundCombat bound_;
    Clock::time_point deadline_, ready_{};
    std::chrono::milliseconds pace_;
    State state_=State::scoring;
    bool awaiting_presentation_=false;
    std::optional<std::uint64_t> choice_;
    RankedTurn(CognitiveSession& session,ReasoningRequest r,BoundCombat b,
        Clock::time_point deadline,std::chrono::milliseconds pace)
        :session_(&session),request_(std::move(r)),bound_(std::move(b)),deadline_(deadline),pace_(pace) {}
public:
    RankedTurn(const RankedTurn&)=delete;
    RankedTurn& operator=(const RankedTurn&)=delete;
    RankedTurn(RankedTurn&& other) noexcept
        :session_(other.session_),request_(std::move(other.request_)),bound_(std::move(other.bound_)),
         deadline_(other.deadline_),ready_(other.ready_),pace_(other.pace_),state_(other.state_),awaiting_presentation_(other.awaiting_presentation_),choice_(other.choice_) { other.cancel(); }
    static std::optional<RankedTurn> begin(CognitiveSession& session,const CatalogueCache& cache,
        const Snapshot& s,const CombatFrame& f,const std::vector<SkillBinding>& bindings,
        Clock::time_point now,std::chrono::milliseconds budget,std::chrono::milliseconds pace) {
        if(budget.count()<=0 || budget>std::chrono::seconds(30) || pace.count()<0 || pace>=budget || pace>std::chrono::seconds(5)) return {};
        auto r=session.numeric_request(); if(!r || !(r->decision.snapshot==s)) return {};
        auto b=bind_combat(cache,cache.generation(),s,f,bindings); if(!b) return {};
        return RankedTurn(session,std::move(*r),std::move(*b),now+budget,pace);
    }
    State state() const { return state_; }
    const EncodedCombat& features() const { return bound_.features; }
    std::optional<std::uint64_t> preview() const { return state_==State::preview?choice_:std::nullopt; }
    void cancel() { if(state_==State::scoring || state_==State::preview) state_=State::rejected; }
    // HOLD and invalid scores both forbid dispatch; report separately.
    State score(const std::vector<float>& scores,Clock::time_point now,bool require_presentation=false) {
        if(state_!=State::scoring) return state_;
        if(now>=deadline_ || scores.size()!=bound_.features.ids.size()+1 ||
           !std::all_of(scores.begin(),scores.end(),[](float x){return std::isfinite(x);})) return state_=State::rejected;
        choice_=select_scores(bound_.features.ids,scores);
        if(!choice_) return state_=State::held;
        ready_=now+pace_;
        awaiting_presentation_=require_presentation;
        return state_=ready_<deadline_?State::preview:State::rejected;
    }
    bool awaiting_presentation() const { return state_==State::preview && awaiting_presentation_; }
    // Trusted renderer reports that the specific plan is visibly presented.
    // The original deadline never extends, including on duplicate acknowledgements.
    bool presented(Clock::time_point now) {
        if(!awaiting_presentation()) return false;
        if(now>=deadline_ || now+pace_>=deadline_) { cancel();return false; }
        awaiting_presentation_=false;ready_=now+pace_;return true;
    }
    // Caller renders the selected capability as planned, never as executed.
    // No sleeping or audio dependency. Fresh observations must cover all material state.
    std::optional<Command> accept(CognitiveSession& session,const CatalogueCache& cache,
        const Snapshot& s,const CombatFrame& f,const std::vector<SkillBinding>& bindings,Clock::time_point now) {
        if(state_!=State::preview) return {};
        if(now>=deadline_ || session_!=&session || !(request_.decision.snapshot==s) ||
           !bound_current(bound_,cache,s,f,bindings)) { cancel(); return {}; }
        auto current=session.numeric_request();
        if(!current || !(current->decision.snapshot==s) ||
           current->decision.proposal.ticket.epoch!=request_.decision.proposal.ticket.epoch) { cancel(); return {}; }
        if(awaiting_presentation_ || now<ready_) return {};
        // The existing acceptance path checks the ownership ticket again and
        // appends the pending intent before releasing a command to the adapter.
        auto command=session.accept(request_,std::to_string(*choice_)+"\nSelected highest-scored supported legal combat action.");
        state_=command?State::accepted:State::rejected;
        return command;
    }
};
} // namespace seneschal

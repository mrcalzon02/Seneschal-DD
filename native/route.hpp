#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace seneschal {
// Seven branches plus HOLD (0). Every authorized capability remains reachable.
// Host serializes calls, uses a fresh snapshot, and cancels any timed-out inference.
class ChoiceTree {
public:
    using Clock = std::chrono::steady_clock;
    enum class State { waiting, selected, held, expired, invalid };
    using Group = std::vector<std::uint64_t>;
private:
    Group remaining_;
    std::optional<std::uint64_t> chosen_;
    Clock::time_point deadline_;
    State state_ = State::waiting;
    unsigned steps_ = 0;
public:
    ChoiceTree(Group ids, Clock::time_point start, std::chrono::milliseconds budget)
        : remaining_(std::move(ids)), deadline_(start) {
        if(budget.count() <= 0 || budget > std::chrono::minutes(1) || remaining_.size()>256)
            throw std::invalid_argument("Invalid choice-tree budget or size");
        deadline_ += budget;
        auto sorted=remaining_; std::sort(sorted.begin(),sorted.end());
        if((!sorted.empty() && sorted.front()==0) || std::adjacent_find(sorted.begin(),sorted.end())!=sorted.end())
            throw std::invalid_argument("Invalid capability IDs");
        if(remaining_.empty()) state_=State::held;
    }
    State state() const { return state_; }
    unsigned steps() const { return steps_; }
    std::vector<Group> menu() const {
        std::vector<Group> out;
        if(state_!=State::waiting) return out;
        const auto n=remaining_.size();
        const auto count=std::min<std::size_t>(7,n);
        for(std::size_t i=0;i<count;++i) {
            auto first=i*n/count, last=(i+1)*n/count;
            out.emplace_back(remaining_.begin()+first,remaining_.begin()+last);
        }
        return out;
    }
    State choose(std::string_view token, Clock::time_point now) {
        if(state_!=State::waiting) return state_;
        if(now>=deadline_) return state_=State::expired;
        if(token.size()!=1 || token[0]<'0' || token[0]>'7') return state_=State::invalid;
        if(token[0]=='0') return state_=State::held;
        auto groups=menu(); auto index=static_cast<std::size_t>(token[0]-'1');
        if(index>=groups.size()) return state_=State::invalid;
        ++steps_; remaining_=std::move(groups[index]);
        if(remaining_.size()==1) { chosen_=remaining_.front(); state_=State::selected; }
        return state_;
    }
    // Only an explicit trusted policy may skip inference for a single action.
    bool deterministic_singleton(bool authorized, Clock::time_point now) {
        if(state_!=State::waiting) return false;
        if(now>=deadline_) { state_=State::expired; return false; }
        if(!authorized || remaining_.size()!=1) return false;
        chosen_=remaining_.front(); state_=State::selected; return true;
    }
    std::optional<std::uint64_t> result(Clock::time_point now) const {
        if(state_!=State::selected || now>=deadline_) return {};
        return chosen_;
    }
};
// Scores must correspond exactly to the supplied legal menu. HOLD is score 0.
// One model evaluation can produce all scores; ties favor HOLD, then first ID.
// No softmax or autoregressive text is required by this selection boundary.
inline std::optional<std::uint64_t> select_scores(const ChoiceTree::Group& ids,
    const std::vector<float>& scores) {
    if(ids.empty() || ids.size()>256 || scores.size()!=ids.size()+1) return {};
    auto sorted=ids; std::sort(sorted.begin(),sorted.end());
    if(!sorted.front() || std::adjacent_find(sorted.begin(),sorted.end())!=sorted.end()) return {};
    for(float score:scores) if(!std::isfinite(score)) return {};
    auto best=std::max_element(scores.begin(),scores.end());
    if(best==scores.begin()) return {};
    return ids[static_cast<std::size_t>(best-scores.begin())-1];
}
// Adapter uses existing journaled acceptance path; narration is deterministic
// and explicitly labels the source. No free-form model decoding is required.
template<class Session,class Request>
auto submit_route(Session& session,const Request& request,const ChoiceTree& tree,
                  ChoiceTree::Clock::time_point now)
    -> decltype(session.accept(request,std::string{})) {
    auto id=tree.result(now); if(!id) return {};
    auto summary=tree.steps()==0 ? "Authorized deterministic skill selection." : "Selected a legal decision-tree branch.";
    return session.accept(request,std::to_string(*id)+"\n"+summary);
}
// Scores are bound to the immutable request's legal menu order. Existing
// acceptance validates the current snapshot and ownership and journals intent.
template<class Session,class Request>
auto submit_scores(Session& session,const Request& request,const std::vector<float>& scores,
                   ChoiceTree::Clock::time_point now,ChoiceTree::Clock::time_point deadline)
    -> decltype(session.accept(request,std::string{})) {
    if(now>=deadline) return {};
    ChoiceTree::Group ids;
    for(const auto& a:request.decision.snapshot.legal) ids.push_back(a.id);
    auto id=select_scores(ids,scores); if(!id) return {};
    return session.accept(request,std::to_string(*id)+"\nSelected highest-scored legal action.");
}
} // namespace seneschal

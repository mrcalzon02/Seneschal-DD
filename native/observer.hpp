#pragma once
#include "context.hpp"
#include <chrono>
#include <deque>

namespace seneschal {
// Native presentation state. The renderer owns layout, focus and font loading.
class Observer {
public:
    using Clock=std::chrono::steady_clock;
    enum class Channel { narrator, operator_text, system };
    struct Line { Channel channel; std::string text; std::uint64_t sequence; };
    struct Bubble { std::string text; float opacity; };
private:
    std::deque<Line> log_;
    std::uint64_t sequence_=0;
    std::string bubble_;
    Clock::time_point start_{};
    std::chrono::milliseconds hold_{1500};
    static bool valid(std::string_view s) {
        return !s.empty() && s.size()<=500 && std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32 && c<=126;});
    }
    void append(Channel channel,std::string text) {
        if(sequence_==std::numeric_limits<std::uint64_t>::max()) return;
        log_.push_back({channel,std::move(text),sequence_+1});
        ++sequence_;
        if(log_.size()>128) log_.pop_front();
    }
public:
    bool narrate(std::string text,Clock::time_point now,std::chrono::milliseconds hold) {
        if(!valid(text)||hold.count()<0||hold>std::chrono::seconds(5)||sequence_==std::numeric_limits<std::uint64_t>::max()) return false;
        append(Channel::narrator,text); bubble_=std::move(text); start_=now; hold_=hold; return true;
    }
    // Presentation errors must not change already-settled gameplay outcomes.
    void notice(std::string_view text) noexcept {
        try { if(valid(text)) append(Channel::system,std::string(text)); } catch(...) {}
    }
    const Line* next(std::uint64_t after) const {
        auto it=std::find_if(log_.begin(),log_.end(),[&](const Line& line){return line.sequence>after;});
        return it==log_.end()?nullptr:&*it;
    }
    void dismiss() { bubble_.clear(); }
    std::optional<Bubble> bubble(Clock::time_point now) const {
        if(bubble_.empty()||now<start_) return {};
        auto elapsed=std::chrono::duration<float,std::milli>(now-start_).count();
        float hold_end=250.f+static_cast<float>(hold_.count());
        if(elapsed>=hold_end+300.f) return {};
        float alpha=elapsed<250.f?elapsed/250.f:elapsed<=hold_end?1.f:1.f-(elapsed-hold_end)/300.f;
        return Bubble{bubble_,std::clamp(alpha,0.f,1.f)};
    }
    const std::deque<Line>& history() const { return log_; }
    // Exact control commands only; other text is an operator objective, never executable.
    // Handback requires a fresh trusted snapshot via the separate session API.
    bool submit(CognitiveSession& session,std::string text) {
        if(!valid(text)) return false;
        append(Channel::operator_text,text);
        if(text=="/pause") { session.pause(); dismiss(); append(Channel::system,"Pause requested."); return true; }
        if(text=="/manual") { session.takeover(); dismiss(); append(Channel::system,"Manual takeover requested."); return true; }
        if(text=="/play") { bool ok=session.play(); append(Channel::system,ok?"Play accepted.":"Play unavailable; reconcile or hand back first."); return ok; }
        if(text=="/clear") { bool ok=session.guide(""); dismiss(); append(Channel::system,ok?"Objective cleared.":"Objective rejected."); return ok; }
        if(text.front()=='/') { append(Channel::system,"Unknown command. Use /play, /pause, /manual or /clear."); return false; }
        bool ok=session.guide(text); dismiss(); append(Channel::system,ok?"Objective recorded; unsupported numeric guidance holds.":"Objective rejected."); return ok;
    }
};
} // namespace seneschal

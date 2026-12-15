#pragma once
#include "bridge.hpp"
#include <charconv>
#include <string>
#include <string_view>

namespace seneschal {
// The embedded model may propose only a capability number and a short summary.
// Text is never a command. No inference engine is implemented by this boundary.
struct Choice { std::uint64_t capability; std::string summary; };
inline std::optional<Choice> parse_choice(std::string_view output, const Snapshot& s) {
    if (!s.stable || s.scene == Scene::unknown || output.empty() || output.size()>512) return {};
    auto split=output.find('\n');
    if (split==std::string_view::npos || split==0 || split>20) return {};
    auto number=output.substr(0,split), summary=output.substr(split+1);
    if (summary.empty() || summary.size()>400 || (number.size()>1 && number.front()=='0')) return {};
    std::uint64_t id=0;
    auto parsed=std::from_chars(number.data(),number.data()+number.size(),id);
    if (parsed.ec!=std::errc{} || parsed.ptr!=number.data()+number.size() || !id) return {};
    // English first: reject control bytes and non-ASCII until Unicode handling is specified.
    for (unsigned char ch:summary) if (ch<32 || ch>126) return {};
    if (std::count_if(s.legal.begin(),s.legal.end(),[&](const Action& a){return a.id==id;})!=1) return {};
    return Choice{id,std::string(summary)};
}
// Bind the inference request to the ownership epoch before leaving the game thread.
struct DecisionRequest { Proposal proposal; Snapshot snapshot; };
inline std::optional<Command> accept_choice(BridgeGate& gate, const DecisionRequest& request, std::string_view output) {
    if (request.proposal.session!=request.snapshot.session || request.proposal.ticket.revision!=request.snapshot.revision) return {};
    auto choice=parse_choice(output,request.snapshot);
    if (!choice) return {};
    return gate.dispatch(request.proposal,choice->capability);
}
} // namespace seneschal

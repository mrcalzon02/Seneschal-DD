#pragma once
#include "buffs.hpp"

namespace seneschal {
enum class Truth { unknown, inactive, active };
struct RuleState {
    std::optional<bool> afflicted, virtued, no_trinkets;
    std::optional<std::string> mode, dungeon;
    std::optional<double> light; // game light units 0..100
};
inline Truth truth(bool b) { return b?Truth::active:Truth::inactive; }
inline Truth evaluate_rule(const BuffDefinition& b,const RuleState& s) {
    using T=JsonValue::Type;
    try {
        const auto& inv=json_field(b.raw,"is_false_rule",T::boolean).text;
        if(inv!="true"&&inv!="false") return Truth::unknown;
        const auto& data=json_field(b.raw,"rule_data",T::object);
        auto flag=[](std::optional<bool> x){return x?truth(*x):Truth::unknown;};
        Truth t=Truth::unknown;
        if(b.rule=="always") t=Truth::active;
        else if(b.rule=="afflicted") t=flag(s.afflicted);
        else if(b.rule=="virtued") t=flag(s.virtued);
        else if(b.rule=="no_trinkets") t=flag(s.no_trinkets);
        else if(b.rule=="in_mode"||b.rule=="in_dungeon") {
            const auto& key=json_field(data,"string",T::string).text;
            const auto& current=b.rule=="in_mode"?s.mode:s.dungeon;
            if(!key.empty()&&current&&!current->empty()) t=truth(*current==key);
        } else if(b.rule=="lightabove"||b.rule=="lightbelow") {
            auto n=numeric_field(json_field(data,"float",T::number).text);
            // Exact boundary semantics await live game verification.
            if(n&&!n->percent&&n->value>=0&&n->value<=100&&s.light&&std::isfinite(*s.light)&&*s.light>=0&&*s.light<=100&&*s.light!=n->value)
                t=truth(b.rule=="lightabove"?*s.light>n->value:*s.light<n->value);
        }
        if(inv=="true"&&t!=Truth::unknown) t=t==Truth::active?Truth::inactive:Truth::active;
        return t;
    } catch(const std::runtime_error&) { return Truth::unknown; }
}
struct Modifier {
    std::string id,stat,subtype;
    std::optional<double> amount;
    Truth applicability;
};
// The supplied IDs must be an observed buff list for one entity, not every
// possible effect of a skill. Do not stack, convert units or recalculate stats.
inline std::vector<Modifier> project_modifiers(const std::vector<std::string>& ids,const BuffIndex& index,const RuleState& state) {
    std::vector<Modifier> out;
    for(const auto& id:ids) {
        auto it=index.find(id);
        if(it==index.end()) { out.push_back({id,"","",{},Truth::unknown}); continue; }
        const auto& b=it->second;
        auto t=evaluate_rule(b,state);
        if(!std::isfinite(b.amount)) t=Truth::unknown;
        out.push_back({id,b.stat,b.subtype,t==Truth::active?std::optional<double>(b.amount):std::nullopt,t});
    }
    return out;
}
} // namespace seneschal

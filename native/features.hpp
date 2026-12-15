#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>
#include <algorithm>

namespace seneschal {
// Versioned combat feature contract. IDs are lookup keys, never magnitudes.
enum class Side { party, enemy };
enum class Intent { damage, heal, support };
struct VisibleUnit {
    std::uint64_t id;
    Side side;
    unsigned hp, max_hp, rank;
    std::optional<unsigned> stress;
};
struct VisibleSkill {
    std::uint64_t capability;
    Intent intent;
};
struct CombatFrame {
    std::uint64_t session, revision, turn, active_actor;
    std::vector<VisibleUnit> units;
    std::vector<VisibleSkill> skills;
};
enum Feature : std::size_t {
    actor_hp, actor_stress, actor_stress_known, actor_rank,
    target_hp, target_stress, target_stress_known, target_rank,
    target_enemy, target_self, skill_damage, skill_heal, skill_support,
    party_count, enemy_count, party_mean_hp, enemy_mean_hp, feature_count
};
using FeatureRow=std::array<float,feature_count>;
struct EncodedCombat {
    static constexpr unsigned schema=1;
    std::uint64_t session, revision, turn;
    std::vector<std::uint64_t> ids;
    std::vector<FeatureRow> rows;
};
inline bool valid_unit(const VisibleUnit& u) {
    return u.id && (u.side==Side::party || u.side==Side::enemy) && u.max_hp && u.hp<=u.max_hp &&
        u.rank>=1 && u.rank<=4 && (!u.stress || *u.stress<=200);
}
inline float health(const VisibleUnit& u) { return static_cast<float>(u.hp)/u.max_hp; }
// Snapshot is the existing trusted bridge snapshot. Require an exact legal
// menu, not a guessed subset. Unsupported/unknown essential fields hold.
template<class Snapshot>
std::optional<EncodedCombat> encode_combat(const Snapshot& s,const CombatFrame& f) {
    if(!s.stable || s.scene!=decltype(s.scene)::combat || !s.session || s.session!=f.session ||
       s.revision!=f.revision || s.turn!=f.turn || !f.active_actor || f.units.empty() || f.units.size()>16 ||
       s.legal.empty() || s.legal.size()>256 || f.skills.size()!=s.legal.size()) return {};
    unsigned party=0,enemy=0; float party_hp=0,enemy_hp=0;
    for(std::size_t i=0;i<f.units.size();++i) {
        const auto& u=f.units[i]; if(!valid_unit(u)) return {};
        for(std::size_t j=0;j<i;++j) if(f.units[j].id==u.id) return {};
        if(u.side==Side::party) { ++party; party_hp+=health(u); }
        else { ++enemy; enemy_hp+=health(u); }
    }
    if(!party || !enemy) return {};
    auto find=[&](std::uint64_t id)->const VisibleUnit* {
        auto it=std::find_if(f.units.begin(),f.units.end(),[&](const VisibleUnit& u){return u.id==id;});
        return it==f.units.end()?nullptr:&*it;
    };
    auto actor=find(f.active_actor); if(!actor || actor->side!=Side::party) return {};
    EncodedCombat out{s.session,s.revision,s.turn,{},{}};
    for(const auto& a:s.legal) {
        if(!a.id || a.kind!=decltype(a.kind)::combat_skill || a.actor!=actor->id || a.slot<1 || a.slot>4 ||
           std::find(out.ids.begin(),out.ids.end(),a.id)!=out.ids.end()) return {};
        auto target=find(a.target); if(!target) return {};
        auto match=std::find_if(f.skills.begin(),f.skills.end(),[&](const VisibleSkill& k){return k.capability==a.id;});
        if(match==f.skills.end() || std::count_if(f.skills.begin(),f.skills.end(),[&](const VisibleSkill& k){return k.capability==a.id;})!=1) return {};
        auto intent=match->intent;
        if(intent!=Intent::damage && intent!=Intent::heal && intent!=Intent::support) return {};
        FeatureRow row{};
        row[actor_hp]=health(*actor); row[actor_rank]=actor->rank/4.f;
        row[actor_stress_known]=actor->stress.has_value(); if(actor->stress) row[actor_stress]=*actor->stress/200.f;
        row[target_hp]=health(*target); row[target_rank]=target->rank/4.f;
        row[target_stress_known]=target->stress.has_value(); if(target->stress) row[target_stress]=*target->stress/200.f;
        row[target_enemy]=target->side==Side::enemy; row[target_self]=target->id==actor->id;
        row[skill_damage]=intent==Intent::damage; row[skill_heal]=intent==Intent::heal; row[skill_support]=intent==Intent::support;
        row[party_count]=party/16.f; row[enemy_count]=enemy/16.f;
        row[party_mean_hp]=party_hp/party; row[enemy_mean_hp]=enemy_hp/enemy;
        out.ids.push_back(a.id); out.rows.push_back(row);
    }
    return out;
}
// Untrained linear scoring probe. No text generation; HOLD is score index 0.
// This is a benchmarkable interface, not a tactical policy or trained model.
struct LinearProbe { FeatureRow weights; float bias, hold; };
inline std::optional<std::vector<float>> score_probe(const EncodedCombat& e,const LinearProbe& p) {
    if(!e.session || e.ids.empty() || e.ids.size()>256 || e.ids.size()!=e.rows.size() || !std::isfinite(p.bias) || !std::isfinite(p.hold)) return {};
    auto ids=e.ids; std::sort(ids.begin(),ids.end());
    if(!ids.front() || std::adjacent_find(ids.begin(),ids.end())!=ids.end()) return {};
    for(float w:p.weights) if(!std::isfinite(w)) return {};
    std::vector<float> out{p.hold}; out.reserve(e.rows.size()+1);
    for(const auto& row:e.rows) {
        float score=p.bias;
        for(std::size_t i=0;i<feature_count;++i) {
            if(!std::isfinite(row[i]) || row[i]<0 || row[i]>1) return {};
            score+=row[i]*p.weights[i];
        }
        if(!std::isfinite(score)) return {};
        out.push_back(score);
    }
    return out;
}
} // namespace seneschal

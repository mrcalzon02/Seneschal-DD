#pragma once
#include "catalog_cache.hpp"
#include "features.hpp"

namespace seneschal {
// Trusted adapter identifies the actor's actual equipped skill and explicitly
// attests that the mechanics are supported. Resolved references alone do not.
struct SkillBinding {
    std::uint64_t capability;
    SkillKey key;
    bool mechanics_supported;
};
struct BoundAction {
    std::uint64_t id, actor, target;
    unsigned slot;
    SkillKey key;
    bool operator==(const BoundAction& b) const {
        return id==b.id && actor==b.actor && target==b.target && slot==b.slot && key==b.key;
    }
};
struct BoundCombat {
    const CatalogueCache* owner;
    std::uint64_t generation;
    EncodedCombat features;
    std::vector<BoundAction> actions;
};
// Same game-thread owner as the cache. A request is trusted host data, not
// model output. Require an exact menu; do not silently prune unknown skills.
template<class Snapshot>
std::optional<BoundCombat> bind_combat(const CatalogueCache& cache,std::uint64_t generation,
    const Snapshot& s,const CombatFrame& frame,const std::vector<SkillBinding>& bindings) {
    if(!cache.current(generation) || bindings.size()!=s.legal.size()) return {};
    auto encoded=encode_combat(s,frame); if(!encoded) return {};
    BoundCombat out{&cache,generation,std::move(*encoded),{}};
    std::map<std::uint64_t,const SkillBinding*> by_id;
    for(const auto& b:bindings) if(!b.capability || !b.mechanics_supported || !by_id.emplace(b.capability,&b).second) return {};
    std::map<unsigned,SkillKey> slots;
    for(const auto& a:s.legal) {
        auto b=by_id.find(a.id); if(b==by_id.end()) return {};
        const auto& key=b->second->key;
        const auto* skill=cache.skill(generation,key);
        if(!skill || !skill->missing.empty()) return {};
        auto slot=slots.emplace(a.slot,key);
        if(!slot.second && slot.first->second!=key) return {};
        out.actions.push_back({a.id,a.actor,a.target,a.slot,key});
    }
    return out;
}
// Rebind against a fresh trusted observation before passing scores to the
// existing journaled submit_scores boundary. Do not authorize game input here.
template<class Snapshot>
bool bound_current(const BoundCombat& request,const CatalogueCache& cache,
    const Snapshot& s,const CombatFrame& frame,const std::vector<SkillBinding>& bindings) {
    if(request.owner!=&cache) return false;
    auto now=bind_combat(cache,request.generation,s,frame,bindings); if(!now) return false;
    const auto& a=request.features; const auto& b=now->features;
    return a.session==b.session && a.revision==b.revision && a.turn==b.turn &&
        a.ids==b.ids && a.rows==b.rows && request.actions==now->actions;
}
} // namespace seneschal

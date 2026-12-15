#pragma once
#include "discovery.hpp"
#include <limits>
#include <tuple>

namespace seneschal {
using SkillKey=std::tuple<std::string,std::string,unsigned>;
struct CachedSkill {
    SkillDefinition definition;
    std::vector<std::string> missing;
};
struct CachedContent {
    std::map<SkillKey,CachedSkill> skills;
    EffectIndex effects;
    BuffIndex buffs;
    std::size_t localization_files=0;
};
// Single game-thread owner. Borrowed pointers expire at invalidate/reload.
// Generations are process-local; the adapter must invalidate on campaign,
// provider, file or language change before another decision is accepted.
class CatalogueCache {
    std::uint64_t generation_=0;
    std::optional<CachedContent> content_;
    std::map<SkillKey,std::optional<std::string>> names_;
    std::string error_;
public:
    CatalogueCache()=default;
    CatalogueCache(const CatalogueCache&)=delete;
    CatalogueCache& operator=(const CatalogueCache&)=delete;
    std::uint64_t generation() const { return generation_; }
    const std::string& error() const { return error_; }
    void invalidate() {
        content_.reset(); names_.clear(); error_.clear();
        if(generation_==std::numeric_limits<std::uint64_t>::max())
            throw std::runtime_error("Catalogue generation exhausted");
        ++generation_;
    }
    bool reload(const std::vector<Provider>& providers) {
        invalidate();
        try {
            auto m=discover_content(providers);
            // Bound source volume before parsing. Stable trusted files required.
            std::uintmax_t bytes=0; std::size_t count=0;
            for(const auto* list:{&m.heroes,&m.effects,&m.buffs}) {
                for(const auto& f:*list) {
                    auto size=std::filesystem::file_size(f.root/f.relative);
                    if(++count>4096 || size>64*1024*1024-bytes)
                        throw std::runtime_error("Catalogue source budget exceeded");
                    bytes+=size;
                }
            }
            CachedContent next;
            next.effects=build_effect_index(m.effects);
            next.buffs=build_buff_index(m.buffs);
            next.localization_files=m.localization.size();
            for(auto& s:build_catalog(m.heroes)) {
                SkillKey key{s.hero,s.id,s.level};
                CachedSkill skill{std::move(s),{}};
                auto refs=skill.definition.fields.find("effect");
                if(refs!=skill.definition.fields.end()) for(const auto& name:refs->second) {
                    auto e=next.effects.find(name);
                    if(e==next.effects.end()) skill.missing.push_back("effect:"+name);
                    else for(const auto& id:link_buffs(e->second,next.buffs).missing)
                        skill.missing.push_back("buff:"+name+":"+id);
                }
                if(!next.skills.emplace(std::move(key),std::move(skill)).second)
                    throw std::runtime_error("Ambiguous skill identity");
            }
            if(next.skills.empty()) throw std::runtime_error("No supported combat skills");
            content_=std::move(next); return true;
        } catch(const std::exception& e) { error_=e.what(); return false; }
    }
    const CachedContent* current(std::uint64_t generation) const {
        return content_ && generation==generation_ ? &*content_ : nullptr;
    }
    const CachedSkill* skill(std::uint64_t generation,const SkillKey& key) const {
        auto c=current(generation); if(!c) return nullptr;
        auto it=c->skills.find(key); return it==c->skills.end()?nullptr:&it->second;
    }
    // Cache resolved names and misses only within the current generation.
    // Resolver must be trusted, synchronous, main-thread and non-reentrant.
    template<class Resolve>
    std::optional<std::string> name(std::uint64_t generation,const SkillKey& key,Resolve resolve) {
        auto s=skill(generation,key); if(!s) return {};
        auto it=names_.find(key); if(it!=names_.end()) return it->second;
        auto value=localized_name(s->definition,resolve);
        names_.emplace(key,value); return value;
    }
};
} // namespace seneschal

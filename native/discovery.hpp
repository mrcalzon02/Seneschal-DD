#pragma once
#include "buffs.hpp"
#include <set>

namespace seneschal {
struct Provider { std::string id; std::filesystem::path root; };
struct ContentManifest {
    std::vector<ContentFile> heroes, effects, buffs, localization;
};
inline bool ends_with(const std::string& s,const std::string& suffix) {
    return s.size()>=suffix.size() && s.compare(s.size()-suffix.size(),suffix.size(),suffix)==0;
}
inline std::string ascii_lower(std::string s) {
    for(char& c:s) if(c>='A'&&c<='Z') c=static_cast<char>(c-'A'+'a');
    return s;
}
// Explicit enabled providers only, low-to-high priority. Never enumerate mods/
// or DLC roots automatically from the base game. No writes or game execution.
inline ContentManifest discover_content(const std::vector<Provider>& providers) {
    namespace fs=std::filesystem;
    if(providers.empty() || providers.size()>256) throw std::runtime_error("Invalid provider count");
    ContentManifest out; std::set<std::string> ids; std::set<fs::path> roots;
    std::map<std::string,std::string> spelling;
    std::size_t visited=0;
    for(const auto& p:providers) {
        auto root=fs::canonical(p.root);
        if(p.id.empty() || !ids.insert(p.id).second || !roots.insert(root).second || !fs::is_directory(root))
            throw std::runtime_error("Invalid or repeated provider");
        std::vector<fs::path> paths;
        for(const char* dir:{"heroes","monsters","effects","shared","trinkets","items","campaign","localization"}) {
            auto start=root/dir; auto status=fs::symlink_status(start);
            if(!fs::exists(status)) continue;
            if(fs::is_symlink(status)||!fs::is_directory(status)) throw std::runtime_error("Unsafe content directory");
            for(const auto& entry:fs::recursive_directory_iterator(start)) {
                if(++visited>200000) throw std::runtime_error("Content scan limit exceeded");
                if(entry.is_symlink()) throw std::runtime_error("Symlink in content tree");
                if(entry.is_regular_file()) paths.push_back(entry.path().lexically_relative(root));
            }
        }
        std::sort(paths.begin(),paths.end());
        for(const auto& rel:paths) {
            auto s=rel.generic_string(); auto lower=ascii_lower(s);
            auto hero=rel.parent_path().filename().string();
            std::vector<ContentFile>* dest=nullptr;
            if(identifier(hero)&&s=="heroes/"+hero+"/"+hero+".info.darkest") dest=&out.heroes;
            else if(ends_with(s,".effects.darkest")) dest=&out.effects;
            else if(ends_with(s,".buffs.json")) dest=&out.buffs;
            else if(s.rfind("localization/",0)==0 && (ends_with(s,".loc")||ends_with(s,".loc2")||ends_with(s,".string_table.xml"))) dest=&out.localization;
            else if(ends_with(lower,".effects.darkest")||ends_with(lower,".buffs.json")||(ends_with(lower,".info.darkest")&&lower.rfind("heroes/",0)==0)) {
                // An unsupported hero filename or case spelling is not silently ignored.
                throw std::runtime_error("Unsupported content filename: "+s);
            }
            if(!dest) continue;
            auto it=spelling.emplace(lower,s);
            if(!it.second && it.first->second!=s) throw std::runtime_error("Case collision: "+s);
            dest->push_back({p.id,root,rel});
        }
    }
    return out;
}
struct CatalogueAudit {
    std::size_t skills=0,effects=0,buffs=0;
    std::vector<std::string> missing;
};
inline CatalogueAudit audit_content(const ContentManifest& m) {
    auto skills=build_catalog(m.heroes);auto effects=build_effect_index(m.effects);auto buffs=build_buff_index(m.buffs);
    CatalogueAudit a{skills.size(),effects.size(),buffs.size(),{}};
    for(const auto& s:skills) for(const auto& name:link_effects(s,effects).missing)
        a.missing.push_back(s.hero+"/"+s.id+": effect "+name);
    for(const auto& e:effects) for(const auto& id:link_buffs(e.second,buffs).missing)
        a.missing.push_back(e.first+": buff "+id);
    return a;
}
} // namespace seneschal

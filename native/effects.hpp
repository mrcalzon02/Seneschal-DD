#pragma once
#include "catalog.hpp"
#include <cmath>
#include <locale>
#include <sstream>
#include <set>

namespace seneschal {
struct EffectDefinition {
    std::string name, provider, source;
    std::map<std::string,std::vector<std::string>> fields;
};
using EffectIndex=std::map<std::string,EffectDefinition>;
// Keep percentage units explicit. 140% is valid data, not a 100% probability.
struct NumericField { double value; bool percent; };
inline std::optional<NumericField> numeric_field(std::string token) {
    bool percent=!token.empty() && token.back()=='%';
    if(percent) token.pop_back();
    if(token.empty() || token.size()>64 || token.find_first_not_of("0123456789+-.eE")!=std::string::npos) return {};
    std::istringstream in(token); in.imbue(std::locale::classic());
    double value; if(!(in>>value) || !in.eof() || !std::isfinite(value)) return {};
    return NumericField{value,percent};
}
inline std::vector<EffectDefinition> read_effect_file(const ContentFile& f) {
    namespace fs=std::filesystem;
    auto rel=f.relative.generic_string();
    const std::string suffix=".effects.darkest";
    if(f.provider.empty() || f.relative.is_absolute() || rel.size()<=suffix.size() || rel.compare(rel.size()-suffix.size(),suffix.size(),suffix)!=0) throw std::runtime_error("Invalid effect source");
    for(const auto& part:f.relative) if(part==".." || part==".") throw std::runtime_error("Invalid relative path");
    auto root=fs::canonical(f.root), path=fs::canonical(root/f.relative);
    auto a=root.begin(), b=path.begin();
    for(;a!=root.end();++a,++b) if(b==path.end() || *a!=*b) throw std::runtime_error("Effect source escapes root");
    if(!fs::is_regular_file(path) || fs::file_size(path)>4*1024*1024) throw std::runtime_error("Invalid effect file");
    std::ifstream in(path); if(!in) throw std::runtime_error("Cannot read effect file");
    std::vector<EffectDefinition> out; std::string line;
    while(std::getline(in,line)) {
        if(line.size()>65536) throw std::runtime_error("Oversized effect record");
        auto first=line.find_first_not_of(" \t\r");
        if(first==std::string::npos || line[first]=='#' || line.compare(first,2,"//")==0) continue;
        auto tokens=catalog_tokens(line);
        if(tokens.empty() || tokens[0]!="effect:") throw std::runtime_error("Unsupported effect record");
        EffectDefinition d{"",f.provider,rel,{}}; std::string field;
        for(std::size_t i=1;i<tokens.size();++i) {
            const auto& t=tokens[i];
            if(t.size()>1 && t[0]=='.' && identifier(t.substr(1)) && !(t[1]>='0'&&t[1]<='9')) {
                field=t.substr(1); if(!d.fields.emplace(field,std::vector<std::string>{}).second) throw std::runtime_error("Duplicate effect field");
            } else { if(field.empty()) throw std::runtime_error("Value without field"); d.fields.at(field).push_back(t); }
        }
        auto name=d.fields.find("name");
        if(name==d.fields.end() || name->second.size()!=1 || name->second[0].empty() || name->second[0].size()>256) throw std::runtime_error("Missing effect identity");
        d.name=name->second[0]; out.push_back(std::move(d));
    }
    if(in.bad()) throw std::runtime_error("Effect read failed");
    return out;
}
inline EffectIndex build_effect_index(const std::vector<ContentFile>& ordered) {
    std::map<std::string,ContentFile> effective;
    for(const auto& f:ordered) effective.insert_or_assign(f.relative.generic_string(),f);
    EffectIndex out;
    for(const auto& kv:effective) for(auto& d:read_effect_file(kv.second)) {
        auto name=d.name;
        if(!out.emplace(name,std::move(d)).second) throw std::runtime_error("Ambiguous effect name: "+name);
    }
    return out;
}
struct EffectLinks {
    std::vector<EffectDefinition> resolved;
    std::vector<std::string> missing;
    bool complete() const { return missing.empty(); }
};
inline EffectLinks link_effects(const SkillDefinition& skill,const EffectIndex& index) {
    EffectLinks links;
    auto refs=skill.fields.find("effect"); if(refs==skill.fields.end()) return links;
    for(const auto& name:refs->second) {
        auto it=index.find(name);
        if(it==index.end()) links.missing.push_back(name); else links.resolved.push_back(it->second);
    }
    return links;
}
inline std::optional<NumericField> effect_number(const EffectDefinition& e,const std::string& field) {
    auto it=e.fields.find(field);
    if(it==e.fields.end() || it->second.size()!=1) return {};
    return numeric_field(it->second[0]);
}
} // namespace seneschal

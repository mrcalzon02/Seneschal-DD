#pragma once
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace seneschal {
// Resolved file list is supplied by the trusted active-content adapter, in
// low-to-high precedence. Only hero info files are supported in this pass.
struct ContentFile { std::string provider; std::filesystem::path root, relative; };
struct SkillDefinition {
    std::string hero, id, provider, source;
    unsigned level;
    std::map<std::string,std::vector<std::string>> fields;
    std::string name_key() const { return "combat_skill_name_"+hero+"_"+id; }
};
inline bool identifier(const std::string& s) {
    if(s.empty() || s.size()>128) return false;
    for(unsigned char c:s) if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-')) return false;
    return true;
}
inline std::vector<std::string> catalog_tokens(const std::string& line) {
    std::vector<std::string> out; std::size_t i=0;
    while(i<line.size()) {
        if(line[i]==' '||line[i]=='\t'||line[i]=='\r') { ++i; continue; }
        if(line[i]=='#'||(line[i]=='/'&&i+1<line.size()&&line[i+1]=='/')) break;
        std::string token;
        if(line[i]=='"') {
            ++i; auto end=line.find('"',i); if(end==std::string::npos) throw std::runtime_error("Unterminated quote");
            token=line.substr(i,end-i); i=end+1;
        } else { auto start=i; while(i<line.size()&&line[i]!=' '&&line[i]!='\t'&&line[i]!='\r') ++i; token=line.substr(start,i-start); }
        out.push_back(std::move(token));
    }
    return out;
}
inline std::vector<SkillDefinition> read_hero_file(const ContentFile& f) {
    namespace fs=std::filesystem;
    const auto rel=f.relative.generic_string();
    if(f.provider.empty()||f.relative.is_absolute()) throw std::runtime_error("Invalid source");
    const auto hero=f.relative.parent_path().filename().string();
    if(!identifier(hero)||rel!="heroes/"+hero+"/"+hero+".info.darkest") throw std::runtime_error("Unsupported hero path");
    auto root=fs::canonical(f.root), path=fs::canonical(root/f.relative);
    auto a=root.begin(), b=path.begin(); for(;a!=root.end();++a,++b) if(b==path.end()||*a!=*b) throw std::runtime_error("Source escapes root");
    if(!fs::is_regular_file(path)||fs::file_size(path)>4*1024*1024) throw std::runtime_error("Invalid hero file");
    std::ifstream in(path); if(!in) throw std::runtime_error("Cannot read hero file");
    std::vector<SkillDefinition> result; std::string line;
    while(std::getline(in,line)) {
        if(line.size()>65536) throw std::runtime_error("Oversized record");
        auto first=line.find_first_not_of(" \t\r");
        if(first==std::string::npos || line.compare(first,13,"combat_skill:")!=0) continue;
        auto tokens=catalog_tokens(line); if(tokens.empty()||tokens[0]!="combat_skill:") throw std::runtime_error("Invalid skill record");
        SkillDefinition d{hero,"",f.provider,rel,0,{}}; std::string field;
        for(std::size_t i=1;i<tokens.size();++i) {
            auto& t=tokens[i];
            if(t.size()>1&&t[0]=='.'&&identifier(t.substr(1))&&!(t[1]>='0'&&t[1]<='9')) {
                field=t.substr(1); if(!d.fields.emplace(field,std::vector<std::string>{}).second) throw std::runtime_error("Duplicate field");
            } else { if(field.empty()) throw std::runtime_error("Value without field"); d.fields.at(field).push_back(t); }
        }
        auto one=[&](const char* k)->std::string { auto it=d.fields.find(k); if(it==d.fields.end()||it->second.size()!=1) throw std::runtime_error("Missing skill identity"); return it->second[0]; };
        d.id=one("id"); auto lev=one("level");
        if(!identifier(d.id)||lev.size()!=1||lev[0]<'0'||lev[0]>'9') throw std::runtime_error("Unsupported skill identity");
        d.level=static_cast<unsigned>(lev[0]-'0');
        if(std::any_of(result.begin(),result.end(),[&](const auto& old){return old.id==d.id&&old.level==d.level;})) throw std::runtime_error("Duplicate skill level");
        result.push_back(std::move(d));
    }
    if(in.bad()) throw std::runtime_error("Hero read failed");
    return result;
}
inline std::vector<SkillDefinition> build_catalog(const std::vector<ContentFile>& ordered) {
    // Whole-file override, not speculative record merging. Host must establish
    // actual effective game file order; do not infer it from folder names.
    std::map<std::string,ContentFile> effective;
    for(const auto& f:ordered) effective.insert_or_assign(f.relative.generic_string(),f);
    std::vector<SkillDefinition> result;
    for(const auto& kv:effective) { auto rows=read_hero_file(kv.second); result.insert(result.end(),rows.begin(),rows.end()); }
    return result;
}
// Resolver must run on the authorized game thread. Text is display data only.
template<class Resolve> std::optional<std::string> localized_name(const SkillDefinition& d,Resolve resolve) {
    auto key=d.name_key(); auto text=resolve(key);
    if(!text||text->empty()||text->size()>4096||text->find(key)!=std::string::npos||text->find("error_not_localized")!=std::string::npos) return {};
    return text;
}
} // namespace seneschal

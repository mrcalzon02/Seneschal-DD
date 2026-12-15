#pragma once
#include "discovery.hpp"
#include <ostream>

namespace seneschal {
// Developer diagnostic only. Reports are intentionally escaped plain text.
inline std::string audit_text(const std::string& s) {
    std::string out;
    for(unsigned char c:s) {
        if(c<32 || c==127) { const char* hex="0123456789abcdef"; out+="\\x";out+=hex[c>>4];out+=hex[c&15]; }
        else out+=static_cast<char>(c);
    }
    return out;
}
inline int run_content_audit(const std::vector<std::string>& args,std::ostream& out) {
    if(args.size()==1 && args[0]=="--help") {
        out<<"Usage: sen_content_audit PROVIDER ROOT [PROVIDER ROOT ...]\n"
           <<"Supply enabled providers in low-to-high priority order. Read-only; no game launch.\n";
        return 0;
    }
    if(args.empty() || args.size()%2 || args.size()>512) { out<<"ERROR: expected provider/root pairs; see --help\n";return 2; }
    std::vector<Provider> providers;
    for(std::size_t i=0;i<args.size();i+=2) {
        if(!identifier(args[i]) || args[i+1].empty()) { out<<"ERROR: invalid provider ID or root\n";return 2; }
        providers.push_back({args[i],std::filesystem::u8path(args[i+1])});
    }
    out<<"SENESCHAL CONTENT AUDIT v1\nScope: supported definitions only; supplied precedence; localization inventory only\n";
    try {
        auto m=discover_content(providers);
        out<<"Providers: "<<providers.size()<<'\n';
        for(const auto& p:providers) out<<"Provider: "<<audit_text(p.id)<<'\n';
        out<<"Files: hero="<<m.heroes.size()<<" effect="<<m.effects.size()<<" buff="<<m.buffs.size()<<" localization="<<m.localization.size()<<'\n';
        // Inspect effective files separately so one malformed file does not
        // conceal other parser failures. Do not infer dependencies from a partial index.
        std::size_t failures=0;
        auto inspect=[&](const auto& files,auto read){
            std::map<std::string,ContentFile> effective;
            for(const auto& f:files) effective.insert_or_assign(f.relative.generic_string(),f);
            for(const auto& entry:effective) {
                const auto& f=entry.second;
                try { (void)read(f); }
                catch(const std::exception& e) {
                    ++failures;
                    if(failures<=50) out<<"PARSE ERROR: "<<audit_text(f.provider)<<'/'<<audit_text(entry.first)<<": "<<audit_text(e.what())<<'\n';
                }
            }
        };
        inspect(m.heroes,read_hero_file);inspect(m.effects,read_effect_file);inspect(m.buffs,read_buff_file);
        if(failures) { out<<"INCOMPLETE: "<<failures<<" file failures; dependency audit skipped\n";return 3; }
        if(m.heroes.empty()) { out<<"INCOMPLETE: no supported hero files discovered\n";return 3; }
        auto a=audit_content(m);
        out<<"Definitions: skills="<<a.skills<<" effects="<<a.effects<<" buffs="<<a.buffs<<'\n';
        if(!a.skills) { out<<"INCOMPLETE: no supported combat skill records\n";return 3; }
        for(std::size_t i=0;i<std::min<std::size_t>(a.missing.size(),50);++i) out<<"MISSING: "<<audit_text(a.missing[i])<<'\n';
        out<<"Missing references: "<<a.missing.size()<<'\n';
        if(!a.missing.empty()) { out<<"INCOMPLETE: unresolved references\n";return 4; }
        out<<"PASS: supported catalogue references only; not game compatibility or activation proof\n";return 0;
    } catch(const std::exception& e) { out<<"INCOMPLETE: "<<audit_text(e.what())<<'\n';return 3; }
}
} // namespace seneschal

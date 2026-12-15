#pragma once
#include "effects.hpp"
#include <iterator>
#include <string_view>

namespace seneschal {
// Small strict JSON reader for the catalogue. Preserve unknown nested fields.
struct JsonValue {
    enum class Type { null, boolean, number, string, array, object };
    Type type=Type::null;
    std::string text;
    std::vector<JsonValue> array;
    std::map<std::string,JsonValue> object;
};
class CatalogJson {
    std::string_view s_; std::size_t i_=0, nodes_=0;
    [[noreturn]] static void fail() { throw std::runtime_error("Invalid or unsupported catalogue JSON"); }
    void ws() { while(i_<s_.size() && (s_[i_]==' '||s_[i_]=='\t'||s_[i_]=='\r'||s_[i_]=='\n')) ++i_; }
    bool take(char c) { ws(); if(i_<s_.size()&&s_[i_]==c){++i_;return true;} return false; }
    static bool digit(char c){return c>='0'&&c<='9';}
    std::string str() {
        if(!take('"')) fail();
        std::string out;
        while(i_<s_.size()) {
            unsigned char c=s_[i_++];
            if(c=='"') return out;
            if(c<32) fail();
            if(c=='\\') {
                if(i_==s_.size()) fail();
                char e=s_[i_++];
                switch(e){case '"':case '\\':case '/':c=e;break;case 'b':c='\b';break;case 'f':c='\f';break;case 'n':c='\n';break;case 'r':c='\r';break;case 't':c='\t';break;default:fail();}
            }
            out.push_back(static_cast<char>(c)); if(out.size()>65536) fail();
        }
        fail();
    }
    JsonValue value(unsigned depth) {
        ws(); if(depth>32 || ++nodes_>200000 || i_==s_.size()) fail();
        JsonValue v;
        if(take('{')) {
            v.type=JsonValue::Type::object;
            if(!take('}')) { do { auto key=str(); if(!take(':')) fail(); if(!v.object.emplace(key,value(depth+1)).second) fail(); } while(take(',')); if(!take('}')) fail(); }
        } else if(take('[')) {
            v.type=JsonValue::Type::array;
            if(!take(']')) { do { v.array.push_back(value(depth+1)); } while(take(',')); if(!take(']')) fail(); }
        } else if(s_[i_]=='"') { v.type=JsonValue::Type::string; v.text=str(); }
        else if(s_.substr(i_,4)=="null") { i_+=4; }
        else if(s_.substr(i_,4)=="true" || s_.substr(i_,5)=="false") { v.type=JsonValue::Type::boolean; auto n=s_[i_]=='t'?4:5; v.text=std::string(s_.substr(i_,n));i_+=n; }
        else {
            auto begin=i_; if(s_[i_]=='-') ++i_;
            if(i_==s_.size()||!digit(s_[i_])) fail();
            if(s_[i_]=='0') ++i_; else while(i_<s_.size()&&digit(s_[i_])) ++i_;
            if(i_<s_.size()&&s_[i_]=='.') { ++i_;auto start=i_;while(i_<s_.size()&&digit(s_[i_])) ++i_;if(start==i_) fail(); }
            if(i_<s_.size()&&(s_[i_]=='e'||s_[i_]=='E')) { ++i_;if(i_<s_.size()&&(s_[i_]=='+'||s_[i_]=='-')) ++i_;auto start=i_;while(i_<s_.size()&&digit(s_[i_])) ++i_;if(start==i_) fail(); }
            v.type=JsonValue::Type::number;v.text=std::string(s_.substr(begin,i_-begin));if(!numeric_field(v.text)) fail();
        }
        return v;
    }
public:
    explicit CatalogJson(std::string_view s):s_(s){}
    JsonValue parse(){auto v=value(0);ws();if(i_!=s_.size()) fail();return v;}
};
struct BuffDefinition { std::string id,provider,source,stat,subtype,rule; double amount; JsonValue raw; };
using BuffIndex=std::map<std::string,BuffDefinition>;
inline const JsonValue& json_field(const JsonValue& v,const char* key,JsonValue::Type type){
    auto it=v.object.find(key);if(v.type!=JsonValue::Type::object||it==v.object.end()||it->second.type!=type) throw std::runtime_error("Missing or mistyped buff field");return it->second;
}
inline std::vector<BuffDefinition> read_buff_file(const ContentFile& f){
    namespace fs=std::filesystem;auto rel=f.relative.generic_string();const std::string suffix=".buffs.json";
    if(f.provider.empty()||f.relative.is_absolute()||rel.size()<=suffix.size()||rel.compare(rel.size()-suffix.size(),suffix.size(),suffix)!=0) throw std::runtime_error("Invalid buff source");
    for(const auto& p:f.relative) if(p==".."||p==".") throw std::runtime_error("Invalid buff path");
    auto root=fs::canonical(f.root),path=fs::canonical(root/f.relative);auto a=root.begin(),b=path.begin();
    for(;a!=root.end();++a,++b) if(b==path.end()||*a!=*b) throw std::runtime_error("Buff path escapes root");
    if(!fs::is_regular_file(path)||fs::file_size(path)>4*1024*1024) throw std::runtime_error("Invalid buff file");
    std::ifstream in(path,std::ios::binary);if(!in) throw std::runtime_error("Cannot read buff file");
    std::string bytes((std::istreambuf_iterator<char>(in)),{});if(in.bad()||bytes.size()>4*1024*1024) throw std::runtime_error("Buff read failed");
    auto doc=CatalogJson(bytes).parse();auto& rows=json_field(doc,"buffs",JsonValue::Type::array);std::vector<BuffDefinition> out;
    for(const auto& row:rows.array){
        auto str=[&](const char* k){return json_field(row,k,JsonValue::Type::string).text;};
        auto amount=numeric_field(json_field(row,"amount",JsonValue::Type::number).text);
        BuffDefinition d{str("id"),f.provider,rel,str("stat_type"),str("stat_sub_type"),str("rule_type"),amount->value,row};
        if(!identifier(d.id)||d.stat.empty()||d.rule.empty()) throw std::runtime_error("Invalid buff identity");
        json_field(row,"is_false_rule",JsonValue::Type::boolean);json_field(row,"rule_data",JsonValue::Type::object);
        out.push_back(std::move(d));
    }return out;
}
inline BuffIndex build_buff_index(const std::vector<ContentFile>& ordered){
    std::map<std::string,ContentFile> effective;for(const auto& f:ordered) effective.insert_or_assign(f.relative.generic_string(),f);
    BuffIndex out;for(const auto& kv:effective)for(auto& d:read_buff_file(kv.second)){auto id=d.id;if(!out.emplace(id,std::move(d)).second) throw std::runtime_error("Ambiguous buff ID: "+id);}return out;
}
struct BuffLinks { std::vector<std::string> resolved,missing; bool complete()const{return missing.empty();} };
inline BuffLinks link_buffs(const EffectDefinition& effect,const BuffIndex& index){
    BuffLinks result;auto it=effect.fields.find("buff_ids");if(it==effect.fields.end())return result;
    for(const auto& id:it->second) (index.count(id)?result.resolved:result.missing).push_back(id);
    return result;
}
} // namespace seneschal

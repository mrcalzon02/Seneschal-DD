#include "buffs.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("sen-buffs-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));auto rel=fs::path("shared/buffs/astral.buffs.json");
    auto write=[&](const char* provider,const fs::path& p,const std::string& data){auto dest=dir/provider/p;fs::create_directories(dest.parent_path());std::ofstream(dest)<<data;};
    const std::string row=R"({"buffs":[{"id":"astral_mark","stat_type":"resistance","stat_sub_type":"bleed","amount":-0.25,"rule_type":"always","is_false_rule":false,"rule_data":{"float":0,"string":""},"custom":[true,null,2]}]})";
    write("base",rel,row);auto mod=row;mod.replace(mod.find("-0.25"),5,"-0.5");write("mod",rel,mod);
    auto idx=build_buff_index({{"base",dir/"base",rel},{"mod",dir/"mod",rel}});CHECK(idx.size()==1);
    auto& b=idx.at("astral_mark");CHECK(b.amount==-.5);CHECK(b.provider=="mod");CHECK(b.raw.object.at("custom").array.size()==3);
    EffectDefinition e{"Mark","mod","test",{{"buff_ids",{"astral_mark","unknown"}}}};
    auto links=link_buffs(e,idx);CHECK(!links.complete());CHECK(links.resolved.size()==1);CHECK(links.missing[0]=="unknown");
    e.fields.at("buff_ids").pop_back();CHECK(link_buffs(e,idx).complete());
    auto other=fs::path("shared/buffs/other.buffs.json");write("mod",other,row);
    bool bad=false;try{build_buff_index({{"mod",dir/"mod",rel},{"mod",dir/"mod",other}});}catch(const std::exception&){bad=true;}CHECK(bad);
    for(auto text:{"{\"a\":1,\"a\":2}","[01]","[1,]","true false","[1e999]","[1.]","\"\\u0041\""}){bad=false;try{CatalogJson(text).parse();}catch(const std::exception&){bad=true;}CHECK(bad);}
    CHECK(CatalogJson(" [ -2.5e-1, false, null, \"x\\\"y\" ] ").parse().array.size()==4);
    bad=false;try{read_buff_file({"mod",dir/"mod","../base/shared/buffs/astral.buffs.json"});}catch(const std::exception&){bad=true;}CHECK(bad);
    fs::remove_all(dir);std::cout<<"buff catalogue fixtures passed\n";
}

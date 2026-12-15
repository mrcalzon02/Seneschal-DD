#include "discovery.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("sen-discovery-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    auto write=[&](const fs::path& p,const std::string& data){auto dest=dir/p;fs::create_directories(dest.parent_path());std::ofstream(dest)<<data;};
    write("base/heroes/astral/astral.info.darkest","combat_skill: .id star .level 0 .effect Mark\n");
    write("base/effects/a.effects.darkest","effect: .name Mark .buff_ids absent\n");
    write("base/mods/disabled/heroes/no/no.info.darkest","not valid");
    write("mod/heroes/astral/astral.info.darkest","combat_skill: .id nova .level 0 .effect Mark\n");
    write("mod/localization/english.loc2","fixture only");
    auto m=discover_content({{"base",dir/"base"},{"mod",dir/"mod"}});
    CHECK(m.heroes.size()==2);CHECK(m.effects.size()==1);CHECK(m.localization.size()==1);
    auto a=audit_content(m);CHECK(a.skills==1);CHECK(a.effects==1);CHECK(a.buffs==0);CHECK(a.missing.size()==1);CHECK(a.missing[0]=="Mark: buff absent");
    CHECK(build_catalog(m.heroes)[0].id=="nova");
    bool bad=false;try{discover_content({{"base",dir/"base"},{"base",dir/"mod"}});}catch(const std::exception&){bad=true;}CHECK(bad);
    write("mod/effects/A.effects.darkest","effect: .name Mark\n");
    bad=false;try{discover_content({{"base",dir/"base"},{"mod",dir/"mod"}});}catch(const std::exception&){bad=true;}CHECK(bad);
    fs::remove_all(dir);std::cout<<"content discovery fixtures passed\n";
}

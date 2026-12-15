#include "catalog_cache.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("sen-cache-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    auto write=[&](const fs::path& p,const std::string& data){auto dest=dir/p;fs::create_directories(dest.parent_path());std::ofstream(dest)<<data;};
    const auto hero="heroes/astral/astral.info.darkest";
    write(hero,"combat_skill: .id nova .level 0 .effect Mark\ncombat_skill: .id heal .level 0\n");
    write("effects/a.effects.darkest","effect: .name Mark .buff_ids absent\n");
    CatalogueCache cache; CHECK(!cache.current(0));
    CHECK(cache.reload({{"base",dir}})); auto g=cache.generation();
    CHECK(cache.current(g)->skills.size()==2);
    SkillKey nova{"astral","nova",0}, heal{"astral","heal",0};
    CHECK(cache.skill(g,nova)->missing==std::vector<std::string>{"buff:Mark:absent"});
    CHECK(cache.skill(g,heal)->missing.empty());
    CHECK(!cache.skill(g,{"astral","nova",1}));
    unsigned calls=0;
    auto resolve=[&](const std::string& key)->std::optional<std::string>{++calls;return key.find("nova")!=std::string::npos?std::optional<std::string>("Nova"):std::nullopt;};
    CHECK(cache.name(g,nova,resolve)=="Nova");CHECK(cache.name(g,nova,resolve)=="Nova");
    CHECK(!cache.name(g,heal,resolve));CHECK(!cache.name(g,heal,resolve));CHECK(calls==2);
    // Cached lookups do not touch disk; host must signal changes.
    fs::remove(dir/hero);CHECK(cache.skill(g,nova));
    CHECK(!cache.reload({{"base",dir}}));CHECK(!cache.current(g));CHECK(!cache.current(cache.generation()));CHECK(!cache.error().empty());
    CHECK(!cache.name(g,nova,resolve));CHECK(calls==2);
    write(hero,"combat_skill: .id nova .level 0 .effect Missing\n");
    CHECK(cache.reload({{"base",dir}}));auto newer=cache.generation();CHECK(newer>g);CHECK(!cache.skill(g,nova));
    CHECK(cache.skill(newer,nova)->missing==std::vector<std::string>{"effect:Missing"});
    CHECK(cache.name(newer,nova,resolve)=="Nova");CHECK(calls==3);
    cache.invalidate();CHECK(!cache.current(newer));CHECK(!cache.current(cache.generation()));
    fs::remove_all(dir);std::cout<<"catalogue cache fixtures passed\n";
}

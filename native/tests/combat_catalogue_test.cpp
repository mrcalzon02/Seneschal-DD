#include "combat_catalogue.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
enum class Scene { combat, loot };
enum class Kind { combat_skill, move_room };
struct Action { std::uint64_t id,actor,target; Kind kind; unsigned slot; };
struct Snapshot { std::uint64_t session,revision,turn; Scene scene; bool stable; std::vector<Action> legal; };
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("sen-combat-catalogue-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    auto write=[&](const fs::path& p,const std::string& data){auto dest=dir/p;fs::create_directories(dest.parent_path());std::ofstream(dest)<<data;};
    write("heroes/astral/astral.info.darkest","combat_skill: .id nova .level 0 .effect Mark\ncombat_skill: .id heal .level 0\ncombat_skill: .id unknown .level 0 .effect Missing\n");
    write("effects/a.effects.darkest","effect: .name Mark\n");
    CatalogueCache cache; CHECK(cache.reload({{"base",dir}})); auto g=cache.generation();
    Snapshot s{12,3,2,Scene::combat,true,{{101,10,20,Kind::combat_skill,1},{102,10,11,Kind::combat_skill,2}}};
    CombatFrame f{12,3,2,10,{{10,Side::party,10,20,1,50},{11,Side::party,5,20,2,0},{20,Side::enemy,4,10,1,{}}},{{102,Intent::heal},{101,Intent::damage}}};
    SkillKey nova{"astral","nova",0}, heal{"astral","heal",0};
    std::vector<SkillBinding> bindings{{102,heal,true},{101,nova,true}};
    auto req=bind_combat(cache,g,s,f,bindings); CHECK(req); CHECK(req->features.ids==std::vector<std::uint64_t>({101,102}));
    CHECK(bound_current(*req,cache,s,f,bindings));
    auto bad=bindings; bad[0].mechanics_supported=false; CHECK(!bind_combat(cache,g,s,f,bad));
    bad=bindings;bad[0].key={"astral","unknown",0}; CHECK(!bind_combat(cache,g,s,f,bad));
    bad=bindings;bad[0].key={"astral","heal",1}; CHECK(!bind_combat(cache,g,s,f,bad));
    bad=bindings;bad[0].capability=101; CHECK(!bind_combat(cache,g,s,f,bad));
    bad=bindings;bad.pop_back(); CHECK(!bind_combat(cache,g,s,f,bad));
    bad=bindings;bad[0].key=nova; CHECK(!bound_current(*req,cache,s,f,bad));
    auto changed=s;changed.legal[0].slot=2; CHECK(!bind_combat(cache,g,changed,f,bindings));
    changed=s;changed.legal[0].target=11; CHECK(!bound_current(*req,cache,changed,f,bindings));
    changed=s;std::reverse(changed.legal.begin(),changed.legal.end()); CHECK(!bound_current(*req,cache,changed,f,bindings));
    auto frame=f;frame.units[1].hp=6; CHECK(!bound_current(*req,cache,s,frame,bindings));
    changed=s;changed.revision++;frame=f;frame.revision++;CHECK(!bound_current(*req,cache,changed,frame,bindings));
    CatalogueCache other;CHECK(other.reload({{"base",dir}})); CHECK(!bound_current(*req,other,s,f,bindings));
    CHECK(cache.reload({{"base",dir}}));CHECK(!bound_current(*req,cache,s,f,bindings));
    CHECK(bind_combat(cache,cache.generation(),s,f,bindings));
    fs::remove_all(dir);std::cout<<"combat catalogue binding fixtures passed\n";
}

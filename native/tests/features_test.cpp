#include "features.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <limits>
using namespace seneschal;
#define CHECK(x) do { if(!(x)) { std::cerr << "failed line " << __LINE__ << '\n'; std::exit(1); } } while(0)
// Fixture has the same field shape as the bridge Snapshot/Action.
enum class Scene { combat, loot };
enum class Kind { combat_skill, move_room };
struct Action { std::uint64_t id,actor,target; Kind kind; unsigned slot; };
struct Snapshot { std::uint64_t session,revision,turn; Scene scene; bool stable; std::vector<Action> legal; };
int main() {
    Snapshot s{12,3,2,Scene::combat,true,{{101,10,20,Kind::combat_skill,1},{102,10,11,Kind::combat_skill,2}}};
    CombatFrame f{12,3,2,10,{{10,Side::party,10,20,1,50},{11,Side::party,5,20,2,0},{20,Side::enemy,4,10,1,{}}},{{102,Intent::heal},{101,Intent::damage}}};
    auto e=encode_combat(s,f); CHECK(e); CHECK(e->ids==std::vector<std::uint64_t>({101,102}));
    CHECK(e->rows[0][actor_hp]==.5f); CHECK(e->rows[0][target_hp]==.4f); CHECK(e->rows[1][target_hp]==.25f);
    CHECK(e->rows[0][target_stress_known]==0); CHECK(e->rows[1][target_stress_known]==1); CHECK(e->rows[1][target_stress]==0);
    CHECK(e->rows[0][skill_damage]==1); CHECK(e->rows[1][skill_heal]==1); CHECK(e->rows[0][target_enemy]==1);
    CHECK(e->rows[0][party_mean_hp]==.375f); CHECK(e->rows[0][enemy_mean_hp]==.4f);
    auto bad=f; bad.revision++; CHECK(!encode_combat(s,bad)); bad=f; bad.session++; CHECK(!encode_combat(s,bad));
    bad=f; bad.units[0].max_hp=0; CHECK(!encode_combat(s,bad)); bad=f; bad.units[0].hp=21; CHECK(!encode_combat(s,bad));
    bad=f; bad.units[0].rank=0; CHECK(!encode_combat(s,bad)); bad=f; bad.units[0].stress=201; CHECK(!encode_combat(s,bad));
    bad=f; bad.units[1].id=10; CHECK(!encode_combat(s,bad)); bad=f; bad.units.pop_back(); CHECK(!encode_combat(s,bad));
    bad=f; bad.skills[0].capability=101; CHECK(!encode_combat(s,bad)); bad=f; bad.skills.pop_back(); CHECK(!encode_combat(s,bad));
    bad=f; bad.active_actor=20; CHECK(!encode_combat(s,bad));
    auto stale=s; stale.stable=false; CHECK(!encode_combat(stale,f)); stale=s; stale.legal[0].kind=Kind::move_room; CHECK(!encode_combat(stale,f));
    stale=s; stale.legal[0].id=102; CHECK(!encode_combat(stale,f));
    LinearProbe p{}; p.weights[skill_heal]=2; p.weights[target_hp]=-1; p.hold=0;
    auto scores=score_probe(*e,p); CHECK(scores); CHECK(scores->size()==3); CHECK((*scores)[2]==1.75f); CHECK((*scores)[1]<0);
    auto corrupt=*e; corrupt.rows[0][actor_hp]=std::numeric_limits<float>::quiet_NaN(); CHECK(!score_probe(corrupt,p));
    auto badp=p; badp.hold=std::numeric_limits<float>::infinity(); CHECK(!score_probe(*e,badp));
    corrupt=*e; corrupt.ids[1]=corrupt.ids[0]; CHECK(!score_probe(corrupt,p));
    // Maximum menu fixture; timings measure only encoding and linear scores.
    s.legal.clear(); f.skills.clear();
    for(unsigned i=1;i<=256;++i) { s.legal.push_back({i,10,20,Kind::combat_skill,1}); f.skills.push_back({i,Intent::damage}); }
    constexpr int repeats=1000;
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<repeats;++i) { auto x=encode_combat(s,f); CHECK(x); auto y=score_probe(*x,p); CHECK(y && y->size()==257); }
    auto micros=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/repeats;
    std::cout << "combat feature tests passed; " << feature_count << " features/action; 256-action encode+linear mean " << micros << " us\n";
}

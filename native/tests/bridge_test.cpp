#include "bridge.hpp"
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if (!(x)) { std::cerr << "failed line " << __LINE__ << '\n'; std::exit(1); } } while (0)
int main() {
    const Action attack{1,7,8,Kind::combat_skill,1}, move{2,0,22,Kind::move_room,0}, loot{3,0,33,Kind::collect_loot,0};
    Snapshot s{10,1,5,20,Scene::combat,true,{attack}};
    BridgeGate g(10);
    CHECK(!g.play()); CHECK(g.observe(s)); CHECK(g.play());
    auto t=*g.propose();
    BridgeGate other(11); auto os=s; os.session=11; CHECK(other.observe(os)); CHECK(other.play()); CHECK(!other.dispatch(t,1));
    CHECK(!g.dispatch(t,99)); g.guidance_changed(); CHECK(!g.dispatch(t,1));
    auto c=*g.dispatch(*g.propose(),1); CHECK(!g.dispatch(t,1)); g.takeover(); CHECK(!g.human_input());
    Snapshot next{10,2,6,20,Scene::dungeon,true,{move}};
    CHECK(!g.settle({c.id,11,attack,true,true,next})); CHECK(!g.human_input());
    CHECK(!g.settle({c.id,10,attack,false,true,next})); CHECK(!g.human_input());
    CHECK(g.settle({c.id,10,attack,true,true,next})); CHECK(g.human_input());
    CHECK(g.handback(next)); CHECK(g.play());
    c=*g.dispatch(*g.propose(),2);
    Snapshot wrong{10,3,6,21,Scene::dungeon,true,{move}};
    CHECK(!g.settle({c.id,10,move,true,true,wrong})); CHECK(g.uncertain()); CHECK(!g.play());
    g.takeover(); CHECK(g.human_input()); CHECK(!g.handback(wrong)); CHECK(g.reconcile(wrong)); CHECK(g.handback(wrong)); CHECK(g.play());
    c=*g.dispatch(*g.propose(),2);
    Snapshot arrived{10,4,6,22,Scene::loot,true,{loot}};
    CHECK(g.settle({c.id,10,move,true,true,arrived}));
    c=*g.dispatch(*g.propose(),3); Snapshot unchanged{10,5,6,22,Scene::loot,true,{loot}};
    CHECK(!g.settle({c.id,10,loot,true,true,unchanged})); CHECK(g.uncertain());
    g.takeover(); Snapshot taken{10,5,6,22,Scene::loot,true,{}}; CHECK(g.reconcile(taken)); CHECK(g.handback(taken)); CHECK(g.play());
    auto changed=taken; changed.room=23; CHECK(!g.observe(changed)); CHECK(!g.play()); CHECK(!g.propose());
    auto foreign=taken; foreign.session=11; CHECK(!g.observe(foreign)); CHECK(!g.play());
    auto duplicate=arrived; duplicate.revision=6; duplicate.legal.push_back(loot); CHECK(!g.observe(duplicate));
    auto invalid=arrived; invalid.revision=6; invalid.legal={attack}; CHECK(!g.observe(invalid));
    auto unstable=taken; unstable.revision=6; unstable.stable=false; CHECK(!g.observe(unstable));
    CHECK(g.observe(taken)); CHECK(g.play()); CHECK(!g.dispatch(*g.propose(),3));
    // Positive loot confirmation and rejection of mismatched action evidence.
    BridgeGate l(10); CHECK(l.observe(arrived)); CHECK(l.play()); c=*l.dispatch(*l.propose(),3);
    CHECK(l.settle({c.id,10,loot,true,true,taken}));
    BridgeGate m(10); CHECK(m.observe(s)); CHECK(m.play()); c=*m.dispatch(*m.propose(),1);
    CHECK(!m.settle({c.id,10,move,true,true,next})); CHECK(m.uncertain());
    std::cout << "native bridge scenarios passed\n";
}

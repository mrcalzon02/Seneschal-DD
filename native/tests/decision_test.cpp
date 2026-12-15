#include "decision.hpp"
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if (!(x)) { std::cerr << "failed line " << __LINE__ << '\n'; std::exit(1); } } while (0)
int main() {
    const Action attack{7,1,2,Kind::combat_skill,1};
    Snapshot s{12,1,1,1,Scene::combat,true,{attack}};
    CHECK(parse_choice("7\nAttack the threat.",s)->capability==7);
    for (auto bad:{"7", "7\n", "07\nAttack", "-7\nAttack", "+7\nAttack", "8\nAttack", "7\nAttack\nAgain", "7\n\tAttack", "18446744073709551616\nAttack", "7x\nAttack"}) CHECK(!parse_choice(bad,s));
    CHECK(!parse_choice("7\n"+std::string(401,'a'),s));
    auto dup=s; dup.legal.push_back(attack); CHECK(!parse_choice("7\nAttack",dup));
    auto unstable=s; unstable.stable=false; CHECK(!parse_choice("7\nAttack",unstable));
    BridgeGate g(12); CHECK(g.observe(s)); CHECK(g.play());
    DecisionRequest request{*g.propose(),s};
    auto mismatch=request; mismatch.snapshot.revision=2; CHECK(!accept_choice(g,mismatch,"7\nAttack"));
    g.guidance_changed(); CHECK(!accept_choice(g,request,"7\nAttack"));
    request={*g.propose(),s}; g.takeover(); CHECK(!accept_choice(g,request,"7\nAttack"));
    CHECK(g.handback(s)); CHECK(g.play()); request={*g.propose(),s};
    CHECK(!accept_choice(g,request,"8\nAttack"));
    CHECK(accept_choice(g,request,"7\nAttack")); CHECK(!accept_choice(g,request,"7\nAttack"));
    std::cout << "decision boundary scenarios passed\n";
}

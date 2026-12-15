#include "context.hpp"
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if (!(x)) { std::cerr << "failed line " << __LINE__ << '\n'; std::exit(1); } } while (0)
int main() {
    const Action attack{7,1,2,Kind::combat_skill,1};
    Snapshot s{12,1,1,1,Scene::combat,true,{attack}};
    CognitiveSession c(12);
    CHECK(!c.request()); CHECK(c.observe(s)); CHECK(c.play());
    CHECK(!c.request(32)); CHECK(!c.guide("bad\nline"));
    auto stale=*c.request(); CHECK(c.guide("Preserve \"veterans\""));
    CHECK(!c.accept(stale,"7\nAttack"));
    for(int i=0;i<4;++i) {
        auto r=*c.request(); CHECK(r.prompt.find("Preserve \\\"veterans\\\"")!=std::string::npos);
        auto cmd=c.accept(r,"7\nAttack"); CHECK(cmd);
        auto next=s; ++next.revision; ++next.turn;
        CHECK(!c.settle({cmd->id,12,attack,false,true,next}));
        CHECK(c.settle({cmd->id,12,attack,true,true,next})); s=next;
    }
    CHECK(c.memory().recent().size()==2); CHECK(c.memory().recent().front().revision==4);
    CHECK(c.memory().archived()[0]==2); CHECK(c.memory().archived()[1]==0);
    CHECK(c.request()->prompt.find("combat=2 move=0 loot=0")!=std::string::npos);
    auto cmd=*c.accept(*c.request(),"7\nAttack");
    CHECK(!c.settle({cmd.id,12,attack,true,false,s})); CHECK(c.memory().uncertain_count()==1);
    CHECK(c.memory().recent().size()==2); CHECK(!c.request());
    c.takeover(); CHECK(c.reconcile(s)); ++s.revision; ++s.turn;
    CHECK(c.handback(s)); CHECK(c.memory().human_count()==1); CHECK(!c.request()); CHECK(c.play());
    CHECK(c.request()->prompt.find("Manual handoffs=1 uncertain outcomes=1")!=std::string::npos);
    auto r=*c.request(); r.decision.snapshot.room=99; CHECK(!c.accept(r,"7\nAttack"));
    c.takeover(); CHECK(!c.request());
    std::cout << "native context scenarios passed\n";
}

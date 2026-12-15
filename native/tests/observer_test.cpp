#include "observer.hpp"
#include <cstdlib>
#include <iostream>
using namespace seneschal;
using namespace std::chrono_literals;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
int main(){
    Observer ui; auto t=Observer::Clock::time_point{};
    CHECK(!ui.bubble(t));CHECK(!ui.narrate("",t,1s));CHECK(!ui.narrate("bad\ntext",t,1s));
    CHECK(ui.narrate("The estate must endure.",t,1s));
    CHECK(ui.bubble(t)->opacity==0.f);CHECK(ui.bubble(t+125ms)->opacity==0.5f);
    CHECK(ui.bubble(t+250ms)->opacity==1.f);CHECK(ui.bubble(t+1250ms)->opacity==1.f);
    CHECK(ui.bubble(t+1400ms)->opacity==0.5f);CHECK(!ui.bubble(t+1550ms));CHECK(ui.history().size()==1);
    CHECK(ui.narrate("A fresh decision.",t+2s,0ms));CHECK(ui.bubble(t+2250ms)->text=="A fresh decision.");
    CognitiveSession c(12);Snapshot s{12,1,1,1,Scene::combat,true,{{7,1,2,Kind::combat_skill,1}}};
    CHECK(c.observe(s));CHECK(ui.submit(c,"/play"));CHECK(c.owner()==Owner::ai);
    CHECK(ui.submit(c,"Preserve the crusader"));CHECK(c.request()->prompt.find("Preserve the crusader")!=std::string::npos);CHECK(!ui.bubble(t+2250ms));
    CHECK(!ui.submit(c,"/unknown"));CHECK(ui.submit(c,"/clear"));
    CHECK(ui.submit(c,"/pause"));CHECK(c.owner()==Owner::paused);CHECK(ui.submit(c,"/play"));
    CHECK(ui.submit(c,"/manual"));CHECK(c.owner()==Owner::human);CHECK(!ui.submit(c,"/play"));
    for(int i=0;i<200;++i) CHECK(ui.narrate("Narration",t,1s));
    CHECK(ui.history().size()==128);CHECK(ui.history().back().channel==Observer::Channel::narrator);
    CHECK(ui.next(0)==&ui.history().front());CHECK(ui.next(0)->sequence>1);
    auto previous=ui.history().back().sequence;
    CHECK(!ui.next(previous));ui.notice("Action confirmed.");
    CHECK(ui.next(previous)->sequence==previous+1);CHECK(ui.next(previous)->channel==Observer::Channel::system);
    CHECK(ui.history().size()==128);ui.notice("bad\ntext");CHECK(!ui.next(previous+1));
    std::cout<<"observer presentation fixtures passed\n";
}

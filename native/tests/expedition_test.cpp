#include "expedition.hpp"
#include <cstdlib>
#include <iostream>
using namespace seneschal;
using namespace std::chrono_literals;
#define CHECK(x) do {if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);}}while(0)
int main() {
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("sen-expedition-"+std::to_string(ExpeditionTurn::Clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    Archive archive(dir/"campaign.log",9);CognitiveSession s(12,&archive);
    ExpeditionFrame f{{12,1,1,10,Scene::dungeon,true,{{7,0,11,Kind::move_room,0},{8,0,12,Kind::move_room,0}}},
        {{7,true,true,false,false,false,0},{8,true,true,true,true,false,0}}};
    CHECK(expedition_choice(f)==8);
    auto x=f;x.options[1].known=false;CHECK(expedition_choice(x)==7);
    x.options[0].safe=false;CHECK(!expedition_choice(x));
    x=f;x.options[1]=x.options[0];CHECK(!valid_expedition(x));
    x=f;x.options[1]={8,true,true,false,false,false,0};CHECK(!expedition_choice(x));
    x=f;x.options[0].visited=true;x.options[1].advances_goal=false;CHECK(!expedition_choice(x));
    CHECK(s.observe(f.snapshot));CHECK(s.play());
    auto t=ExpeditionTurn::Clock::time_point{};
    auto begin=[&](){return ExpeditionTurn::begin(s,f,t,5s,500ms);};
    CHECK(s.guide("find treasure"));CHECK(!begin());CHECK(s.guide(""));
    {auto r=begin();CHECK(r);CHECK(!r->accept(s,f,t+1s));CHECK(!archive.pending());
     CHECK(r->presented(t+2s));CHECK(!r->presented(t+2100ms));CHECK(!r->accept(s,f,t+2499ms));r->cancel();}
    {auto r=begin();CHECK(r);CHECK(!r->presented(t+4500ms));CHECK(r->state()==ExpeditionTurn::State::rejected);}
    {auto r=begin();CHECK(r);CHECK(r->presented(t));x=f;x.options[1].safe=false;CHECK(!r->accept(s,x,t+1s));CHECK(!archive.pending());}
    {auto r=begin();CHECK(r);CHECK(r->presented(t));s.takeover();CHECK(!r->accept(s,f,t+1s));CHECK(s.handback(f.snapshot));CHECK(s.play());}
    auto r=begin();CHECK(r);CHECK(r->preview()==8);CHECK(r->presented(t+1s));
    auto c=r->accept(s,f,t+1500ms);CHECK(c && c->action.target==12);CHECK(archive.pending());
    CHECK(!r->accept(s,f,t+2s));
    ExpeditionFrame loot{{12,2,1,12,Scene::loot,true,{{21,0,31,Kind::collect_loot,0},{22,0,32,Kind::collect_loot,0}}},
        {{21,true,true,true,false,true,0},{22,true,true,false,false,true,99}}};
    CHECK(s.settle({c->id,12,c->action,true,true,loot.snapshot}));CHECK(!archive.pending());
    CHECK(expedition_choice(loot)==21);
    x=loot;x.options[0].fits_without_discard=false;CHECK(expedition_choice(x)==22);
    x.options[1].fits_without_discard=false;CHECK(!expedition_choice(x));
    auto q=ExpeditionTurn::begin(s,loot,t,5s,0ms);CHECK(q);CHECK(q->presented(t));auto grab=q->accept(s,loot,t);
    CHECK(grab && grab->action.target==31);CHECK(archive.pending());
    auto after=loot.snapshot;++after.revision;after.legal.erase(after.legal.begin());
    CHECK(s.settle({grab->id,12,grab->action,true,true,after}));CHECK(!archive.pending());
    CHECK(s.memory().recent().size()==2);CHECK(s.memory().recent()[0].kind==Kind::move_room);
    CHECK(s.memory().recent()[1].kind==Kind::collect_loot);
    CognitiveSession noarchive(12);CHECK(noarchive.observe(f.snapshot));CHECK(noarchive.play());
    CHECK(!ExpeditionTurn::begin(noarchive,f,t,5s,0ms));
    fs::remove_all(dir);std::cout<<"expedition transaction fixtures passed\n";
}

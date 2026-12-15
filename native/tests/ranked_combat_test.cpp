#include "ranked_combat.hpp"
#include <cstdlib>
#include <iostream>
using namespace seneschal;
using namespace std::chrono_literals;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("sen-ranked-"+std::to_string(RankedTurn::Clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    auto hero=dir/"heroes/astral/astral.info.darkest";fs::create_directories(hero.parent_path());
    std::ofstream(hero)<<"combat_skill: .id nova .level 0\ncombat_skill: .id heal .level 0\n";
    CatalogueCache cache;CHECK(cache.reload({{"base",dir}}));
    const Action attack{7,1,2,Kind::combat_skill,1},heal{8,1,1,Kind::combat_skill,2};
    Snapshot s{12,1,1,1,Scene::combat,true,{attack,heal}};
    CombatFrame f{12,1,1,1,{{1,Side::party,10,20,1,0},{2,Side::enemy,4,10,1,{}}},{{7,Intent::damage},{8,Intent::heal}}};
    std::vector<SkillBinding> bindings{{7,{"astral","nova",0},true},{8,{"astral","heal",0},true}};
    auto t=RankedTurn::Clock::time_point{};
    Archive a(dir/"campaign.log",100);CognitiveSession c(12,&a);CHECK(c.observe(s));CHECK(c.play());
    auto begin=[&](){return RankedTurn::begin(c,cache,s,f,bindings,t,5s,500ms);};
    CHECK(c.guide("heal first"));CHECK(!begin());CHECK(c.guide(""));
    {auto r=begin();CHECK(r);CHECK(r->score({1,1,0},t)==RankedTurn::State::held);CHECK(!r->accept(c,cache,s,f,bindings,t+1s));CHECK(a.size()==0);}
    {auto r=begin();CHECK(r);CHECK(r->score({0,1},t)==RankedTurn::State::rejected);CHECK(a.size()==0);}
    {auto r=begin();CHECK(r);CHECK(r->score({0,2,1},t)==RankedTurn::State::preview);CHECK(r->preview()==7);CHECK(!r->accept(c,cache,s,f,bindings,t+499ms));CHECK(a.size()==0);CHECK(c.guide("new goal"));CHECK(!r->accept(c,cache,s,f,bindings,t+1s));CHECK(r->state()==RankedTurn::State::rejected);CHECK(c.guide(""));}
    {auto r=begin();CHECK(r);r->score({0,2,1},t);CHECK(cache.reload({{"base",dir}}));CHECK(!r->accept(c,cache,s,f,bindings,t+1s));CHECK(a.size()==0);}
    {auto r=begin();CHECK(r);r->score({0,2,1},t);auto changed=f;changed.units[1].hp=3;CHECK(!r->accept(c,cache,s,changed,bindings,t+1s));CHECK(a.size()==0);}
    {auto r=begin();CHECK(r);r->score({0,2,1},t);CHECK(!r->accept(c,cache,s,f,bindings,t+5s));CHECK(a.size()==0);}
    {auto r=begin();CHECK(r);r->score({0,2,1},t);c.takeover();CHECK(!r->accept(c,cache,s,f,bindings,t+1s));CHECK(a.size()==0);CHECK(c.handback(s));CHECK(c.play());}
    {auto x=begin();CHECK(x);CHECK(x->score({0,2,1},t,true)==RankedTurn::State::preview);
     CHECK(x->awaiting_presentation());CHECK(!x->accept(c,cache,s,f,bindings,t+1s));CHECK(!a.pending());
     CHECK(x->presented(t+2s));CHECK(!x->awaiting_presentation());CHECK(!x->presented(t+2100ms));
     CHECK(!x->accept(c,cache,s,f,bindings,t+2499ms));CHECK(!a.pending());x->cancel();}
    {auto x=begin();CHECK(x);x->score({0,2,1},t,true);CHECK(!x->presented(t+4500ms));
     CHECK(x->state()==RankedTurn::State::rejected);CHECK(!x->accept(c,cache,s,f,bindings,t+4500ms));}
    {auto x=begin();CHECK(x);x->score({0,2,1},t,true);CHECK(!x->accept(c,cache,s,f,bindings,t+5s));
     CHECK(!x->presented(t+5s));}
    {auto x=begin();CHECK(x);x->score({0,2,1},t,true);auto changed=f;changed.units[1].hp=3;
     CHECK(!x->accept(c,cache,s,changed,bindings,t+1s));CHECK(!x->presented(t+1s));}
    auto r=begin();CHECK(r);CHECK(r->score({0,2,1},t,true)==RankedTurn::State::preview);
    CHECK(r->presented(t+2s));CHECK(!r->presented(t+2100ms));
    auto command=r->accept(c,cache,s,f,bindings,t+2500ms);CHECK(command);CHECK(command->action==attack);CHECK(a.pending());CHECK(a.pending()->command==command->id);
    CHECK(!r->accept(c,cache,s,f,bindings,t+1s));CHECK(!begin());
    ++s.revision;++s.turn;CHECK(c.settle({command->id,12,attack,true,true,s}));CHECK(!a.pending());CHECK(c.memory().recent().size()==1);
    f.revision=s.revision;f.turn=s.turn;
    {auto next=begin();CHECK(next);next->score({0,2,1},t);fs::remove(dir/"campaign.log");CHECK(!next->accept(c,cache,s,f,bindings,t+1s));CHECK(!c.memory_ok());}
    CognitiveSession no_archive(12);CHECK(no_archive.observe(s));CHECK(no_archive.play());CHECK(!RankedTurn::begin(no_archive,cache,s,f,bindings,t,5s,0ms));
    fs::remove_all(dir);std::cout<<"ranked journaled combat fixtures passed\n";
}

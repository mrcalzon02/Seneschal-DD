#include "context.hpp"
#include <cstdlib>
#include <iostream>
#include <chrono>
using namespace seneschal;
#define CHECK(x) do { if (!(x)) { std::cerr << "failed line " << __LINE__ << '\n'; std::exit(1); } } while (0)
int main() {
    auto dir=std::filesystem::temp_directory_path()/("sen-archive-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(std::filesystem::create_directory(dir));
    auto path=dir/"campaign.log";
    const Action attack{7,1,2,Kind::combat_skill,1};
    Snapshot s{12,1,1,1,Scene::combat,true,{attack}};
    {
        Archive a(path,100); CognitiveSession c(12,&a);
        CHECK(c.observe(s)); CHECK(c.play());
        for(int i=0;i<4;++i){auto cmd=*c.accept(*c.request(),"7\nAttack"); ++s.revision; ++s.turn; CHECK(c.settle({cmd.id,12,attack,true,true,s}));}
        CHECK(a.size()==8); CHECK(a.recall(Scene::combat,12,4).size()==2);
        CHECK(c.request()->prompt.find("Prior verified observation: session=12 revision=3")!=std::string::npos);
        CHECK(c.request()->prompt.find("Prior verified observation: session=12 revision=4")==std::string::npos);
        auto cmd=*c.accept(*c.request(),"7\nAttack"); CHECK(!c.settle({cmd.id,12,attack,true,false,s}));
        c.takeover(); CHECK(c.reconcile(s)); CHECK(c.handback(s)); CHECK(a.size()==11);
        CHECK(a.recall(Scene::combat,99,0).size()==4); CHECK(a.recall(Scene::loot,99,0).empty());
    }
    {
        Archive a(path,100); CHECK(a.size()==11); s.session=13; s.revision=1;
        CognitiveSession c(13,&a); CHECK(c.observe(s)); CHECK(c.play());
        CHECK(c.request()->prompt.find("Prior verified observation: session=12 revision=5")!=std::string::npos);
        auto cmd=*c.accept(*c.request(),"7\nAttack"); ++s.revision; ++s.turn;
        std::filesystem::remove(path); std::filesystem::create_directory(path);
        CHECK(c.settle({cmd.id,13,attack,true,true,s})); CHECK(!c.memory_ok()); CHECK(!c.request()); CHECK(!c.play());
        c.takeover(); CHECK(c.owner()==Owner::human);
        std::filesystem::remove(path);
    }
    { Archive a(path,100); CHECK(a.append({12,1,2,1,2,Origin::verified,Kind::combat_skill,Scene::combat,Scene::combat})); CHECK(!a.append({12,1,3,1,2,Origin::verified,Kind::combat_skill,Scene::combat,Scene::combat})); }
    bool rejected=false; try { Archive wrong(path,101); } catch(const std::exception&) {rejected=true;} CHECK(rejected);
    {std::ofstream out(path,std::ios::app); out << "12 2";}
    rejected=false; try { Archive torn(path,100); } catch(const std::exception&) {rejected=true;} CHECK(rejected);
    std::filesystem::remove_all(dir); std::cout << "native archive scenarios passed\n";
}

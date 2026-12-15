#include "context.hpp"
#include <cstdlib>
#include <iostream>
#include <chrono>
using namespace seneschal;
#define CHECK(x) do { if (!(x)) { std::cerr << "failed line " << __LINE__ << '\n'; std::exit(1); } } while (0)
int main() {
    auto dir=std::filesystem::temp_directory_path()/("sen-journal-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(std::filesystem::create_directory(dir));
    auto path=dir/"campaign.log";
    const Action attack{7,1,2,Kind::combat_skill,1};
    Snapshot s{12,1,1,1,Scene::combat,true,{attack}};
    {
        Archive a(path,100); CognitiveSession c(12,&a);
        CHECK(c.observe(s)); CHECK(c.play());
        auto cmd=c.accept(*c.request(),"7\nAttack"); CHECK(cmd);
        CHECK(a.pending()); CHECK(a.pending()->command==cmd->id); CHECK(a.size()==1);
        // Process exits before a receipt. The intent is on disk, not replayed.
    }
    {
        Archive a(path,100); s.session=13;
        CognitiveSession c(13,&a); CHECK(c.observe(s)); CHECK(c.recovery_required());
        CHECK(!c.play()); CHECK(!c.recover_archive(s)); c.takeover();
        CHECK(!c.handback(s)); auto foreign=s; foreign.session=14;
        CHECK(!c.recover_archive(foreign)); CHECK(c.recover_archive(s));
        CHECK(!c.recovery_required()); CHECK(a.size()==2);
        CHECK(a.recall(Scene::combat,13,0).empty()); CHECK(c.handback(s)); CHECK(c.play());
        auto cmd=*c.accept(*c.request(),"7\nAttack"); ++s.revision; ++s.turn;
        CHECK(c.settle({cmd.id,13,attack,true,true,s})); CHECK(!a.pending());
    }
    {
        Archive a(dir/"small.log",101,2); CognitiveSession c(13,&a);
        CHECK(c.observe(s)); CHECK(c.play()); auto cmd=*c.accept(*c.request(),"7\nAttack");
        ++s.revision; ++s.turn; CHECK(c.settle({cmd.id,13,attack,true,true,s}));
        CHECK(!c.archive_has_capacity()); CHECK(c.owner()==Owner::paused); CHECK(!c.request()); c.takeover(); CHECK(c.owner()==Owner::human);
    }
    {
        auto fail=dir/"fail.log"; Archive a(fail,102); CognitiveSession c(13,&a);
        CHECK(c.observe(s)); CHECK(c.play()); auto req=*c.request();
        std::filesystem::remove(fail); std::filesystem::create_directory(fail);
        CHECK(!c.accept(req,"7\nAttack")); CHECK(!c.memory_ok()); CHECK(!c.play());
        c.takeover(); CHECK(c.owner()==Owner::human);
    }
    {
        auto lost=dir/"lost.log"; Archive a(lost,103); CognitiveSession c(13,&a);
        CHECK(c.observe(s)); CHECK(c.play()); auto req=*c.request();
        std::filesystem::remove(lost);
        CHECK(!c.accept(req,"7\nAttack")); CHECK(!std::filesystem::exists(lost));
        CHECK(!c.memory_ok()); c.takeover(); CHECK(c.owner()==Owner::human);
    }
    std::filesystem::remove_all(dir); std::cout << "native intent journal scenarios passed\n";
}

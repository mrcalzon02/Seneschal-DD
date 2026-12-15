#include "runtime_api.h"
#include <filesystem>
#include <fstream>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#define CHECK(x) do {if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);}}while(0)
int main(){
    namespace fs=std::filesystem;
    auto d=fs::temp_directory_path()/("sen-module-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(d));auto h=d/"heroes/astral/astral.info.darkest";fs::create_directories(h.parent_path());
    std::ofstream(h)<<"combat_skill: .id nova .level 0\ncombat_skill: .id heal .level 0\n";
    auto path=(d/"campaign.log").u8string(),base=d.u8string();
    CHECK(sen_abi()==1);auto r=sen_create(12,10,path.c_str(),base.c_str());CHECK(r);
    sen_unit units[]={{1,0,10,20,1,0},{2,1,4,10,1,-1}};
    sen_action actions[]={{7,1,2,1,0,1,0,"astral","nova"},{8,1,1,2,1,1,0,"astral","heal"}};
    sen_frame frame{12,1,1,1,1,units,2,actions,2};sen_command command{};
    CHECK(sen_observe(r,&frame));CHECK(!sen_plan(r,0));CHECK(sen_operator(r,"/play"));
    CHECK(sen_plan(r,0)==7);char text[256];float alpha=0;CHECK(sen_bubble(r,text,sizeof(text),&alpha));
    CHECK(sen_poll(r,&frame,&command));CHECK(command.capability==7);CHECK(!sen_poll(r,&frame,&command));
    CHECK(!sen_confirm(r,command.id,0,1,&frame));++frame.revision;++frame.turn;
    CHECK(sen_confirm(r,command.id,1,1,&frame));
    CHECK(sen_plan(r,0)==7);CHECK(sen_operator(r,"/pause"));CHECK(!sen_poll(r,&frame,&command));
    CHECK(sen_operator(r,"/play"));CHECK(sen_operator(r,"Preserve the hero"));CHECK(!sen_plan(r,0));
    CHECK(sen_operator(r,"/clear"));CHECK(sen_plan(r,0)==7);units[1].hp=3;CHECK(!sen_poll(r,&frame,&command));
    // A stale candidate was rejected above. A fresh revision enables manual handback.
    CHECK(sen_status(nullptr)==0);CHECK(sen_status(r)==SEN_AI);
    CHECK(!sen_handback(r,&frame));CHECK(!sen_reconcile(r,&frame));
    CHECK(sen_operator(r,"/manual"));CHECK(sen_status(r)==SEN_HUMAN);
    CHECK(!sen_plan(r,0));CHECK(!sen_operator(r,"/play"));
    auto wrong=frame;wrong.session=999;CHECK(!sen_handback(r,&wrong));
    ++frame.revision;CHECK(sen_handback(r,&frame));CHECK(sen_status(r)==SEN_PAUSED);
    CHECK(!sen_plan(r,0));CHECK(sen_operator(r,"/play"));
    CHECK(sen_plan(r,0)==7);CHECK(sen_poll(r,&frame,&command));
    CHECK(sen_status(r)==(SEN_AI|SEN_PENDING));CHECK(sen_operator(r,"/manual"));
    CHECK(!sen_handback(r,&frame));CHECK(!sen_reconcile(r,&frame));
    CHECK(!sen_confirm(r,command.id,0,0,&frame));CHECK((sen_status(r)&SEN_PENDING)!=0);
    ++frame.revision;CHECK(!sen_confirm(r,command.id,1,0,&frame));
    CHECK(sen_status(r)==(SEN_HUMAN|SEN_RECOVERY));CHECK(!sen_handback(r,&frame));
    CHECK(sen_reconcile(r,&frame));CHECK(sen_status(r)==SEN_HUMAN);
    CHECK(!sen_reconcile(r,&frame));CHECK(sen_handback(r,&frame));
    CHECK(sen_operator(r,"/play"));CHECK(sen_plan(r,0)==7);CHECK(sen_poll(r,&frame,&command));
    // Simulate interruption after durable dispatch intent, without a receipt.
    sen_destroy(r);r=sen_create(13,10,path.c_str(),base.c_str());CHECK(r);
    CHECK(sen_status(r)==(SEN_PAUSED|SEN_RECOVERY));frame.session=13;
    CHECK(sen_observe(r,&frame));CHECK(!sen_operator(r,"/play"));
    CHECK(sen_operator(r,"/manual"));CHECK(!sen_handback(r,&frame));
    CHECK(sen_reconcile(r,&frame));CHECK(sen_handback(r,&frame));
    CHECK(sen_status(r)==SEN_PAUSED);CHECK(!sen_plan(r,0));
    sen_destroy(r);fs::remove_all(d);std::cout<<"Native shared runtime ABI smoke passed\n";
}

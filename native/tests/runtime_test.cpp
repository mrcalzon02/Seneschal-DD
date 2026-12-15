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
    CHECK(std::string(text).find("astral uses nova on enemy rank 1 (4/10 HP)")!=std::string::npos);
    unsigned channel=99;char tiny[1]={'X'};
    CHECK(!sen_log_next(r,0,&channel,tiny,sizeof(tiny)));CHECK(channel==99 && tiny[0]=='X');
    CHECK(sen_log_next(r,0,&channel,text,sizeof(text))==1);CHECK(channel==SEN_LOG_OPERATOR && std::string(text)=="/play");
    CHECK(sen_log_next(r,1,&channel,text,sizeof(text))==2);CHECK(channel==SEN_LOG_SYSTEM);
    CHECK(sen_log_next(r,2,&channel,text,sizeof(text))==3);CHECK(channel==SEN_LOG_NARRATOR);
    CHECK(!sen_log_next(r,3,&channel,text,sizeof(text)));
    CHECK(sen_poll(r,&frame,&command));CHECK(command.capability==7);CHECK(!sen_poll(r,&frame,&command));
    CHECK(!sen_confirm(r,command.id,0,1,&frame));++frame.revision;++frame.turn;
    CHECK(sen_confirm(r,command.id,1,1,&frame));
    CHECK(sen_log_next(r,3,&channel,text,sizeof(text))==4);CHECK(channel==SEN_LOG_SYSTEM && std::string(text).find("confirmed")!=std::string::npos);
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
    bool recovered=false,handed_back=false;uint64_t cursor=0;
    while(auto next=sen_log_next(r,cursor,&channel,text,sizeof(text))) {
        CHECK(next==cursor+1);cursor=next;
        if(channel==SEN_LOG_SYSTEM) {
            recovered|=std::string(text).find("Recovery acknowledged")!=std::string::npos;
            handed_back|=std::string(text).find("Handback complete")!=std::string::npos;
        }
    }
    CHECK(recovered && handed_back);
    CHECK(sen_operator(r,"/play"));uint64_t seq=999;
    CHECK(!sen_plan_visible(r,0,nullptr));CHECK(seq==999);
    CHECK(sen_plan_visible(r,0,&seq)==7);CHECK(seq>cursor);
    CHECK(sen_status(r)==(SEN_AI|SEN_AWAITING_PRESENTATION));CHECK(!sen_poll(r,&frame,&command));
    CHECK(!sen_preview_presented(r,seq+1));CHECK(!sen_poll(r,&frame,&command));
    CHECK(sen_operator(r,"/pause"));CHECK(!sen_preview_presented(r,seq));
    CHECK(sen_operator(r,"/play"));auto old=seq;
    CHECK(sen_plan_visible(r,0,&seq)==7);CHECK(seq>old);CHECK(!sen_preview_presented(r,old));
    CHECK(sen_preview_presented(r,seq));CHECK(!sen_preview_presented(r,seq));
    CHECK(sen_status(r)==SEN_AI);CHECK(sen_poll(r,&frame,&command));CHECK(command.capability==7);
    CHECK(!sen_preview_presented(r,seq));++frame.revision;++frame.turn;
    CHECK(sen_confirm(r,command.id,1,1,&frame));
    // One runtime and journal across combat, dungeon and loot.
    CHECK(sen_plan_visible(r,0,&seq)==7);CHECK(sen_preview_presented(r,seq));CHECK(sen_poll(r,&frame,&command));
    sen_expedition_option rooms[]={{41,20,1,1,1,0,0,0},{42,21,1,1,0,0,0,0}};
    sen_expedition_frame expedition{13,frame.revision+1,frame.turn+1,frame.room,SEN_SCENE_DUNGEON,rooms,2};
    sen_scene_frame scene{nullptr,&expedition};
    CHECK(sen_confirm_scene(r,command.id,1,1,&scene));CHECK(!sen_plan(r,0));
    CHECK(sen_plan_visible(r,0,&seq)==41);CHECK(!sen_poll_scene(r,&scene,&command));
    CHECK(sen_preview_presented(r,seq));rooms[0].safe=0;CHECK(!sen_poll_scene(r,&scene,&command));
    rooms[0].safe=1;CHECK(sen_observe_scene(r,&scene));CHECK(sen_plan_visible(r,0,&seq)==41);
    CHECK(sen_preview_presented(r,seq));CHECK(sen_poll_scene(r,&scene,&command));CHECK(command.target==20 && command.actor==0 && command.slot==0);
    sen_expedition_option loot[]={{51,101,1,1,1,0,1,0}};
    expedition.revision++;expedition.room=20;expedition.scene=SEN_SCENE_LOOT;expedition.options=loot;expedition.option_count=1;
    CHECK(sen_confirm_scene(r,command.id,1,1,&scene));CHECK(sen_plan_visible(r,0,&seq)==51);
    CHECK(sen_preview_presented(r,seq));CHECK(sen_poll_scene(r,&scene,&command));CHECK(command.target==101);
    expedition.revision++;expedition.options=nullptr;expedition.option_count=0;
    CHECK(sen_confirm_scene(r,command.id,1,1,&scene));CHECK(!sen_plan_visible(r,0,&seq));
    CHECK(sen_operator(r,"/manual"));CHECK(sen_handback_scene(r,&scene));CHECK(sen_status(r)==SEN_PAUSED);
    sen_destroy(r);fs::remove_all(d);std::cout<<"Native shared runtime ABI smoke passed\n";
}

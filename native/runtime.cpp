#include "runtime_api.h"
#include "observer.hpp"
#include "ranked_combat.hpp"
#include <memory>
#include <cstring>
using namespace seneschal;
using namespace std::chrono_literals;
namespace {
struct Frame { Snapshot snapshot; CombatFrame combat; std::vector<SkillBinding> bindings; };
std::string bounded(const char* s,std::size_t max) {
    if(!s) throw std::invalid_argument("Missing string");
    std::size_t n=0; while(n<=max && s[n]) ++n;
    if(n>max) throw std::invalid_argument("Oversized string");
    return std::string(s,n);
}
Frame convert(const sen_frame* f) {
    if(!f || !f->units || f->unit_count==0 || f->unit_count>16 ||
       f->action_count>256 || (f->action_count && !f->actions)) throw std::invalid_argument("Invalid frame");
    Frame x{{f->session,f->revision,f->turn,f->room,Scene::combat,true,{}},
        {f->session,f->revision,f->turn,f->actor,{},{}},{}};
    for(std::size_t i=0;i<f->unit_count;++i) {
        const auto& u=f->units[i];
        if(u.enemy>1 || u.stress< -1 || u.stress>200) throw std::invalid_argument("Invalid unit");
        VisibleUnit v{u.id,u.enemy?Side::enemy:Side::party,u.hp,u.max_hp,u.rank,{}};
        if(u.stress>=0) v.stress=static_cast<unsigned>(u.stress);
        if(!valid_unit(v)) throw std::invalid_argument("Invalid visible unit");
        x.combat.units.push_back(v);
    }
    for(std::size_t i=0;i<f->action_count;++i) {
        const auto& a=f->actions[i];
        if(a.intent>2 || a.supported>1) throw std::invalid_argument("Invalid skill flags");
        x.snapshot.legal.push_back({a.id,a.actor,a.target,Kind::combat_skill,a.slot});
        x.combat.skills.push_back({a.id,static_cast<Intent>(a.intent)});
        x.bindings.push_back({a.id,{bounded(a.hero,128),bounded(a.skill,128),a.level},a.supported!=0});
    }
    return x;
}
}
struct sen_runtime {
    Archive archive;
    CognitiveSession session;
    CatalogueCache catalogue;
    Observer observer;
    std::optional<Frame> frame;
    std::optional<RankedTurn> turn;
    std::optional<Command> pending;
    sen_runtime(uint64_t s,uint64_t c,const std::filesystem::path& path):archive(path,c),session(s,&archive) {}
    void cancel() { if(turn) turn->cancel(); turn.reset(); observer.dismiss(); }
    void fail() { cancel(); session.pause(); }
};
extern "C" {
unsigned sen_abi(void) { return 1; }
sen_runtime* sen_create(uint64_t s,uint64_t c,const char* archive,const char* base) {
    try {
        if(!s || !c) return nullptr;
        auto r=std::make_unique<sen_runtime>(s,c,std::filesystem::u8path(bounded(archive,4096)));
        if(!r->catalogue.reload({{"base",std::filesystem::u8path(bounded(base,4096))}})) return nullptr;
        return r.release();
    } catch(...) { return nullptr; }
}
void sen_destroy(sen_runtime* r) { delete r; }
int sen_observe(sen_runtime* r,const sen_frame* f) {
    if(!r || r->pending) return 0;
    try { auto x=convert(f); if(!r->session.observe(x.snapshot)) { r->fail(); return 0; }
        if(r->turn && (!r->frame || !(r->frame->snapshot==x.snapshot))) r->cancel();
        r->frame=std::move(x); return 1;
    } catch(...) { r->fail(); return 0; }
}
int sen_operator(sen_runtime* r,const char* command) {
    if(!r) return 0;
    try { auto text=bounded(command,500);r->cancel();return r->observer.submit(r->session,std::move(text)); }
    catch(...) { r->fail(); return 0; }
}
unsigned sen_status(sen_runtime* r) {
    if(!r) return 0;
    unsigned status=0;
    switch(r->session.owner()) {
        case Owner::paused: status=SEN_PAUSED; break;
        case Owner::ai: status=SEN_AI; break;
        case Owner::human: status=SEN_HUMAN; break;
    }
    if(r->pending) status|=SEN_PENDING;
    if(r->session.uncertain() || (!r->pending && r->session.recovery_required())) status|=SEN_RECOVERY;
    if(!r->session.memory_ok()) status|=SEN_MEMORY_FAULT;
    return status;
}
int sen_reconcile(sen_runtime* r,const sen_frame* fresh) {
    if(!r || r->pending || r->session.owner()!=Owner::human) return 0;
    try {
        auto x=convert(fresh);
        bool ok=r->session.recovery_required()?r->session.recover_archive(x.snapshot):r->session.reconcile(x.snapshot);
        if(!ok) return 0;
        r->cancel();r->frame=std::move(x);return 1;
    } catch(...) { r->fail();return 0; }
}
int sen_handback(sen_runtime* r,const sen_frame* fresh) {
    if(!r || r->pending || r->session.owner()!=Owner::human ||
       !r->session.memory_ok() || r->session.uncertain() || r->session.recovery_required()) return 0;
    try {
        auto x=convert(fresh);
        if(!r->session.handback(x.snapshot)) return 0;
        r->cancel();r->frame=std::move(x);
        return r->session.memory_ok()?1:0;
    } catch(...) { r->fail();return 0; }
}
uint64_t sen_plan(sen_runtime* r,unsigned pace) {
    if(!r || !r->frame || r->pending || r->turn || pace>5000) return 0;
    try {
        const auto& x=*r->frame; auto t=RankedTurn::Clock::now();
        auto plan=RankedTurn::begin(r->session,r->catalogue,x.snapshot,x.combat,x.bindings,t,10s,std::chrono::milliseconds(pace));
        if(!plan) return 0;
        LinearProbe p{}; p.hold=0.15f;p.bias=-0.1f;
        p.weights[skill_damage]=0.6f;p.weights[skill_heal]=0.5f;p.weights[target_enemy]=0.1f;p.weights[target_hp]=-0.4f;
        auto scores=score_probe(plan->features(),p);
        if(!scores || plan->score(*scores,t)!=RankedTurn::State::preview) return 0;
        auto id=plan->preview();if(!id) return 0;
        r->observer.narrate("Prototype policy proposes action "+std::to_string(*id)+".",t,std::chrono::milliseconds(pace));
        r->turn.emplace(std::move(*plan)); return *id;
    } catch(...) { r->fail();return 0; }
}
int sen_poll(sen_runtime* r,const sen_frame* fresh,sen_command* output) {
    if(!r || !r->turn || r->pending || !output) return 0;
    try { auto x=convert(fresh);
        auto command=r->turn->accept(r->session,r->catalogue,x.snapshot,x.combat,x.bindings,RankedTurn::Clock::now());
        if(!command) { if(r->turn->state()!=RankedTurn::State::preview) r->cancel();return 0; }
        r->pending=*command;r->turn.reset();r->frame=std::move(x);
        *output={command->id,command->action.id,command->action.actor,command->action.target,command->action.slot};return 1;
    } catch(...) { r->fail();return 0; }
}
int sen_confirm(sen_runtime* r,uint64_t command,unsigned drained,unsigned confirmed,const sen_frame* after) {
    if(!r || !r->pending || r->pending->id!=command || drained!=1 || confirmed>1) return 0;
    try { auto x=convert(after);auto c=*r->pending;
        bool ok=r->session.settle({c.id,c.session,c.action,true,confirmed!=0,x.snapshot});
        r->pending.reset();r->frame.reset();
        if(ok) r->frame=std::move(x);else r->fail();return ok;
    } catch(...) { r->fail();return 0; }
}
int sen_bubble(sen_runtime* r,char* text,size_t capacity,float* opacity) {
    if(!r || !text || !capacity || !opacity) return 0;
    try {auto b=r->observer.bubble(Observer::Clock::now());if(!b || b->text.size()>=capacity) return 0;
        std::memcpy(text,b->text.c_str(),b->text.size()+1);*opacity=b->opacity;return 1;
    } catch(...) {return 0;}
}
}

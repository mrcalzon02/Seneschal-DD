#include "runtime_api.h"
#include "observer.hpp"
#include "ranked_combat.hpp"
#include "expedition.hpp"
#include <memory>
#include <cstring>
using namespace seneschal;
using namespace std::chrono_literals;
namespace {
struct Frame { Snapshot snapshot; CombatFrame combat; std::vector<SkillBinding> bindings; std::optional<ExpeditionFrame> expedition; };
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
        {f->session,f->revision,f->turn,f->actor,{},{}},{},{}};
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
Frame convert(const sen_scene_frame* f) {
    if(!f || (f->combat!=nullptr)==(f->expedition!=nullptr)) throw std::invalid_argument("Expected exactly one scene");
    if(f->combat) return convert(f->combat);
    const auto& e=*f->expedition;
    if(!e.session || !e.room || (e.scene!=SEN_SCENE_DUNGEON && e.scene!=SEN_SCENE_LOOT) ||
       e.option_count>256 || (e.option_count && !e.options)) throw std::invalid_argument("Invalid expedition frame");
    auto scene=e.scene==SEN_SCENE_DUNGEON?Scene::dungeon:Scene::loot;
    auto kind=scene==Scene::dungeon?Kind::move_room:Kind::collect_loot;
    ExpeditionFrame x{{e.session,e.revision,e.turn,e.room,scene,true,{}},{}};
    for(std::size_t i=0;i<e.option_count;++i) {
        const auto& o=e.options[i];
        if(o.known>1 || o.safe>1 || o.advances_goal>1 || o.visited>1 || o.fits_without_discard>1)
            throw std::invalid_argument("Invalid expedition flags");
        x.snapshot.legal.push_back({o.id,0,o.target,kind,0});
        x.options.push_back({o.id,o.known!=0,o.safe!=0,o.advances_goal!=0,o.visited!=0,o.fits_without_discard!=0,o.value});
    }
    if(e.option_count && !valid_expedition(x)) throw std::invalid_argument("Invalid expedition menu");
    return Frame{x.snapshot,{}, {},std::move(x)};
}
// Use raw catalogue identifiers until the trusted localization adapter exists.
// Describe visible observations, not invented model reasoning or action success.
std::string display_id(std::string value) {
    for(char& ch:value) {
        auto u=static_cast<unsigned char>(ch);
        if(u<32 || u>126) ch='?';
    }
    return value;
}
std::string describe(const Frame& frame,std::uint64_t id) {
    auto a=std::find_if(frame.snapshot.legal.begin(),frame.snapshot.legal.end(),[&](const Action& x){return x.id==id;});
    auto b=std::find_if(frame.bindings.begin(),frame.bindings.end(),[&](const SkillBinding& x){return x.capability==id;});
    if(a==frame.snapshot.legal.end() || b==frame.bindings.end()) return "Prototype policy proposes action "+std::to_string(id)+".";
    auto u=std::find_if(frame.combat.units.begin(),frame.combat.units.end(),[&](const VisibleUnit& x){return x.id==a->target;});
    std::string result="Plan: "+display_id(std::get<0>(b->key))+" uses "+display_id(std::get<1>(b->key));
    if(u!=frame.combat.units.end()) result+=" on "+std::string(u->side==Side::enemy?"enemy":"ally")+" rank "+std::to_string(u->rank)+" ("+std::to_string(u->hp)+"/"+std::to_string(u->max_hp)+" HP)";
    return result+". Highest prototype score; outcome not yet confirmed.";
}
}
struct sen_runtime {
    Archive archive;
    CognitiveSession session;
    CatalogueCache catalogue;
    Observer observer;
    std::optional<Frame> frame;
    std::optional<RankedTurn> turn;
    std::optional<ExpeditionTurn> expedition_turn;
    std::optional<Command> pending;
    uint64_t presentation_token=0;
    sen_runtime(uint64_t s,uint64_t c,const std::filesystem::path& path):archive(path,c),session(s,&archive) {}
    void cancel() { if(turn) turn->cancel(); if(expedition_turn) expedition_turn->cancel(); turn.reset(); expedition_turn.reset(); presentation_token=0; observer.dismiss(); }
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
int sen_observe_scene(sen_runtime* r,const sen_scene_frame* f) {
    if(!r || r->pending) return 0;
    try { auto x=convert(f); if(!r->session.observe(x.snapshot)) { r->fail(); return 0; }
        if(r->turn && (!r->frame || !(r->frame->snapshot==x.snapshot))) r->cancel();
        if(r->expedition_turn && (!r->frame || !r->frame->expedition || !x.expedition ||
           !(*r->frame->expedition==*x.expedition))) r->cancel();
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
    if((r->turn && r->turn->awaiting_presentation()) ||
       (r->expedition_turn && r->expedition_turn->state()==ExpeditionTurn::State::awaiting)) status|=SEN_AWAITING_PRESENTATION;
    if(r->session.uncertain() || (!r->pending && r->session.recovery_required())) status|=SEN_RECOVERY;
    if(!r->session.memory_ok()) status|=SEN_MEMORY_FAULT;
    return status;
}
int sen_reconcile_scene(sen_runtime* r,const sen_scene_frame* fresh) {
    if(!r || r->pending || r->session.owner()!=Owner::human) return 0;
    try {
        auto x=convert(fresh);
        bool ok=r->session.recovery_required()?r->session.recover_archive(x.snapshot):r->session.reconcile(x.snapshot);
        if(!ok) return 0;
        r->cancel();r->frame=std::move(x);
        r->observer.notice("Recovery acknowledged; old action remains uncertain.");
        return 1;
    } catch(...) { r->fail();return 0; }
}
int sen_handback_scene(sen_runtime* r,const sen_scene_frame* fresh) {
    if(!r || r->pending || r->session.owner()!=Owner::human ||
       !r->session.memory_ok() || r->session.uncertain() || r->session.recovery_required()) return 0;
    try {
        auto x=convert(fresh);
        if(!r->session.handback(x.snapshot)) return 0;
        r->cancel();r->frame=std::move(x);
        if(!r->session.memory_ok()) { r->observer.notice("Memory fault; autonomous play unavailable."); return 0; }
        r->observer.notice("Handback complete. Paused until Play.");
        return 1;
    } catch(...) { r->fail();return 0; }
}
static uint64_t plan_impl(sen_runtime* r,unsigned pace,uint64_t* sequence) {
    if(!r || !r->frame || r->pending || r->turn || r->expedition_turn || pace>5000) return 0;
    try {
        const auto& x=*r->frame; auto t=RankedTurn::Clock::now();
        if(x.expedition) {
            if(!sequence) return 0;
            auto plan=ExpeditionTurn::begin(r->session,*x.expedition,t,10s,std::chrono::milliseconds(pace));
            if(!plan || !r->observer.narrate(plan->summary(),t,std::chrono::milliseconds(pace))) return 0;
            auto id=plan->preview();r->expedition_turn.emplace(std::move(*plan));
            r->presentation_token=r->observer.history().back().sequence;*sequence=r->presentation_token;
            return id;
        }
        auto plan=RankedTurn::begin(r->session,r->catalogue,x.snapshot,x.combat,x.bindings,t,10s,std::chrono::milliseconds(pace));
        if(!plan) return 0;
        LinearProbe p{}; p.hold=0.15f;p.bias=-0.1f;
        p.weights[skill_damage]=0.6f;p.weights[skill_heal]=0.5f;p.weights[target_enemy]=0.1f;p.weights[target_hp]=-0.4f;
        auto scores=score_probe(plan->features(),p);
        if(!scores || plan->score(*scores,t,sequence!=nullptr)!=RankedTurn::State::preview) return 0;
        auto id=plan->preview();if(!id) return 0;
        if(!r->observer.narrate(describe(x,*id),t,std::chrono::milliseconds(pace))) return 0;
        r->turn.emplace(std::move(*plan));
        if(sequence) {
            r->presentation_token=r->observer.history().back().sequence;
            *sequence=r->presentation_token;
        }
        return *id;
    } catch(...) { r->fail();return 0; }
}
uint64_t sen_plan(sen_runtime* r,unsigned pace) { return plan_impl(r,pace,nullptr); }
uint64_t sen_plan_visible(sen_runtime* r,unsigned pace,uint64_t* sequence) {
    if(!sequence) return 0;
    return plan_impl(r,pace,sequence);
}
int sen_preview_presented(sen_runtime* r,uint64_t sequence) {
    if(!r || !sequence || sequence!=r->presentation_token) return 0;
    bool ok=false;auto now=RankedTurn::Clock::now();
    if(r->turn && r->turn->awaiting_presentation()) ok=r->turn->presented(now);
    else if(r->expedition_turn && r->expedition_turn->state()==ExpeditionTurn::State::awaiting) ok=r->expedition_turn->presented(now);
    else return 0;
    if(!ok) {
        r->cancel();r->observer.notice("Presentation deadline expired; plan discarded.");
        return 0;
    }
    return 1;
}
int sen_poll_scene(sen_runtime* r,const sen_scene_frame* fresh,sen_command* output) {
    if(!r || (!r->turn && !r->expedition_turn) || r->pending || !output) return 0;
    try { auto x=convert(fresh);
        std::optional<Command> command;
        auto now=RankedTurn::Clock::now();bool active=false;
        if(r->turn && !x.expedition) {
            command=r->turn->accept(r->session,r->catalogue,x.snapshot,x.combat,x.bindings,now);
            active=r->turn->state()==RankedTurn::State::preview;
        } else if(r->expedition_turn && x.expedition) {
            command=r->expedition_turn->accept(r->session,*x.expedition,now);
            auto state=r->expedition_turn->state();
            active=state==ExpeditionTurn::State::awaiting || state==ExpeditionTurn::State::reading;
        }
        if(!command) {
            if(!active) {
                r->cancel();r->observer.notice("Plan discarded; observation or ownership no longer valid.");
            }
            return 0;
        }
        r->pending=*command;r->turn.reset();r->expedition_turn.reset();r->presentation_token=0;r->frame=std::move(x);
        *output={command->id,command->action.id,command->action.actor,command->action.target,command->action.slot};return 1;
    } catch(...) { r->fail();return 0; }
}
int sen_confirm_scene(sen_runtime* r,uint64_t command,unsigned drained,unsigned confirmed,const sen_scene_frame* after) {
    if(!r || !r->pending || r->pending->id!=command || drained!=1 || confirmed>1) return 0;
    try { auto x=convert(after);auto c=*r->pending;
        bool ok=r->session.settle({c.id,c.session,c.action,true,confirmed!=0,x.snapshot});
        r->pending.reset();r->frame.reset();
        if(ok) {
            r->frame=std::move(x);
            r->observer.notice(r->session.memory_ok()?"Action confirmed by game adapter.":"Action confirmed, but memory write failed; paused.");
        } else {
            r->fail();r->observer.notice("Action outcome uncertain; manual recovery required.");
        }
        return ok;
    } catch(...) { r->fail();return 0; }
}
// Preserve ABI 1 combat-only call shapes.
int sen_observe(sen_runtime* r,const sen_frame* f) {sen_scene_frame x{f,nullptr};return sen_observe_scene(r,&x);}
int sen_reconcile(sen_runtime* r,const sen_frame* f) {sen_scene_frame x{f,nullptr};return sen_reconcile_scene(r,&x);}
int sen_handback(sen_runtime* r,const sen_frame* f) {sen_scene_frame x{f,nullptr};return sen_handback_scene(r,&x);}
int sen_poll(sen_runtime* r,const sen_frame* f,sen_command* out) {sen_scene_frame x{f,nullptr};return sen_poll_scene(r,&x,out);}
int sen_confirm(sen_runtime* r,uint64_t command,unsigned drained,unsigned confirmed,const sen_frame* f) {
    sen_scene_frame x{f,nullptr};return sen_confirm_scene(r,command,drained,confirmed,&x);
}
uint64_t sen_log_next(sen_runtime* r,uint64_t after,unsigned* channel,char* text,size_t capacity) {
    if(!r || !channel || !text || !capacity) return 0;
    try {
        auto line=r->observer.next(after);
        if(!line || line->text.size()>=capacity) return 0;
        unsigned value=SEN_LOG_SYSTEM;
        if(line->channel==Observer::Channel::narrator) value=SEN_LOG_NARRATOR;
        else if(line->channel==Observer::Channel::operator_text) value=SEN_LOG_OPERATOR;
        std::memcpy(text,line->text.c_str(),line->text.size()+1);
        *channel=value;return line->sequence;
    } catch(...) {return 0;}
}
int sen_bubble(sen_runtime* r,char* text,size_t capacity,float* opacity) {
    if(!r || !text || !capacity || !opacity) return 0;
    try {auto b=r->observer.bubble(Observer::Clock::now());if(!b || b->text.size()>=capacity) return 0;
        std::memcpy(text,b->text.c_str(),b->text.size()+1);*opacity=b->opacity;return 1;
    } catch(...) {return 0;}
}
}

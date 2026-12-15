#include "narration.hpp"
#include <cstdlib>
#include <iostream>
using namespace seneschal;
using namespace std::chrono_literals;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
int main(){
    NarrationGate g; auto t=NarrationGate::Clock::time_point{};
    CHECK(!g.begin(t,0ms)); CHECK(!g.begin(t,121s));
    auto id=g.begin(t,10s); CHECK(id); CHECK(!g.begin(t,1s));
    CHECK(!g.consume(*id,t+1s)); CHECK(!g.complete(*id,false,true,t+2s));
    CHECK(!g.complete(*id+1,true,true,t+2s)); CHECK(!g.consume(*id,t+2s));
    CHECK(g.complete(*id,true,true,t+3s)); CHECK(g.consume(*id,t+3s)); CHECK(!g.consume(*id,t+3s));
    auto next=g.begin(t+4s,10s); CHECK(next && *next!=*id);
    CHECK(!g.complete(*id,true,true,t+5s)); CHECK(!g.complete(*next,true,false,t+5s));
    CHECK(g.state()==NarrationGate::State::blocked); CHECK(!g.consume(*next,t+5s));
    CHECK(!g.reset(true,false)); CHECK(!g.reset(false,true)); CHECK(g.reset(true,true));
    next=g.begin(t+6s,1s); CHECK(next); CHECK(!g.complete(*next,true,true,t+7s)); CHECK(!g.consume(*next,t+7s));
    CHECK(g.reset(true,true)); next=g.begin(t+8s,10s); CHECK(next); g.cancel();
    CHECK(!g.complete(*next,true,true,t+9s)); CHECK(!g.consume(*next,t+9s)); CHECK(g.reset(true,true));
    next=g.begin(t+10s,2s); CHECK(next); CHECK(g.complete(*next,true,true,t+11s));
    CHECK(!g.consume(*next,t+12s)); CHECK(g.state()==NarrationGate::State::blocked);
    std::cout<<"narration barrier fixtures passed\n";
}

#include "route.hpp"
#include <iostream>
#include <cstdlib>
#include <limits>
using namespace seneschal;
#define CHECK(x) do { if (!(x)) { std::cerr << "failed line " << __LINE__ << '\n'; std::exit(1); } } while (0)
int main() {
    using namespace std::chrono;
    using State=ChoiceTree::State;
    auto start=ChoiceTree::Clock::time_point{}; auto budget=milliseconds(500);
    ChoiceTree::Group all; for(unsigned i=1;i<=256;++i) all.push_back(i);
    unsigned max_steps=0;
    for(unsigned n=1;n<=256;++n) for(unsigned target=1;target<=n;++target) {
        ChoiceTree t({all.begin(),all.begin()+n},start,budget);
        while(t.state()==State::waiting) {
            auto groups=t.menu(); CHECK(groups.size()<=7);
            bool found=false;
            for(std::size_t i=0;i<groups.size();++i) if(std::find(groups[i].begin(),groups[i].end(),target)!=groups[i].end()) {
                CHECK(!found); found=true; t.choose(std::string(1,static_cast<char>('1'+i)),start);
            }
            CHECK(found);
        }
        CHECK(t.result(start)==target); CHECK(t.steps()<=3); max_steps=std::max(max_steps,t.steps());
    }
    ChoiceTree one({42},start,budget); CHECK(!one.deterministic_singleton(false,start)); CHECK(!one.result(start));
    CHECK(one.deterministic_singleton(true,start)); CHECK(one.steps()==0); CHECK(one.result(start)==42); CHECK(!one.result(start+budget));
    ChoiceTree many({1,2},start,budget); CHECK(!many.deterministic_singleton(true,start)); CHECK(many.choose("0",start)==State::held); CHECK(!many.result(start));
    ChoiceTree invalid({1},start,budget); CHECK(invalid.choose("2",start)==State::invalid); CHECK(!invalid.result(start));
    ChoiceTree malformed({1},start,budget); CHECK(malformed.choose("1\n",start)==State::invalid);
    ChoiceTree expired({1},start,budget); CHECK(expired.choose("1",start+budget)==State::expired);
    ChoiceTree empty({},start,budget); CHECK(empty.state()==State::held);
    bool bad=false; try { ChoiceTree duplicate({1,1},start,budget); } catch(const std::invalid_argument&) {bad=true;} CHECK(bad);
    struct Stub { unsigned calls=0; std::optional<std::string> accept(int revision,const std::string& s){++calls; if(revision!=4) return {}; return s;} } session;
    CHECK(!submit_route(session,4,many,start)); CHECK(session.calls==0);
    CHECK(!submit_route(session,3,one,start)); CHECK(session.calls==1);
    CHECK(submit_route(session,4,one,start)=="42\nAuthorized deterministic skill selection.");
    CHECK(!submit_route(session,4,one,start+budget)); CHECK(session.calls==2);
    CHECK(select_scores({7,9},{0,1,2})==9);
    CHECK(select_scores({7,9},{0,2,1})==7);
    CHECK(!select_scores({7,9},{2,2,1})); // HOLD wins ties
    CHECK(!select_scores({7,9},{0,1}));
    CHECK(!select_scores({7,7},{0,1,2}));
    CHECK(!select_scores({0},{0,1}));
    CHECK(!select_scores({7},{0,std::nanf("")}));
    CHECK(!select_scores({7},{0,std::numeric_limits<float>::infinity()}));
    CHECK(!select_scores({}, {0}));
    struct Request { struct { struct { struct Action { std::uint64_t id; }; std::vector<Action> legal; } snapshot; } decision; int revision; };
    struct ScoreStub { unsigned calls=0; std::optional<std::string> accept(const Request& r,const std::string& s){++calls; if(r.revision!=4) return {}; return s;} } scoring;
    Request req{{{{{7},{9}}}},4};
    CHECK(submit_scores(scoring,req,{0,1,2},start,start+budget)=="9\nSelected highest-scored legal action.");
    CHECK(!submit_scores(scoring,req,{3,1,2},start,start+budget)); CHECK(scoring.calls==1);
    CHECK(!submit_scores(scoring,req,{0,1,2},start+budget,start+budget)); CHECK(scoring.calls==1);
    req.revision=3; CHECK(!submit_scores(scoring,req,{0,1,2},start,start+budget)); CHECK(scoring.calls==2);
    std::cout << "32768+128 target paths checked; maximum branch selections: " << max_steps << '\n';
}

#include "rules.hpp"
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
BuffDefinition buff(std::string rule,bool invert=false) {
    return {"test","mod","fixture","combat_stat_multiply","max_hp",rule,-.25,CatalogJson(invert?R"({"is_false_rule":true,"rule_data":{"float":75,"string":"crypts"}})":R"({"is_false_rule":false,"rule_data":{"float":75,"string":"crypts"}})").parse()};
}
int main(){
    RuleState s;
    CHECK(evaluate_rule(buff("always"),s)==Truth::active);
    CHECK(evaluate_rule(buff("always",true),s)==Truth::inactive);
    for(auto name:{"afflicted","virtued","no_trinkets","in_mode","in_dungeon","lightabove","lightbelow","novel"}) {
        CHECK(evaluate_rule(buff(name),s)==Truth::unknown);
        CHECK(evaluate_rule(buff(name,true),s)==Truth::unknown);
    }
    s.afflicted=false;s.virtued=true;s.no_trinkets=false;s.mode="normal";s.dungeon="crypts";s.light=80;
    CHECK(evaluate_rule(buff("afflicted",true),s)==Truth::active);
    CHECK(evaluate_rule(buff("virtued"),s)==Truth::active);
    CHECK(evaluate_rule(buff("no_trinkets"),s)==Truth::inactive);
    CHECK(evaluate_rule(buff("in_mode"),s)==Truth::inactive);
    CHECK(evaluate_rule(buff("in_dungeon"),s)==Truth::active);
    CHECK(evaluate_rule(buff("lightabove"),s)==Truth::active);
    CHECK(evaluate_rule(buff("lightbelow"),s)==Truth::inactive);
    s.light=74;CHECK(evaluate_rule(buff("lightbelow"),s)==Truth::active);
    s.light=75;CHECK(evaluate_rule(buff("lightabove",true),s)==Truth::unknown);
    s.light=101;CHECK(evaluate_rule(buff("lightbelow"),s)==Truth::unknown);
    auto malformed=buff("lightabove");malformed.raw.object.erase("rule_data");CHECK(evaluate_rule(malformed,s)==Truth::unknown);
    BuffIndex index{{"active",buff("always")},{"off",buff("afflicted")},{"unknown",buff("novel",true)}};
    auto rows=project_modifiers({"active","off","unknown","missing","active"},index,s);
    CHECK(rows.size()==5);CHECK(rows[0].amount==-.25);CHECK(rows[0].stat=="combat_stat_multiply");
    CHECK(!rows[1].amount&&rows[1].applicability==Truth::inactive);
    CHECK(!rows[2].amount&&rows[2].applicability==Truth::unknown);
    CHECK(!rows[3].amount&&rows[3].applicability==Truth::unknown);
    CHECK(rows[4].amount==-.25); // preserve repeated instances, never silently stack
    std::cout<<"conditional projection fixtures passed\n";
}

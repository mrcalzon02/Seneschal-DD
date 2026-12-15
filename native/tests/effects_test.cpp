#include "effects.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("sen-effects-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    auto rel=fs::path("effects/astral.effects.darkest");
    auto write=[&](const char* provider,const fs::path& p,const char* data){auto dest=dir/provider/p;fs::create_directories(dest.parent_path());std::ofstream(dest)<<data;};
    write("base",rel,"effect: .name \"Astral Mark\" .chance 100%\n");
    write("mod",rel,"effect: .name \"Astral Mark\" .target \"target\" .chance 140% .duration 3 .buff_ids mod_mark .on_hit true\neffect: .name \"Astral Heal\" .dotHpHeal 2 .duration combat_end\n");
    auto index=build_effect_index({{"base",dir/"base",rel},{"mod",dir/"mod",rel}});
    CHECK(index.size()==2); auto& mark=index.at("Astral Mark"); CHECK(mark.provider=="mod");
    auto chance=effect_number(mark,"chance"); CHECK(chance && chance->percent && chance->value==140);
    auto duration=effect_number(mark,"duration"); CHECK(duration && !duration->percent && duration->value==3);
    CHECK(!effect_number(index.at("Astral Heal"),"duration")); CHECK(!effect_number(mark,"missing"));
    CHECK(numeric_field("-33.5%")->value==-33.5); CHECK(numeric_field(".5")->value==.5);
    CHECK(!numeric_field("NaN")); CHECK(!numeric_field("12abc")); CHECK(!numeric_field("1e999")); CHECK(!numeric_field("%"));
    auto hero=fs::path("heroes/astral/astral.info.darkest");
    write("mod",hero,"combat_skill: .id \"nova\" .level 0 .effect \"Astral Mark\" \"Astral Heal\" \"Not Installed\"\n");
    auto skills=build_catalog({{"mod",dir/"mod",hero}}); CHECK(skills.size()==1);
    auto links=link_effects(skills[0],index); CHECK(!links.complete()); CHECK(links.resolved.size()==2); CHECK(links.missing==std::vector<std::string>{"Not Installed"});
    skills[0].fields.at("effect").pop_back(); CHECK(link_effects(skills[0],index).complete());
    auto other=fs::path("effects/other.effects.darkest");
    write("mod",other,"effect: .name \"Astral Mark\" .chance 200%\n");
    bool bad=false;try{build_effect_index({{"mod",dir/"mod",rel},{"mod",dir/"mod",other}});}catch(const std::exception&){bad=true;} CHECK(bad);
    write("mod",other,"effect: .name \"Bad\" .chance 100% .chance 200%\n");
    bad=false;try{read_effect_file({"mod",dir/"mod",other});}catch(const std::exception&){bad=true;} CHECK(bad);
    bad=false;try{read_effect_file({"mod",dir/"mod","../base/effects/astral.effects.darkest"});}catch(const std::exception&){bad=true;} CHECK(bad);
    fs::remove_all(dir); std::cout<<"effect catalogue fixtures passed\n";
}

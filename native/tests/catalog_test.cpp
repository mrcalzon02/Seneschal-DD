#include "catalog.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("sen-cat-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    auto rel=fs::path("heroes/astral/astral.info.darkest");
    auto write=[&](const char* provider,const char* data){auto p=dir/provider/rel;fs::create_directories(p.parent_path());std::ofstream(p)<<data;};
    write("base","combat_skill: .id \"star\" .level 0 .atk 90% .effect \"old effect\"\n");
    write("mod","weapon: .dmg 3 7\ncombat_skill: .id \"star\" .level 0 .atk 105% .effect \"new effect\" \"other effect\"\ncombat_skill: .id \"nova\" .level 0 .target @1234\n");
    auto rows=build_catalog({{"base",dir/"base",rel},{"mod",dir/"mod",rel}});
    CHECK(rows.size()==2); CHECK(rows[0].provider=="mod"); CHECK(rows[0].fields.at("atk")[0]=="105%"); CHECK(rows[0].fields.at("effect").size()==2);
    CHECK(rows[1].name_key()=="combat_skill_name_astral_nova");
    CHECK(localized_name(rows[1],[](auto key)->std::optional<std::string>{return key=="combat_skill_name_astral_nova"?std::optional<std::string>("Astral Nova"):std::nullopt;})=="Astral Nova");
    CHECK(!localized_name(rows[1],[](auto key)->std::optional<std::string>{return key;}));
    CHECK(!localized_name(rows[1],[](auto)->std::optional<std::string>{return "error_not_localized";}));
    CHECK(!localized_name(rows[1],[](auto)->std::optional<std::string>{return {};}));
    write("mod","combat_skill: .id \"star\" .level 0\ncombat_skill: .id \"star\" .level 0\n");
    bool bad=false;try{build_catalog({{"mod",dir/"mod",rel}});}catch(const std::exception&){bad=true;} CHECK(bad);
    write("mod","combat_skill: .id \"unterminated .level 0\n");
    bad=false;try{build_catalog({{"mod",dir/"mod",rel}});}catch(const std::exception&){bad=true;} CHECK(bad);
    bad=false;try{read_hero_file({"mod",dir/"mod","../outside.info.darkest"});}catch(const std::exception&){bad=true;} CHECK(bad);
    fs::remove_all(dir);std::cout<<"catalog fixtures passed\n";
}

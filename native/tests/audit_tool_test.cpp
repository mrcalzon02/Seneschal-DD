#include "audit_tool.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace seneschal;
#define CHECK(x) do { if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);} } while(0)
int main(){
    namespace fs=std::filesystem;
    auto dir=fs::temp_directory_path()/("sen-audit-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    auto write=[&](const fs::path& p,const std::string& data){auto dest=dir/p;fs::create_directories(dest.parent_path());std::ofstream(dest)<<data;};
    auto run=[&](std::vector<std::string> args,int expected,const std::string& msg){std::ostringstream out;CHECK(run_content_audit(args,out)==expected);CHECK(out.str().find(msg)!=std::string::npos);return out.str();};
    run({"--help"},0,"Read-only");run({},2,"expected provider/root pairs");run({"bad id",dir.string()},2,"invalid provider");
    const std::vector<std::string> args{"base",dir.string()};
    run(args,3,"no supported hero files");
    write("heroes/astral/astral.info.darkest","combat_skill: .id nova .level 0 .effect Mark\n");
    run(args,4,"MISSING: astral/nova: effect Mark");
    write("effects/a.effects.darkest","effect: .name Mark\n");
    run(args,0,"PASS: supported catalogue references only");
    write("effects/a.effects.darkest","invalid effect\n");
    write("shared/buffs/b.buffs.json","{invalid}");
    auto report=run(args,3,"2 file failures; dependency audit skipped");CHECK(report.find("effects/a.effects.darkest")!=std::string::npos);CHECK(report.find("shared/buffs/b.buffs.json")!=std::string::npos);CHECK(report.find("MISSING:")==std::string::npos);
    CHECK(audit_text("a\nb\x1b")=="a\\x0ab\\x1b");
    fs::remove_all(dir);std::cout<<"audit tool fixtures passed\n";
}

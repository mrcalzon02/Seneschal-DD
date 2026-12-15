#pragma once
#include "bridge.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <locale>

namespace seneschal {
enum class Origin : unsigned { verified, human, uncertain, pending };
struct Episode {
    std::uint64_t session, command, revision, actor, target;
    Origin origin;
    Kind kind;
    Scene before, after;
};
// One trusted writer, one campaign-specific file. Close/flush detects ordinary
// I/O errors but does not promise power-loss durability or tamper resistance.
class Archive {
    std::filesystem::path path_;
    std::uint64_t campaign_;
    std::vector<Episode> records_;
    bool healthy_ = true;
    std::optional<Episode> pending_;
    std::size_t limit_;
    std::uintmax_t bytes_ = 0;
    static constexpr std::size_t capacity_ = 4096;
    static std::string encode(const Episode& e) {
        std::ostringstream out; out.imbue(std::locale::classic());
        out << e.session << ' ' << e.command << ' ' << e.revision << ' ' << e.actor << ' ' << e.target << ' '
            << static_cast<unsigned>(e.origin) << ' ' << static_cast<unsigned>(e.kind) << ' '
            << static_cast<unsigned>(e.before) << ' ' << static_cast<unsigned>(e.after);
        return out.str();
    }
    static bool valid(const Episode& e) {
        return e.session && static_cast<unsigned>(e.origin)<=3 && static_cast<unsigned>(e.kind)<=2 &&
            static_cast<unsigned>(e.before)<=4 && static_cast<unsigned>(e.after)<=4 &&
            (e.origin==Origin::human ? e.command==0 && !e.actor && !e.target : e.command && e.target) &&
            (e.origin!=Origin::verified || (e.before!=Scene::unknown && e.after!=Scene::unknown)) &&
            (e.origin!=Origin::pending || (e.before!=Scene::unknown && e.after==Scene::unknown));
    }
    bool admissible(const Episode& e) const {
        if (!valid(e) || records_.size()>=limit_) return false;
        if(pending_) {
            const auto& p=*pending_;
            return (e.origin==Origin::verified || e.origin==Origin::uncertain) &&
                e.session==p.session && e.command==p.command && e.actor==p.actor && e.target==p.target &&
                e.kind==p.kind && e.before==p.before &&
                (e.origin==Origin::verified ? e.revision>p.revision : e.revision==p.revision && e.after==Scene::unknown);
        }
        if(e.origin==Origin::pending && records_.size()+2>limit_) return false;
        for (const auto& old:records_) {
            if(old.session!=e.session) continue;
            if(old.revision>e.revision || (e.command && old.command==e.command)) return false;
        }
        return true;
    }
    void remember(const Episode& e) {
        records_.push_back(e);
        if(e.origin==Origin::pending) pending_=e;
        else if(pending_) pending_.reset();
    }
    std::string header() const { return "SEN-EPISODES-1 " + std::to_string(campaign_); }
    void write(std::string_view line, std::ios::openmode mode) {
        std::ofstream out(path_,std::ios::binary|mode);
        out.write(line.data(),static_cast<std::streamsize>(line.size())); out.put('\n');
        out.close(); if(!out) throw std::runtime_error("Episode archive write failed");
    }
public:
    Archive(const std::filesystem::path& path, std::uint64_t campaign, std::size_t limit=capacity_):path_(path),campaign_(campaign),limit_(limit) {
        if(limit_<2 || limit_>capacity_) throw std::invalid_argument("Invalid archive capacity");
        if(!campaign_) throw std::invalid_argument("Campaign ID required");
        if(!std::filesystem::exists(path_)) { write(header(),std::ios::out); bytes_=header().size()+1; return; }
        if(!std::filesystem::is_regular_file(path_) || std::filesystem::file_size(path_)>1024*1024) throw std::runtime_error("Invalid archive size or type");
        std::ifstream in(path_,std::ios::binary); std::string line;
        if(!std::getline(in,line) || in.eof() || line!=header()) throw std::runtime_error("Archive campaign or version mismatch");
        while(std::getline(in,line)) {
            if(in.eof() || line.size()>160) throw std::runtime_error("Incomplete or oversized episode");
            Episode e{}; unsigned origin,kind,before,after;
            std::istringstream row(line); row.imbue(std::locale::classic());
            if(!(row>>e.session>>e.command>>e.revision>>e.actor>>e.target>>origin>>kind>>before>>after) || origin>3 || kind>2 || before>4 || after>4) throw std::runtime_error("Malformed episode");
            e.origin=static_cast<Origin>(origin); e.kind=static_cast<Kind>(kind); e.before=static_cast<Scene>(before); e.after=static_cast<Scene>(after);
            if(encode(e)!=line || !admissible(e)) throw std::runtime_error("Invalid episode sequence");
            remember(e);
        }
        if(!in.eof() || in.bad()) throw std::runtime_error("Episode archive read failed");
        bytes_=std::filesystem::file_size(path_);
    }
    Archive(const Archive&)=delete;
    Archive& operator=(const Archive&)=delete;
    bool append(const Episode& e) {
        if(!healthy_ || !admissible(e)) { healthy_=false; return false; }
        try {
            if(!std::filesystem::is_regular_file(path_) || std::filesystem::file_size(path_)!=bytes_)
                throw std::runtime_error("Archive changed outside writer");
            auto line=encode(e); write(line,std::ios::app); bytes_+=line.size()+1; remember(e);
        }
        catch(...) { healthy_=false; return false; }
        return true;
    }
    bool can_begin() const { return healthy_ && !pending_ && records_.size()+2<=limit_; }
    bool can_handoff() const { return healthy_ && !pending_ && records_.size()<limit_; }
    const std::optional<Episode>& pending() const { return pending_; }
    bool recover_unknown() {
        if(!pending_) return false;
        auto e=*pending_; e.origin=Origin::uncertain;
        return append(e);
    }
    bool healthy() const { return healthy_; }
    std::size_t size() const { return records_.size(); }
    // Most recent verified observations from the same scene. Exclude active
    // context by its oldest revision in the current session. No tactical score.
    std::vector<Episode> recall(Scene scene,std::uint64_t session,std::uint64_t active_from,std::size_t limit=4) const {
        std::vector<Episode> out;
        for(auto it=records_.rbegin();it!=records_.rend() && out.size()<std::min<std::size_t>(limit,4);++it) {
            if(it->origin==Origin::verified && it->before==scene && (it->session!=session || it->revision<active_from)) out.push_back(*it);
        }
        return out;
    }
};
} // namespace seneschal

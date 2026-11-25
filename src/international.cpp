#include "mercator/eu4/history.hpp"
#include "mercator/eu4/data_files.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace mercator::eu4 {
namespace {
script::Document read_history(const DataFiles& files,const std::filesystem::path& path) {
  std::ifstream in(files.resolve(path),std::ios::binary);
  if(!in) throw std::runtime_error("Cannot open history "+display_path(path));
  return script::parse(std::string(std::istreambuf_iterator<char>(in),{}),display_path(path));
}
void include(std::vector<std::string>& side,const std::string& tag) {
  if(std::find(side.begin(),side.end(),tag)==side.end()) side.push_back(tag);
}
}
InternationalHistory load_international_history(const DataFiles& files,std::uint32_t date) {
  InternationalHistory result;
  for(const auto& path : files.list("history/diplomacy",".txt")) {
    const auto doc=read_history(files,path);
    for(auto id : doc.children(0)) {
      const auto& node=doc.nodes[id];
      const auto first=doc.scalar(id,"first"), second=doc.scalar(id,"second");
      const auto start_key=doc.scalar(id,"start_date"), end_key=doc.scalar(id,"end_date");
      const auto start=script::date_key(start_key), end=script::date_key(end_key);
      if(first.empty() || second.empty() || (!start_key.empty() && !start) || (!end_key.empty() && !end)) {
        result.diagnostics.push_back(doc.source+":"+std::to_string(node.line)+": unmodeled diplomacy entry "+node.key);
        continue;
      }
      if(start<=date && (!end || date<end))
        result.active_relations.push_back({node.key,std::string(first),std::string(second),start,end});
    }
  }
  for(const auto& path : files.list("history/wars",".txt")) {
    const auto doc=read_history(files,path);
    HistoricalWar war;
    war.name=doc.scalar(0,"name");
    for(auto goal : doc.children(0,"war_goal")) {
      war.goal=doc.scalar(goal,"type");
      war.casus_belli=doc.scalar(goal,"casus_belli");
    }
    std::vector<std::pair<unsigned,unsigned>> dates;
    for(auto id : doc.children(0)) {
      const auto& n=doc.nodes[id];
      const auto when=n.block ? script::date_key(n.key) : 0;
      if(when && when<=date) dates.emplace_back(when,id);
    }
    std::sort(dates.begin(),dates.end());
    for(const auto& [when,id] : dates) for(auto child : doc.children(id)) {
      const auto& n=doc.nodes[child];
      if(n.key=="add_attacker") include(war.attackers,n.value);
      else if(n.key=="add_defender") include(war.defenders,n.value);
      else if(n.key=="rem_attacker" || n.key=="remove_attacker") std::erase(war.attackers,n.value);
      else if(n.key=="rem_defender" || n.key=="remove_defender") std::erase(war.defenders,n.value);
      else result.diagnostics.push_back(doc.source+":"+std::to_string(n.line)+": unmodeled war entry "+n.key);
    }
    if(!war.attackers.empty() && !war.defenders.empty()) result.active_wars.push_back(std::move(war));
  }
  return result;
}
}

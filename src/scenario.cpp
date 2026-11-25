#include "mercator/eu4/scenario.hpp"
#include "mercator/eu4/data_files.hpp"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <unordered_map>
#include <stdexcept>

namespace mercator::eu4 {
namespace {
using namespace std::filesystem;
script::Document read_script(const path& file) {
  std::ifstream input(file,std::ios::binary);
  if(!input) throw std::runtime_error("Cannot open " + display_path(file));
  return script::parse(std::string(std::istreambuf_iterator<char>(input),{}),display_path(file));
}
int integer(std::string_view value) {
  int result=0;
  if(value.empty()) return 0;
  const auto [end,error]=std::from_chars(value.data(),value.data()+value.size(),result);
  if(error!=std::errc{} || end!=value.data()+value.size()) throw std::runtime_error("Invalid integer: "+std::string(value));
  return result;
}
void country_history(Country& country,const script::Document& doc,std::uint32_t date) {
  std::vector<std::pair<unsigned,unsigned>> blocks;
  for(auto id : doc.children(0)) {
    const auto& node=doc.nodes[id];
    const auto when=node.block ? script::date_key(node.key) : 0;
    if(when && when<=date) blocks.emplace_back(when,id);
  }
  std::sort(blocks.begin(),blocks.end());
  blocks.insert(blocks.begin(),{0,0});
  const auto leader=[&](unsigned child,unsigned when) {
    HistoricalLeader value;
    value.name=doc.scalar(child,"name");
    value.type=doc.scalar(child,"type");
    value.from=when;
    value.death=script::date_key(doc.scalar(child,"death_date"));
    auto maneuver=doc.scalar(child,"maneuver");
    if(maneuver.empty()) maneuver=doc.scalar(child,"manuever");
    value.pips={integer(doc.scalar(child,"fire")),integer(doc.scalar(child,"shock")),
                integer(maneuver),integer(doc.scalar(child,"siege"))};
    country.leaders.push_back(std::move(value));
  };
  for(const auto& [when,id] : blocks) for(auto child : doc.children(id)) {
    const auto& n=doc.nodes[child];
    if(n.key=="capital") country.capital=integer(n.value);
    else if(n.key=="government_rank") country.rank=integer(n.value);
    else if(n.key=="government") country.government=n.value;
    else if(n.key=="technology_group") country.technology_group=n.value;
    else if(n.key=="unit_type") country.unit_type=n.value;
    else if(n.key=="primary_culture") country.culture=n.value;
    else if(n.key=="religion") country.religion=n.value;
    else if(n.block && n.key=="leader") leader(child,when);
    else if(n.block && (n.key=="monarch" || n.key=="heir")) {
      Person person;
      person.name=doc.scalar(child,"name");
      person.dynasty=doc.scalar(child,"dynasty");
      person.birth_date=doc.scalar(child,"birth_date");
      person.skills={integer(doc.scalar(child,"adm")),integer(doc.scalar(child,"dip")),integer(doc.scalar(child,"mil"))};
      (n.key=="monarch" ? country.ruler : country.heir)=std::move(person);
      for(auto nested : doc.children(child,"leader")) if(doc.nodes[nested].block) leader(nested,when);
    } else if(!n.key.empty() && !script::date_key(n.key) &&
              std::find(country.unhandled_history_keys.begin(),country.unhandled_history_keys.end(),n.key)==country.unhandled_history_keys.end()) {
      country.unhandled_history_keys.push_back(n.key);
    }
  }
}
}

Scenario load_scenario(const std::filesystem::path& root,std::uint32_t date) {
  return load_scenario(DataFiles(root),date);
}
Scenario load_scenario(const DataFiles& data,std::uint32_t date) {
  Scenario result;
  result.date=date;
  result.map=load_map(data);
  result.geography=load_geography(data,result.map);
  result.international=load_international_history(data,date);
  result.provinces=load_province_history(data,date,static_cast<unsigned>(result.map.provinces.size()-1));
  result.countries.emplace_back();
  std::unordered_map<std::string,unsigned> tags;
  for(const auto& file : data.list("common/country_tags",".txt")) {
    const auto registry=read_script(data.resolve(file));
    for(auto id : registry.children(0)) {
      const auto& node=registry.nodes[id];
      if(node.key.size()!=3 || node.block) continue;
      if(!tags.emplace(node.key,static_cast<unsigned>(result.countries.size())).second)
        throw std::runtime_error("Duplicate country tag: "+node.key);
      Country country;
      country.tag=country.name=node.key;
      country.definition=node.value;
      const path relative(node.value);
      if(relative.has_root_path() || std::find(relative.begin(),relative.end(),path(".."))!=relative.end())
        throw std::runtime_error("Invalid country definition path: "+node.value);
      const auto definition=read_script(data.resolve("common"/relative));
      const auto colors=definition.children(0,"color");
      if(colors.size()!=1) throw std::runtime_error("Missing or duplicate color: "+definition.source);
      const auto channels=definition.children(colors.front());
      if(channels.size()!=3) throw std::runtime_error("Invalid color: "+definition.source);
      for(std::size_t i=0;i<3;++i) {
        const int channel=integer(definition.nodes[channels[i]].value);
        if(channel<0 || channel>255) throw std::runtime_error("Invalid color channel: "+definition.source);
        country.color[i]=static_cast<unsigned char>(channel);
      }
      auto flag=std::filesystem::path("gfx")/"flags"/(country.tag+".tga");
      if(!data.resolve(flag).empty()) country.flag=std::move(flag);
      result.countries.push_back(std::move(country));
    }
  }
  for(const auto& file : data.list("history/countries",".txt")) {
    const auto found=tags.find(display_path(file.filename()).substr(0,3));
    if(found!=tags.end()) country_history(result.countries[found->second],read_script(data.resolve(file)),date);
  }
  auto localization=data.list("localisation",".yml");
  const auto replacements=data.list("localisation/replace",".yml");
  localization.insert(localization.end(),replacements.begin(),replacements.end());
  for(const auto& file : localization) {
    if(!display_path(file.stem()).ends_with("_l_english")) continue;
    std::ifstream input(data.resolve(file),std::ios::binary);
    for(std::string line; std::getline(input,line);) {
      const auto start=line.find_first_not_of(" \t");
      if(start==line.npos || line.size()-start<5 || line[start+3]!=':') continue;
      const auto found=tags.find(line.substr(start,3));
      if(found==tags.end()) continue;
      const auto first=line.find('"',start+4), last=line.rfind('"');
      if(first!=line.npos && last>first) result.countries[found->second].name=line.substr(first+1,last-first-1);
    }
  }
  result.owner.resize(result.provinces.size());
  for(const auto& province : result.provinces) {
    if(province.owner.empty() || province.owner=="---") continue;
    const auto found=tags.find(province.owner);
    if(found!=tags.end()) result.owner[province.original_id]=found->second;
    else result.unresolved_owner_tags.push_back(province.owner);
  }
  auto& unresolved=result.unresolved_owner_tags;
  std::sort(unresolved.begin(),unresolved.end());
  unresolved.erase(std::unique(unresolved.begin(),unresolved.end()),unresolved.end());
  return result;
}
}

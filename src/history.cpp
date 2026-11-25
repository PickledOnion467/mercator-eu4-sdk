#include "mercator/eu4/history.hpp"
#include "mercator/eu4/data_files.hpp"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace mercator::eu4 {
ProvinceHistory evaluate_province(const script::Document& document, std::uint16_t id, std::uint32_t date) {
  ProvinceHistory out; out.original_id=id;
  auto apply=[&](std::uint32_t parent) {
    for(auto child : document.children(parent)) {
      const auto& n=document.nodes[child];
      const auto record_unhandled=[&] {
        if(!n.key.empty() && !script::date_key(n.key) &&
           std::find(out.unhandled_history_keys.begin(),out.unhandled_history_keys.end(),n.key)==out.unhandled_history_keys.end())
          out.unhandled_history_keys.push_back(n.key);
      };
      if(n.block) { record_unhandled(); continue; }
      auto set_number=[&](int& target) { int value=0; auto [end,ec]=std::from_chars(n.value.data(),n.value.data()+n.value.size(),value); if(ec==std::errc{} && end==n.value.data()+n.value.size()) target=value; };
      if(n.key=="owner") out.owner=n.value;
      else if(n.key=="controller") out.controller=n.value;
      else if(n.key=="culture") out.culture=n.value;
      else if(n.key=="religion") out.religion=n.value;
      else if(n.key=="trade_goods") out.trade_goods=n.value;
      else if(n.key=="base_tax") set_number(out.base_tax);
      else if(n.key=="base_production") set_number(out.base_production);
      else if(n.key=="base_manpower") set_number(out.base_manpower);
      else if(n.key=="add_base_tax") { int v=0; set_number(v); out.base_tax+=v; }
      else if(n.key=="add_base_production") { int v=0; set_number(v); out.base_production+=v; }
      else if(n.key=="add_base_manpower") { int v=0; set_number(v); out.base_manpower+=v; }
      else if(n.key=="add_core") out.cores.push_back(n.value);
      else if(n.key=="remove_core") std::erase(out.cores,n.value);
      else if(n.key=="add_claim") out.claims.push_back(n.value);
      else if(n.key=="remove_claim") std::erase(out.claims,n.value);
      else record_unhandled();
    }
  };
  apply(0);
  std::vector<std::pair<std::uint32_t,std::uint32_t>> dated;
  for(auto child : document.children(0)) if(document.nodes[child].block) { auto when=script::date_key(document.nodes[child].key); if(when && when<=date) dated.emplace_back(when,child); }
  std::stable_sort(dated.begin(),dated.end());
  for(auto [when,child] : dated) apply(child);
  if(out.controller.empty()) out.controller=out.owner;
  return out;
}
std::vector<ProvinceHistory> load_province_history(const std::filesystem::path& root, std::uint32_t date, std::uint32_t max_id) {
  return load_province_history(DataFiles(root),date,max_id);
}
std::vector<ProvinceHistory> load_province_history(const DataFiles& files,std::uint32_t date,std::uint32_t max_id) {
  std::vector<ProvinceHistory> result(max_id+1);
  for(const auto& entry : files.list("history/provinces",".txt")) {
    const auto name=display_path(entry.filename());
    std::uint32_t id=0; auto [end,ec]=std::from_chars(name.data(),name.data()+name.size(),id);
    if(ec!=std::errc{} || id==0 || id>max_id || id>UINT16_MAX || (end!=name.data()+name.size() && *end!=' ' && *end!='-')) continue;
    std::ifstream file(files.resolve(entry),std::ios::binary);
    if(!file || result[id].original_id)
      throw std::runtime_error("Unreadable or duplicate province history: "+name);
    std::string contents(std::istreambuf_iterator<char>{file},{});
    result[id]=evaluate_province(script::parse(contents,display_path(files.resolve(entry))),static_cast<std::uint16_t>(id),date);
  }
  return result;
}
}

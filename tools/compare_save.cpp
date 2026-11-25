#include "mercator/eu4/save.hpp"
#include "mercator/eu4/scenario.hpp"
#include <charconv>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) {
  if(argc!=4 && argc!=5) { std::cerr<<"Usage: eu4_compare_save GAME_ROOT TEXT_GAMESTATE OUTPUT.tsv [TEXT_META]\n"; return 2; }
  try {
    using namespace mercator::eu4;
    std::ifstream in(argv[2],std::ios::binary);
    if(!in) throw std::runtime_error("Cannot open save state");
    const auto doc=parse_text_save(std::string(std::istreambuf_iterator<char>(in),{}),argv[2]);
    auto date=script::date_key(doc.scalar(0,"date"));
    std::string player(doc.scalar(0,"player"));
    if(argc==5) {
      std::ifstream metadata(argv[4],std::ios::binary);
      if(!metadata) throw std::runtime_error("Cannot open save metadata");
      const auto meta=parse_text_save(std::string(std::istreambuf_iterator<char>(metadata),{}),argv[4]);
      const auto meta_date=script::date_key(meta.scalar(0,"date"));
      if(date && meta_date && date!=meta_date) throw std::runtime_error("Save date differs between metadata and gamestate");
      if(!date) date=meta_date;
      if(player.empty()) player=meta.scalar(0,"player");
    }
    if(!date) throw std::runtime_error("Missing or invalid gamestate date");
    const auto snapshot=load_scenario(argv[1],date);
    const auto province_blocks=doc.children(0,"provinces");
    if(province_blocks.size()!=1 || !doc.nodes[province_blocks.front()].block)
      throw std::runtime_error("Expected one provinces block");
    std::ofstream out(argv[3],std::ios::binary);
    out<<"province_id\tfield\tsdk\tsave\n";
    unsigned compared=0, mismatches=0;
    std::vector<bool> seen(snapshot.provinces.size());
    for(auto node : doc.children(province_blocks.front())) {
      const auto& entry=doc.nodes[node];
      std::string_view key=entry.key;
      if(key.starts_with('-')) key.remove_prefix(1);
      unsigned id=0;
      const auto [end,error]=std::from_chars(key.data(),key.data()+key.size(),id);
      if(error!=std::errc{} || end!=key.data()+key.size() || !id || !entry.block) continue;
      if(id>=snapshot.provinces.size()) {
        out<<id<<"\tprovince_id\toutside SDK range\tpresent\n";
        ++mismatches;
        continue;
      }
      if(seen[id]) throw std::runtime_error("Duplicate save province ID");
      seen[id]=true;
      ++compared;
      const auto& province=snapshot.provinces[id];
      const auto match=[&](std::string_view field,std::string_view value,bool compare_missing=false) {
        auto actual=doc.scalar(node,field);
        if(actual.empty() && !compare_missing) return;
        if(actual=="---") actual={};
        if(value=="---") value={};
        if(actual!=value) {
          out<<id<<'\t'<<field<<'\t'<<value<<'\t'<<actual<<'\n';
          ++mismatches;
        }
      };
      match("owner",province.owner,true);
      match("controller",province.controller);
      match("culture",province.culture);
      match("religion",province.religion);
      match("trade_goods",province.trade_goods);
    }
    const auto countries=doc.children(0,"countries");
    std::cout<<"date="<<date<<" player="<<player
             <<" save_countries="<<(countries.size()==1 ? doc.children(countries.front()).size() : 0)
             <<" compared_provinces="<<compared<<" differing_fields="<<mismatches<<'\n';
    return out && compared ? 0 : 1;
  } catch(const std::exception& error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}

#include "mercator/eu4/data_files.hpp"
#include "mercator/eu4/script.hpp"
#include <fstream>
#include <iostream>
#include <set>

int main(int argc,char** argv) {
  if(argc!=3) {
    std::cerr<<"Usage: eu4_inventory GAME_ROOT OUTPUT.tsv\n";
    return 2;
  }
  using namespace mercator::eu4;
  try {
    const DataFiles files(argv[1]);
    std::ofstream out(argv[2],std::ios::binary);
    if(!out) return 1;
    out<<"category\tkey\tfile\tline\n";
    unsigned parsed=0, failed=0;
    for(const auto* directory : {"common/scripted_triggers","common/scripted_effects","common/scripted_functions",
        "common/event_modifiers","common/static_modifiers","common/timed_modifiers","common/triggered_modifiers",
        "common/opinion_modifiers","common/province_triggered_modifiers","common/ai_attitudes",
        "common/ai_army","common/ai_personalities","events","decisions","missions"}) {
      for(const auto& file : files.list(directory,".txt")) try {
        std::ifstream in(files.resolve(file),std::ios::binary);
        if(!in) throw std::runtime_error("Cannot open inventory input");
        const auto doc=script::parse(std::string(std::istreambuf_iterator<char>(in),{}),file.generic_string());
        ++parsed;
        std::set<std::pair<std::string_view,std::string_view>> seen;
        for(unsigned id=1;id<doc.nodes.size();++id) {
          const auto& node=doc.nodes[id];
          if(node.key.empty()) continue;
          std::string_view category="observed_key";
          if(!node.parent) category=directory;
          else if(node.key=="ai_will_do" || node.key=="ai_weight" || node.key=="ai_chance") category="ai_weight_block";
          else if(node.block && (node.key=="ROOT" || node.key=="FROM" || node.key=="PREV" || node.key=="THIS" ||
                  node.key.starts_with("any_") || node.key.starts_with("every_") || node.key.starts_with("random_"))) category="scope_candidate";
          else for(auto parent=node.parent;parent;parent=doc.nodes[parent].parent) {
            const auto& key=doc.nodes[parent].key;
            if(key=="trigger" || key=="limit" || key=="potential" || key=="allow") { category="trigger_context"; break; }
            if(key=="effect" || key=="immediate" || key=="option") { category="effect_context"; break; }
          }
          if(seen.emplace(category,node.key).second) out<<category<<'\t'<<node.key<<'\t'<<doc.source<<'\t'<<node.line<<'\n';
          if(node.key=="id" && std::string_view(directory)=="events" && node.parent && doc.nodes[node.parent].key.ends_with("_event"))
            out<<"event_id\t"<<node.value<<'\t'<<doc.source<<'\t'<<node.line<<'\n';
        }
      } catch(const std::exception& error) {
        ++failed;
        std::cerr<<file.string()<<": "<<error.what()<<'\n';
        out<<"parse_failure\t\t"<<file.generic_string()<<"\t0\n";
      }
    }
    std::cout<<parsed<<" script files inventoried, "<<failed<<" parse failures\n";
    return out && parsed ? 0 : 1;
  } catch(const std::exception& error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}

#include "mercator/eu4/definitions.hpp"
#include <fstream>
#include <stdexcept>
#include <unordered_set>

namespace mercator::eu4 {
StaticDefinitions load_static_definitions(const DataFiles& files) {
  StaticDefinitions result;
  for(const auto* category : {"units","technologies","ideas","buildings","advisortypes","religions",
      "religious_reforms","religious_conversions","cultures","government_reforms","government_mechanics",
      "governments","estates","estate_privileges","institutions","policies","tradegoods","cb_types",
      "peace_treaties","diplomatic_actions","new_diplomatic_actions","missions","disasters","static_modifiers",
      "event_modifiers","triggered_modifiers","mercenary_companies"}) {
    const bool mission=std::string_view(category)=="missions";
    const auto directory=mission ? std::filesystem::path("missions") : std::filesystem::path("common")/category;
    for(const auto& file : files.list(directory,".txt")) {
      try {
        std::ifstream in(files.resolve(file),std::ios::binary);
        if(!in) throw std::runtime_error("Cannot open definition file: "+display_path(file));
        auto doc=script::parse(std::string(std::istreambuf_iterator<char>(in),{}),display_path(file));
        const auto index=static_cast<unsigned>(result.documents.size());
        if(std::string_view(category)=="units") {
          result.entries.push_back({category,display_path(file.stem()),index,0});
        } else {
          for(auto id : doc.children(0)) {
            const auto& node=doc.nodes[id];
            if(!node.block || node.key.empty()) continue;
            result.entries.push_back({category,node.key,index,id});
          }
        }
        result.documents.push_back(std::move(doc));
      } catch(const std::exception& error) {
        result.diagnostics.push_back(error.what());
      }
    }
  }
  std::unordered_set<std::string_view> buildings;
  for(const auto& entry : result.entries)
    if(entry.category=="buildings") buildings.insert(entry.identifier);
  for(const auto& entry : result.entries) if(entry.category=="buildings") {
    const auto& doc=result.documents[entry.document];
    const auto prerequisite=doc.scalar(entry.node,"previous");
    if(!prerequisite.empty() && !buildings.contains(prerequisite))
      result.diagnostics.push_back(doc.source+":"+std::to_string(doc.nodes[entry.node].line)+
        ": missing building prerequisite "+std::string(prerequisite)+" for "+entry.identifier);
  }
  return result;
}
}

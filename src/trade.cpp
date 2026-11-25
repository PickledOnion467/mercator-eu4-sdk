#include "mercator/eu4/trade.hpp"
#include "mercator/eu4/script.hpp"
#include <charconv>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

namespace mercator::eu4 {
TradeNetwork load_trade(const DataFiles& files,unsigned max_province) {
  TradeNetwork result;
  result.nodes.emplace_back();
  result.province_node.resize(std::size_t(max_province)+1);
  result.outgoing_offsets={0,0};
  std::unordered_map<std::string,unsigned> lookup;
  std::vector<std::string> destinations;
  for(const auto& file : files.list("common/tradenodes",".txt")) {
    std::ifstream in(files.resolve(file),std::ios::binary);
    if(!in) throw std::runtime_error("Cannot read "+file.string());
    const auto doc=script::parse(std::string(std::istreambuf_iterator<char>(in),{}),file.string());
    auto province=[&](unsigned child) {
      const auto& node=doc.nodes[child];
      unsigned id=0;
      const auto [end,error]=std::from_chars(node.value.data(),node.value.data()+node.value.size(),id);
      if(error!=std::errc{} || end!=node.value.data()+node.value.size() || !id || id>max_province)
        throw std::runtime_error(file.string()+":"+std::to_string(node.line)+": invalid trade province");
      return id;
    };
    for(auto id : doc.children(0)) {
      const auto& entry=doc.nodes[id];
      const auto index=static_cast<unsigned>(result.nodes.size());
      if(!entry.block || !lookup.emplace(entry.key,index).second)
        throw std::runtime_error("Malformed or duplicate trade node: "+entry.key);
      TradeNode node{entry.key,0,doc.scalar(id,"inland")=="yes"};
      for(auto child : doc.children(id)) {
        const auto& field=doc.nodes[child];
        if(field.key=="location") node.location=province(child);
        else if(field.key=="members") for(auto member : doc.children(child)) {
          auto& membership=result.province_node[province(member)];
          if(membership && membership!=index) throw std::runtime_error("Overlapping trade membership: "+entry.key);
          membership=index;
        }
        else if(field.key=="outgoing") {
          TradeRoute route;
          route.path_begin=static_cast<unsigned>(result.route_provinces.size());
          for(auto block : doc.children(child,"path"))
            for(auto point : doc.children(block)) result.route_provinces.push_back(province(point));
          route.path_end=static_cast<unsigned>(result.route_provinces.size());
          result.routes.push_back(route);
          destinations.emplace_back(doc.scalar(child,"name"));
        }
      }
      if(!node.location) throw std::runtime_error("Missing trade node location: "+entry.key);
      result.nodes.push_back(std::move(node));
      result.outgoing_offsets.push_back(static_cast<unsigned>(result.routes.size()));
    }
  }
  if(lookup.empty()) throw std::runtime_error("No trade nodes found");
  for(std::size_t i=0;i<destinations.size();++i) {
    const auto found=lookup.find(destinations[i]);
    if(found==lookup.end()) throw std::runtime_error("Unknown trade route destination: "+destinations[i]);
    result.routes[i].destination=found->second;
  }
  return result;
}
}

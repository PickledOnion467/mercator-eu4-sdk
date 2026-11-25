#pragma once
#include "mercator/eu4/data_files.hpp"
#include <cstdint>

namespace mercator::eu4 {
struct TradeNode { std::string name; unsigned location=0; bool inland=false; };
struct TradeRoute { unsigned destination=0, path_begin=0, path_end=0; };
struct TradeNetwork {
  std::vector<TradeNode> nodes; // Zero denotes no node.
  std::vector<unsigned> outgoing_offsets, province_node, route_provinces;
  std::vector<TradeRoute> routes;
};
TradeNetwork load_trade(const DataFiles& files,unsigned max_province);
}

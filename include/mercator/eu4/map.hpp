#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace mercator::eu4 {
class DataFiles;
struct Province { std::uint32_t rgb = 0; bool sea = false; bool lake = false; bool wasteland = false;
  std::uint32_t min_x = UINT32_MAX, min_y = UINT32_MAX, max_x = 0, max_y = 0, pixel_count = 0;
  double centroid_x = 0, centroid_y = 0;
};
struct Connection { std::uint16_t to = 0; std::uint16_t through = 0; std::uint8_t kind = 0; }; // 0 natural, 1 sea strait, 2 canal, 3 other special
struct Graph { std::vector<std::uint32_t> offsets; std::vector<Connection> edges;
  auto begin(std::uint16_t id) const { return edges.begin()+offsets.at(id); }
  auto end(std::uint16_t id) const { return edges.begin()+offsets.at(std::size_t(id)+1); }
};
struct Map {
  std::uint32_t width = 0, height = 0;
  std::vector<Province> provinces; // Indexed by EU4 province ID; slot zero is empty.
  std::vector<std::uint16_t> pixels; // Row major, top to bottom; zero means undefined.
  std::uint32_t duplicate_colors = 0;
  std::uint32_t definitions_above_limit = 0;
  Graph geometry, traversable;
  std::uint16_t at(std::uint32_t x, std::uint32_t y) const { return pixels.at(std::size_t(y)*width+x); }
};
Map load_map(const std::filesystem::path& game_root);
Map load_map(const DataFiles& files);
}

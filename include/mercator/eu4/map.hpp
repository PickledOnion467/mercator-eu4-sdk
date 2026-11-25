#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace mercator::eu4 {
struct Province { std::uint32_t rgb = 0; bool sea = false; bool lake = false; bool wasteland = false; };
struct Map {
  std::uint32_t width = 0, height = 0;
  std::vector<Province> provinces; // Indexed by EU4 province ID; slot zero is empty.
  std::vector<std::uint16_t> pixels; // Row major, top to bottom; zero means undefined.
  std::uint32_t duplicate_colors = 0;
  std::uint16_t at(std::uint32_t x, std::uint32_t y) const { return pixels.at(std::size_t(y)*width+x); }
};
Map load_map(const std::filesystem::path& game_root);
}

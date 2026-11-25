#pragma once
#include "mercator/eu4/script.hpp"
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace mercator::eu4 {
struct ProvinceHistory {
  std::uint16_t original_id=0;
  std::string owner, controller, culture, religion, trade_goods;
  int base_tax=0, base_production=0, base_manpower=0;
  std::vector<std::string> cores, claims;
  std::vector<std::string> unhandled_history_keys;
};
ProvinceHistory evaluate_province(const script::Document& document, std::uint16_t id, std::uint32_t date);
std::vector<ProvinceHistory> load_province_history(const std::filesystem::path& game_root, std::uint32_t date, std::uint32_t max_id);
}

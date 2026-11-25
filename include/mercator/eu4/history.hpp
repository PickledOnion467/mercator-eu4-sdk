#pragma once
#include "mercator/eu4/script.hpp"
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace mercator::eu4 {
class DataFiles;
struct Relation {
  std::string kind, first, second;
  std::uint32_t start=0, end=0;
};
struct HistoricalWar {
  std::string name, goal, casus_belli;
  std::vector<std::string> attackers, defenders;
};
struct InternationalHistory {
  std::vector<Relation> active_relations;
  std::vector<HistoricalWar> active_wars;
  std::vector<std::string> diagnostics;
};
InternationalHistory load_international_history(const DataFiles& files,std::uint32_t date);
struct ProvinceHistory {
  std::uint16_t original_id=0;
  std::string owner, controller, culture, religion, trade_goods;
  int base_tax=0, base_production=0, base_manpower=0;
  std::vector<std::string> cores, claims;
  std::vector<std::string> unhandled_history_keys;
};
ProvinceHistory evaluate_province(const script::Document& document, std::uint16_t id, std::uint32_t date);
std::vector<ProvinceHistory> load_province_history(const std::filesystem::path& game_root, std::uint32_t date, std::uint32_t max_id);
std::vector<ProvinceHistory> load_province_history(const DataFiles& files, std::uint32_t date, std::uint32_t max_id);
}

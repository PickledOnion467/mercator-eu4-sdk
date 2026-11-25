#pragma once
#include "mercator/eu4/map.hpp"
#include "mercator/eu4/history.hpp"
#include <array>

namespace mercator::eu4 {
struct Person {
  std::string name, dynasty, birth_date;
  std::array<int,3> skills{};
};
struct HistoricalLeader {
  std::string name, type;
  std::uint32_t from=0, death=0;
  std::array<int,4> pips{}; // fire, shock, maneuver, siege
};
struct Country {
  std::string tag, name, definition, government, technology_group, unit_type, culture, religion;
  std::filesystem::path flag;
  std::array<unsigned char,3> color{};
  unsigned capital=0, rank=0;
  Person ruler, heir;
  std::vector<HistoricalLeader> leaders; // Dated definitions through the snapshot date, including expired records.
  std::vector<std::string> unhandled_history_keys;
};
struct Point {
  float x=0, y=0;
  bool defined() const { return x!=0 || y!=0; }
  float image_y(unsigned height) const { return static_cast<float>(height)-y; }
};
struct Geography {
  std::vector<std::array<Point,7>> positions; // Original province ID; raw bottom-origin map coordinates.
  std::vector<std::string> areas, regions, superregions, continents, climates, terrains; // Zero means unknown.
  std::vector<unsigned> area, region, superregion, continent, climate, terrain; // Indexed by original province ID.
  std::vector<unsigned char> river_indices; // Top-left, row major. Raw EU4 palette indices.
  std::vector<unsigned char> terrain_indices;
  const Point& city(unsigned id) const { return positions.at(id)[0]; }
  const Point& army(unsigned id) const { return positions.at(id)[1]; }
  const Point& port(unsigned id) const { return positions.at(id)[3]; }
};
Geography load_geography(const std::filesystem::path& root,const Map& map);
Geography load_geography(const DataFiles& files,const Map& map);
struct Scenario {
  std::uint32_t date=0;
  Map map;
  Geography geography;
  InternationalHistory international;
  std::vector<ProvinceHistory> provinces; // Original province ID indexes this vector.
  std::vector<Country> countries; // Slot zero is unassigned.
  std::vector<std::uint32_t> owner; // Original province ID -> compact country index.
  std::vector<std::string> unresolved_owner_tags;
};
Scenario load_scenario(const std::filesystem::path& root, std::uint32_t date);
Scenario load_scenario(const DataFiles& files, std::uint32_t date);
}

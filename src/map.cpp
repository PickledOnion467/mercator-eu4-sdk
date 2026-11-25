#include "mercator/eu4/map.hpp"
#include "mercator/eu4/data_files.hpp"
#include <charconv>
#include <fstream>
#include <regex>
#include <stdexcept>
#include <string_view>
#include <unordered_map>
#include <algorithm>

namespace mercator::eu4 {
namespace {
std::string read_text(const std::filesystem::path& p) {
  std::ifstream f(p, std::ios::binary);
  if (!f) throw std::runtime_error("Cannot open " + p.string());
  return {std::istreambuf_iterator<char>(f), {}};
}
std::uint32_t number(std::string_view s) {
  std::uint32_t n = 0;
  auto [end, error] = std::from_chars(s.data(), s.data()+s.size(), n);
  if (error != std::errc{} || end != s.data()+s.size()) throw std::runtime_error("Invalid integer");
  return n;
}
std::uint32_t u32(const unsigned char* p) { return std::uint32_t(p[0]) | std::uint32_t(p[1])<<8 | std::uint32_t(p[2])<<16 | std::uint32_t(p[3])<<24; }
std::uint16_t u16(const unsigned char* p) { return std::uint16_t(p[0] | p[1]<<8); }
void mark_list(std::string_view text, const char* key, std::vector<Province>& provinces, bool Province::*field) {
  const std::regex expression(std::string(key)+R"(\s*=\s*\{([^}]*)\})");
  std::cmatch match;
  if (!std::regex_search(text.data(), text.data()+text.size(), match, expression)) return;
  std::string body = match[1];
  body = std::regex_replace(body, std::regex(R"(#[^\r\n]*)"), "");
  const std::regex digits(R"(\d+)");
  for (auto it = std::sregex_iterator(body.begin(), body.end(), digits); it != std::sregex_iterator(); ++it) {
    auto id = number(it->str());
    if (id < provinces.size()) provinces[id].*field = true;
  }
}
}
Map load_map(const std::filesystem::path& game_root) {
  return load_map(DataFiles(game_root));
}
Map load_map(const DataFiles& files) {
  const auto directory = std::filesystem::path("map");
  auto config = read_text(files.resolve(directory / "default.map"));
  auto setting = [&](const char* key) {
    std::smatch match;
    if (!std::regex_search(config, match, std::regex(std::string(R"((?:^|\n)\s*)")+key+R"(\s*=\s*(\d+))"))) throw std::runtime_error(std::string("Missing ")+key);
    return number(match[1].str());
  };
  Map map;
  map.width = setting("width"); map.height = setting("height");
  map.provinces.resize(setting("max_provinces")+1);
  std::unordered_map<std::uint32_t, std::uint16_t> colors;
  std::ifstream definitions(files.resolve(directory / "definition.csv"), std::ios::binary);
  if (!definitions) throw std::runtime_error("Cannot open definition.csv");
  std::string line;
  while (std::getline(definitions, line)) {
    std::uint32_t fields[4]{}; std::size_t begin = 0; bool valid = true;
    for (auto& field : fields) {
      const auto end = line.find(';', begin);
      if (end == std::string::npos) { valid = false; break; }
      try { field = number(std::string_view(line).substr(begin, end-begin)); } catch (...) { valid = false; break; }
      begin = end+1;
    }
    if (!valid || !fields[0]) continue;
    if (fields[0] > UINT16_MAX || fields[1]>255 || fields[2]>255 || fields[3]>255) throw std::runtime_error("Invalid definition.csv row");
    if (fields[0] >= map.provinces.size()) { ++map.definitions_above_limit; continue; }
    auto rgb = fields[1] | fields[2]<<8 | fields[3]<<16;
    if (!colors.emplace(rgb, static_cast<std::uint16_t>(fields[0])).second) ++map.duplicate_colors;
    map.provinces[fields[0]].rgb = rgb;
  }
  mark_list(config, "sea_starts", map.provinces, &Province::sea);
  mark_list(config, "lakes", map.provinces, &Province::lake);
  // The installed vanilla map declares impassable provinces in climate.txt.
  mark_list(read_text(files.resolve(directory / "climate.txt")), "impassable", map.provinces, &Province::wasteland);
  std::ifstream file(files.resolve(directory / "provinces.bmp"), std::ios::binary);
  if (!file) throw std::runtime_error("Cannot open provinces.bmp");
  unsigned char header[54]{}; file.read(reinterpret_cast<char*>(header), sizeof header);
  if (!file || header[0]!='B' || header[1]!='M' || u32(header+18)!=map.width || (u32(header+22)&0x7fffffff)!=map.height || u16(header+28)!=24 || u32(header+30)!=0) throw std::runtime_error("Unsupported province BMP");
  const auto stride = (std::size_t(map.width)*3+3)&~std::size_t(3);
  const bool top_down = (u32(header+22)&0x80000000)!=0;
  file.seekg(u32(header+10));
  std::vector<unsigned char> row(stride);
  map.pixels.resize(std::size_t(map.width)*map.height);
  for (std::uint32_t source_y=0; source_y<map.height; ++source_y) {
    file.read(reinterpret_cast<char*>(row.data()), row.size());
    if (!file) throw std::runtime_error("Truncated province BMP");
    auto y = top_down ? source_y : map.height-1-source_y;
    for (std::uint32_t x=0; x<map.width; ++x) {
      auto rgb = std::uint32_t(row[3*x+2]) | std::uint32_t(row[3*x+1])<<8 | std::uint32_t(row[3*x])<<16;
      auto found = colors.find(rgb);
      map.pixels[std::size_t(y)*map.width+x] = found == colors.end() ? 0 : found->second;
    }
  }
  std::vector<std::vector<Connection>> geometry(map.provinces.size()), traversable(map.provinces.size());
  auto add = [](auto& graph, std::uint16_t a, std::uint16_t b, std::uint16_t through, std::uint8_t kind) {
    if (!a || !b || a == b) return;
    graph[a].push_back({b,through,kind}); graph[b].push_back({a,through,kind});
  };
  for (std::uint32_t y=0; y<map.height; ++y) for (std::uint32_t x=0; x<map.width; ++x) {
    const auto id = map.at(x,y);
    if (!id) continue;
    auto& province = map.provinces[id];
    province.min_x = std::min(province.min_x,x); province.max_x = std::max(province.max_x,x);
    province.min_y = std::min(province.min_y,y); province.max_y = std::max(province.max_y,y);
    ++province.pixel_count; province.centroid_x += x; province.centroid_y += y;
    auto neighbor = [&](std::uint16_t other) {
      if (other == id || !other) return;
      add(geometry,id,other,0,0);
      const auto& p = map.provinces[other];
      if (!province.wasteland && !p.wasteland && !province.lake && !p.lake && province.sea == p.sea) add(traversable,id,other,0,0);
    };
    if (x+1<map.width) neighbor(map.at(x+1,y));
    else neighbor(map.at(0,y)); // cylindrical horizontal wrap
    if (y+1<map.height) neighbor(map.at(x,y+1));
  }
  for (auto& p : map.provinces) if (p.pixel_count) { p.centroid_x /= p.pixel_count; p.centroid_y /= p.pixel_count; }
  std::ifstream specials(files.resolve(directory / "adjacencies.csv"), std::ios::binary);
  if (specials) while (std::getline(specials,line)) {
    const auto comment = line.find('#'); if (comment != std::string::npos) line.resize(comment);
    std::string_view fields[4]; std::size_t start=0; bool valid=true;
    for (auto& field : fields) { auto end=line.find(';',start); if(end==std::string::npos){valid=false;break;} field=std::string_view(line).substr(start,end-start); start=end+1; }
    if (!valid) continue;
    try {
      const auto a=number(fields[0]), b=number(fields[1]);
      const auto through=fields[3]=="-1" ? 0 : number(fields[3]);
      if (a>=map.provinces.size() || b>=map.provinces.size() || through>=map.provinces.size()) continue;
      const std::uint8_t kind=fields[2]=="sea" ? 1 : fields[2]=="canal" ? 2 : 3;
      if (fields[2]=="impassable") continue;
      if (!map.provinces[a].wasteland && !map.provinces[b].wasteland) add(traversable,static_cast<std::uint16_t>(a),static_cast<std::uint16_t>(b),static_cast<std::uint16_t>(through),kind);
    } catch (...) { /* headers and sentinel rows */ }
  }
  auto compact = [](auto& source, Graph& target) {
    target.offsets.reserve(source.size()+1); target.offsets.push_back(0);
    for (auto& row : source) {
      std::sort(row.begin(),row.end(),[](auto a,auto b){ return a.to<b.to || (a.to==b.to && a.kind<b.kind); });
      row.erase(std::unique(row.begin(),row.end(),[](auto a,auto b){return a.to==b.to && a.kind==b.kind && a.through==b.through;}),row.end());
      target.edges.insert(target.edges.end(),row.begin(),row.end()); target.offsets.push_back(static_cast<std::uint32_t>(target.edges.size()));
    }
  };
  compact(geometry,map.geometry); compact(traversable,map.traversable);
  return map;
}
}

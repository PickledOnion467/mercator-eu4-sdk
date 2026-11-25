#include "mercator/eu4/scenario.hpp"
#include "mercator/eu4/data_files.hpp"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <stdexcept>
#include <unordered_map>

namespace mercator::eu4 {
namespace {
script::Document read_script(const std::filesystem::path& path) {
  std::ifstream in(path,std::ios::binary);
  if(!in) throw std::runtime_error("Cannot open "+path.string());
  return script::parse(std::string(std::istreambuf_iterator<char>(in),{}),path.string());
}
int number(std::string_view value) {
  int id=-1;
  const auto [end,error]=std::from_chars(value.data(),value.data()+value.size(),id);
  return error==std::errc{} && end==value.data()+value.size() ? id : -1;
}
float coordinate(const script::Document& doc,unsigned id) {
  const auto& node=doc.nodes[id];
  float value=0;
  const auto [end,error]=std::from_chars(node.value.data(),node.value.data()+node.value.size(),value);
  if(error!=std::errc{} || end!=node.value.data()+node.value.size())
    throw std::runtime_error(doc.source+":"+std::to_string(node.line)+": invalid coordinate");
  return value;
}
std::vector<unsigned char> indexed_bitmap(const std::filesystem::path& path,const Map& map) {
  std::ifstream in(path,std::ios::binary);
  std::array<unsigned char,54> header{};
  in.read(reinterpret_cast<char*>(header.data()),header.size());
  auto word=[&](unsigned i) {
    return std::uint32_t(header[i]) | std::uint32_t(header[i+1])<<8 |
      std::uint32_t(header[i+2])<<16 | std::uint32_t(header[i+3])<<24;
  };
  const auto h=word(22);
  if(!in || header[0]!='B' || header[1]!='M' || word(14)<40 || word(18)!=map.width ||
     (h!=map.height && h!=0u-map.height) || word(26)!=0x00080001 || word(30)!=0 || word(10)<54)
    throw std::runtime_error("Unsupported indexed BMP: "+path.string());
  in.seekg(word(10));
  const auto stride=(std::size_t(map.width)+3)&~std::size_t(3);
  std::vector<unsigned char> row(stride), pixels(map.pixels.size());
  for(unsigned index=0;index<map.height;++index) {
    const auto y=h==map.height ? map.height-1-index : index;
    in.read(reinterpret_cast<char*>(row.data()),stride);
    if(!in) throw std::runtime_error("Truncated BMP: "+path.string());
    std::copy_n(row.begin(),map.width,pixels.begin()+std::size_t(y)*map.width);
  }
  return pixels;
}
using Names=std::vector<std::string>;
using Ids=std::vector<unsigned>;
void membership(const script::Document& doc,Names& names,Ids& ids) {
  names.emplace_back();
  for(auto id : doc.children(0)) {
    if(!doc.nodes[id].block) continue;
    for(auto child : doc.children(id)) {
      const auto n=number(doc.nodes[child].value);
      if(n>0 && std::size_t(n)<ids.size()) ids[n]=static_cast<unsigned>(names.size());
    }
    names.push_back(doc.nodes[id].key);
  }
}
Ids hierarchy(const script::Document& doc,const Names& children_names,Names& names,const char* field) {
  Ids result(children_names.size());
  std::unordered_map<std::string_view,unsigned> lookup;
  for(unsigned i=1;i<children_names.size();++i) lookup.emplace(children_names[i],i);
  names.emplace_back();
  for(auto id : doc.children(0)) {
    if(!doc.nodes[id].block) continue;
    auto collect=[&](unsigned block) {
      for(auto child : doc.children(block)) {
        const auto found=lookup.find(doc.nodes[child].value);
        if(found!=lookup.end()) result[found->second]=static_cast<unsigned>(names.size());
      }
    };
    if(field) for(auto group : doc.children(id,field)) collect(group);
    else collect(id);
    names.push_back(doc.nodes[id].key);
  }
  return result;
}
}
Geography load_geography(const std::filesystem::path& root,const Map& map) {
  return load_geography(DataFiles(root),map);
}
Geography load_geography(const DataFiles& files,const Map& map) {
  const auto dir=std::filesystem::path("map");
  Geography g;
  const auto count=map.provinces.size();
  g.area.resize(count); g.continent.resize(count); g.climate.resize(count);
  membership(read_script(files.resolve(dir/"area.txt")),g.areas,g.area);
  membership(read_script(files.resolve(dir/"continent.txt")),g.continents,g.continent);
  membership(read_script(files.resolve(dir/"climate.txt")),g.climates,g.climate);
  const auto by_area=hierarchy(read_script(files.resolve(dir/"region.txt")),g.areas,g.regions,"areas");
  const auto by_region=hierarchy(read_script(files.resolve(dir/"superregion.txt")),g.regions,g.superregions,nullptr);
  for(auto area : g.area) {
    const auto region=by_area[area];
    g.region.push_back(region);
    g.superregion.push_back(by_region[region]);
  }
  const auto positions=read_script(files.resolve(dir/"positions.txt"));
  g.positions.resize(count);
  for(auto id : positions.children(0)) {
    const auto p=number(positions.nodes[id].key);
    if(p<=0 || std::size_t(p)>=count) continue;
    for(auto block : positions.children(id,"position")) {
      const auto entries=positions.children(block);
      if(entries.size()!=14) throw std::runtime_error(positions.source+":"+std::to_string(positions.nodes[block].line)+": expected seven coordinate pairs");
      for(unsigned i=0;i<7;++i) g.positions[p][i]={coordinate(positions,entries[2*i]),coordinate(positions,entries[2*i+1])};
    }
  }
  g.terrain_indices=indexed_bitmap(files.resolve(dir/"terrain.bmp"),map);
  g.river_indices=indexed_bitmap(files.resolve(dir/"rivers.bmp"),map);
  const auto terrain=read_script(files.resolve(dir/"terrain.txt"));
  std::unordered_map<std::string,unsigned> categories;
  g.terrains.emplace_back();
  Ids overrides(count);
  for(auto group : terrain.children(0,"categories")) for(auto id : terrain.children(group)) {
    const auto type=static_cast<unsigned>(g.terrains.size());
    categories.emplace(terrain.nodes[id].key,type);
    g.terrains.push_back(terrain.nodes[id].key);
    for(auto block : terrain.children(id,"terrain_override")) for(auto p : terrain.children(block)) {
      const auto province=number(terrain.nodes[p].value);
      if(province>0 && std::size_t(province)<count) overrides[province]=type;
    }
  }
  std::array<unsigned,256> indexes{};
  for(auto group : terrain.children(0,"terrain")) for(auto id : terrain.children(group)) {
    const auto type=categories.find(std::string(terrain.scalar(id,"type")));
    if(type==categories.end()) continue;
    for(auto block : terrain.children(id,"color")) for(auto c : terrain.children(block)) {
      const auto color=number(terrain.nodes[c].value);
      if(color>=0 && color<256) indexes[color]=type->second;
    }
  }
  const auto types=g.terrains.size();
  std::vector<unsigned> histogram(count*types);
  for(std::size_t i=0;i<map.pixels.size();++i)
    ++histogram[std::size_t(map.pixels[i])*types+indexes[g.terrain_indices[i]]];
  g.terrain.resize(count);
  for(std::size_t i=1;i<count;++i) {
    const auto start=histogram.begin()+i*types;
    const auto best=std::max_element(start+1,start+types);
    g.terrain[i]=overrides[i] ? overrides[i] : (best!=start+types && *best ? static_cast<unsigned>(best-start) : 0);
  }
  return g;
}
}

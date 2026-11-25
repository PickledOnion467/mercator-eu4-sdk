#include "mercator/eu4/scenario.hpp"
#include "mercator/eu4/data_files.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
using Color = std::array<unsigned char,3>;
Color categorical(std::string_view key) {
  if(key.empty()) return {190,184,167};
  std::uint32_t hash=2166136261u;
  for(unsigned char byte : key) hash=(hash^byte)*16777619u;
  return {static_cast<unsigned char>(48+(hash&159)),static_cast<unsigned char>(48+((hash>>8)&159)),
          static_cast<unsigned char>(48+((hash>>16)&159))};
}
void render(const mercator::eu4::Scenario& s,const std::filesystem::path& path,std::string_view mode) {
  const auto& map=s.map;
  std::vector<Color> palette(map.provinces.size());
  for(std::size_t id=0;id<palette.size();++id) {
    const auto& p=map.provinces[id];
    const auto& h=s.provinces[id];
    auto& color=palette[id];
    if(!id) color={0,0,0};
    else if(mode=="province-ids") color=categorical(std::to_string(id));
    else if(p.lake) color={105,153,180};
    else if(p.sea) color={44,83,113};
    else if(p.wasteland) color={105,104,100};
    else if(mode=="political" && s.owner[id]) color=s.countries[s.owner[id]].color;
    else if(mode=="political" && !h.owner.empty() && h.owner!="---") color={235,38,160};
    else if(mode=="culture") color=categorical(h.culture);
    else if(mode=="religion") color=categorical(h.religion);
    else if(mode=="trade-goods") color=categorical(h.trade_goods);
    else if(mode=="development" && h.original_id) {
      const int level=std::clamp(h.base_tax+h.base_production+h.base_manpower,0,40);
      color={static_cast<unsigned char>(42+level*5),static_cast<unsigned char>(60+level*4),48};
    } else color={190,184,167};
  }
  std::ofstream out(path,std::ios::binary);
  out<<"P6\n"<<map.width<<' '<<map.height<<"\n255\n";
  std::vector<Color> row(map.width);
  const auto land=[&](auto id) { const auto& p=map.provinces[id]; return id && !p.sea && !p.lake; };
  for(unsigned y=0;y<map.height;++y) {
    const auto base=std::size_t(y)*map.width;
    for(unsigned x=0;x<map.width;++x) {
      const auto id=map.pixels[base+x];
      const auto right=map.pixels[base+(x+1)%map.width];
      const auto below=y+1<map.height ? map.pixels[base+x+map.width] : id;
      row[x]=palette[id];
      const auto border=[&](auto neighbor) {
        return id!=neighbor && (mode=="province-ids" ||
          (land(id) && (land(neighbor)!=land(id) || palette[id]!=palette[neighbor] || (mode=="political" && s.owner[id]!=s.owner[neighbor]))));
      };
      if(border(right)||border(below)) for(auto& channel : row[x]) channel=static_cast<unsigned char>(channel*3/5);
    }
    out.write(reinterpret_cast<const char*>(row.data()),3*row.size());
  }
  if(!out) throw std::runtime_error("Cannot write "+path.string());
}
}
int main(int argc,char** argv) {
  if(argc<3 || (argc-3)%3) { std::cerr<<"Usage: eu4_preview GAME_ROOT OUTPUT_DIRECTORY [--layer DESCRIPTOR PAYLOAD ...]\n"; return 2; }
  try {
    const auto start=std::chrono::steady_clock::now();
    std::vector<mercator::eu4::Mod> mods;
    for(int i=3;i<argc;i+=3) {
      if(std::string_view(argv[i])!="--layer") throw std::runtime_error("Expected --layer DESCRIPTOR PAYLOAD");
      mods.push_back(mercator::eu4::read_mounted_mod(argv[i+1],argv[i+2]));
    }
    const auto scenario=mercator::eu4::load_scenario(mercator::eu4::DataFiles(argv[1],std::move(mods)),14441111);
    const auto unmapped=std::count(scenario.map.pixels.begin(),scenario.map.pixels.end(),0);
    std::cout<<"unmapped_pixels="<<unmapped<<" definitions_above_limit="<<scenario.map.definitions_above_limit<<"\n";
    const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"countries="<<scenario.countries.size()-1<<" snapshot_ms="<<elapsed<<"\n";
    const auto& g=scenario.geography;
    std::cout<<"active_relations="<<scenario.international.active_relations.size()
             <<" active_wars="<<scenario.international.active_wars.size()
             <<" international_diagnostics="<<scenario.international.diagnostics.size()<<"\n";
    std::cout<<"areas="<<g.areas.size()-1<<" regions="<<g.regions.size()-1
             <<" superregions="<<g.superregions.size()-1<<" continents="<<g.continents.size()-1
             <<" terrain_bytes="<<g.terrain_indices.size()<<" river_bytes="<<g.river_indices.size()<<"\n";
    for(auto id : {1,183,236,151,735}) if(id<scenario.owner.size()) {
      const auto& p=scenario.provinces[id]; const auto& c=scenario.countries[scenario.owner[id]];
      std::cout<<id<<" owner="<<p.owner<<" name="<<c.name<<" capital="<<c.capital<<" rgb="
               <<int(c.color[0])<<","<<int(c.color[1])<<","<<int(c.color[2])<<"\n";
      const auto& point=g.positions[id][0];
      const auto y=point.image_y(scenario.map.height);
      if(point.defined() && point.x>=0 && point.x<scenario.map.width && y>=0 && y<scenario.map.height)
        std::cout<<"  city_bitmap_id="<<scenario.map.at(static_cast<unsigned>(point.x),static_cast<unsigned>(y))
                 <<" terrain="<<g.terrains[g.terrain[id]]<<" area="<<g.areas[g.area[id]]<<"\n";
    }
    for(const auto& tag : scenario.unresolved_owner_tags) std::cerr<<"Unresolved owner: "<<tag<<"\n";
    const auto report_unhandled=[](const auto& records,const char* kind) {
      std::set<std::string> keys;
      for(const auto& record : records) keys.insert(record.unhandled_history_keys.begin(),record.unhandled_history_keys.end());
      std::cout<<"Unhandled "<<kind<<" history keys:";
      for(const auto& key : keys) std::cout<<' '<<key;
      std::cout<<'\n';
    };
    report_unhandled(scenario.countries,"country");
    report_unhandled(scenario.provinces,"province");
    if(std::string_view(argv[2])=="--verify-vanilla") {
      const auto& map=scenario.map;
      if(map.width!=5632 || map.height!=2048 || g.river_indices.size()!=map.pixels.size() ||
         g.terrain_indices.size()!=map.pixels.size() || g.regions.size()<2)
        throw std::runtime_error("Unexpected installed map geometry");
      for(const auto& [id,tag] : {std::pair{1,"SWE"},{183,"FRA"},{236,"ENG"},{151,"BYZ"},{735,"KOR"}}) {
        const auto& country=scenario.countries.at(scenario.owner.at(id));
        const auto& city=g.city(id);
        const auto y=city.image_y(map.height);
        if(country.tag!=tag || country.capital!=id || !city.defined() || city.x<0 || city.x>=map.width ||
           y<0 || y>=map.height || map.at(static_cast<unsigned>(city.x),static_cast<unsigned>(y))!=id ||
           !g.area[id] || !g.region[id] || !g.continent[id] || !g.terrain[id])
          throw std::runtime_error("Capital validation failed for province "+std::to_string(id));
      }
      return scenario.unresolved_owner_tags.empty() ? 0 : 1;
    }
    const std::filesystem::path output(argv[2]);
    for(const auto* mode : {"political","province-ids","culture","religion","development","trade-goods","impassable"})
      render(scenario,output/(std::string(mode)+".ppm"),mode);
    return scenario.unresolved_owner_tags.empty() ? 0 : 1;
  } catch(const std::exception& error) { std::cerr<<error.what()<<"\n"; return 1; }
}

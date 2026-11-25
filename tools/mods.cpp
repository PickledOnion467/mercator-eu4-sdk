#include "mercator/eu4/data_files.hpp"
#include "mercator/eu4/scenario.hpp"
#include <algorithm>
#include <iostream>

int main(int argc,char** argv) {
  if(argc<4) {
    std::cerr<<"Usage: eu4_mods GAME_ROOT USER_DATA WORKSHOP_APP_DIRECTORY [ENABLED_MOD_NAME_OR_ID ...]\n";
    return 2;
  }
  using namespace mercator::eu4;
  try {
    const auto mods=discover_mods(argv[2],{argv[3]});
    if(argc==4) {
      for(const auto& mod : mods)
        std::cout<<mod.workshop_id<<'\t'<<mod.name<<'\t'<<mod.replace_paths.size()<<" replace paths\n";
      return 0;
    }
    std::vector<Mod> selected;
    for(int i=4;i<argc;++i) {
      const auto matches=[&](const Mod& m){return m.name==argv[i] || m.workshop_id==argv[i];};
      const auto found=std::find_if(mods.begin(),mods.end(),matches);
      if(found==mods.end() || std::count_if(mods.begin(),mods.end(),matches)!=1)
        throw std::runtime_error(std::string("Unknown or ambiguous mod: ")+argv[i]);
      selected.push_back(*found);
    }
    const auto snapshot=load_scenario(DataFiles(argv[1],selected),14441111);
    std::cout<<"Loaded "<<snapshot.countries.size()-1<<" tags with "<<selected.size()<<" enabled mods\n";
    for(const auto& tag : snapshot.unresolved_owner_tags) std::cerr<<"Unresolved owner: "<<tag<<'\n';
    return snapshot.unresolved_owner_tags.empty() ? 0 : 1;
  } catch(const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
  }
}

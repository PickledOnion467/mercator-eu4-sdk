#include "mercator/eu4/history.hpp"
#include <chrono>
#include <iostream>
int main(int argc,char** argv) {
  if(argc!=2) return 2;
  try {
    auto start=std::chrono::steady_clock::now();
    auto provinces=mercator::eu4::load_province_history(argv[1],14441111,4942);
    std::size_t files=0,owned=0;
    for(const auto& p:provinces) { files+=p.original_id!=0; owned+=!p.owner.empty(); }
    auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
    const auto& stockholm=provinces.at(1);
    std::cout<<"history_files="<<files<<" owned="<<owned<<" province_1="<<stockholm.owner<<"/"<<stockholm.controller<<"/"<<stockholm.culture<<"/"<<stockholm.religion<<" tax="<<stockholm.base_tax<<" production="<<stockholm.base_production<<" manpower="<<stockholm.base_manpower<<" parse_ms="<<elapsed<<'\n';
    return stockholm.owner=="SWE" && stockholm.base_tax==6 ? 0 : 1;
  } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}

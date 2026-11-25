#include "mercator/eu4/trade.hpp"
#include "mercator/eu4/map.hpp"
#include <fstream>
#include <iostream>

int main(int argc,char** argv) {
  if(argc!=3) {
    std::cerr<<"Usage: eu4_trade GAME_ROOT OUTPUT.svg\n";
    return 2;
  }
  try {
    using namespace mercator::eu4;
    const DataFiles files(argv[1]);
    const auto map=load_map(files);
    const auto trade=load_trade(files,static_cast<unsigned>(map.provinces.size()-1));
    std::ofstream out(argv[2],std::ios::binary);
    out<<"<svg xmlns='http://www.w3.org/2000/svg' width='1600' height='582' viewBox='0 0 "
       <<map.width<<' '<<map.height<<"'>\n"
       <<"<rect width='100%' height='100%' fill='#111f30'/>\n"
       <<"<defs><marker id='arrow' viewBox='0 0 10 10' refX='10' refY='5' markerWidth='6' markerHeight='6' orient='auto'>"
       <<"<path d='M 0 0 L 10 5 L 0 10 z' fill='#91b5d8'/></marker></defs>\n";
    const auto position=[&](unsigned id)->const Province& {return map.provinces.at(id);};
    for(unsigned i=1;i<trade.nodes.size();++i) {
      const auto& from=position(trade.nodes[i].location);
      for(auto j=trade.outgoing_offsets[i];j<trade.outgoing_offsets[i+1];++j) {
        const auto& to=position(trade.nodes[trade.routes[j].destination].location);
        if(!from.pixel_count || !to.pixel_count) continue;
        out<<"<line stroke='#91b5d8' stroke-width='5' marker-end='url(#arrow)' x1='"<<from.centroid_x
           <<"' y1='"<<from.centroid_y<<"' x2='"<<to.centroid_x<<"' y2='"<<to.centroid_y<<"'/>\n";
      }
    }
    for(unsigned i=1;i<trade.nodes.size();++i) {
      const auto& node=trade.nodes[i];
      const auto& p=position(node.location);
      if(p.pixel_count) out<<"<circle cx='"<<p.centroid_x<<"' cy='"<<p.centroid_y
                           <<"' r='18' fill='"<<(node.inland ? "#efab6a" : "#70dad3")<<"'/>\n";
    }
    out<<"</svg>\n";
    if(!out) return 1;
    std::cout<<trade.nodes.size()-1<<" trade nodes, "<<trade.routes.size()<<" directed routes\n";
  } catch(const std::exception& error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}

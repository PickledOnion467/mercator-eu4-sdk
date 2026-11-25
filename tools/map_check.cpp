#include "mercator/eu4/map.hpp"
#include <iostream>
#include <fstream>
#include <chrono>
int main(int argc, char** argv) {
  if (argc < 2 || argc > 3) { std::cerr << "Usage: eu4_map_check GAME_ROOT [preview.ppm]\n"; return 2; }
  try {
    const auto start = std::chrono::steady_clock::now();
    auto map = mercator::eu4::load_map(argv[1]);
    std::size_t unknown = 0;
    for (auto id : map.pixels) unknown += id == 0;
    std::size_t sea=0, lake=0, wasteland=0;
    for (const auto& p : map.provinces) { sea+=p.sea; lake+=p.lake; wasteland+=p.wasteland; }
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
    std::cout << map.width << 'x' << map.height << " provinces=" << map.provinces.size()-1 << " undefined_pixels=" << unknown << " duplicate_colors=" << map.duplicate_colors << " sea=" << sea << " lake=" << lake << " wasteland=" << wasteland << " geometric_edges=" << map.geometry.edges.size() << " traversable_edges=" << map.traversable.edges.size() << " load_ms=" << elapsed << " stored_bytes=" << map.pixels.capacity()*sizeof(std::uint16_t)+map.provinces.capacity()*sizeof(mercator::eu4::Province)+map.geometry.edges.capacity()*sizeof(mercator::eu4::Connection)+map.traversable.edges.capacity()*sizeof(mercator::eu4::Connection)+map.geometry.offsets.capacity()*sizeof(std::uint32_t)+map.traversable.offsets.capacity()*sizeof(std::uint32_t) << '\n';
    if (argc == 3) {
      std::ofstream image(argv[2], std::ios::binary);
      image << "P6\n" << map.width << ' ' << map.height << "\n255\n";
      for (auto id : map.pixels) {
        const auto rgb = map.provinces[id].rgb;
        const char pixel[3] = {char(rgb&255), char((rgb>>8)&255), char((rgb>>16)&255)};
        image.write(pixel, 3);
      }
    }
    return unknown == 0 ? 0 : 1;
  } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}

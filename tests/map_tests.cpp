#include "mercator/eu4/map.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

int main() {
  namespace fs = std::filesystem;
  const auto root = fs::temp_directory_path() / "mercator_eu4_fixture";
  fs::create_directories(root / "map");
  auto write = [&](const char* name, const char* value) { std::ofstream(root / "map" / name) << value; };
  write("default.map", "width = 2\nheight = 2\nmax_provinces = 4\nsea_starts = { 2 }\nlakes = { 3 }\n");
  write("climate.txt", "impassable = { 1 }\n");
  write("definition.csv", "province;red;green;blue;x;x\n1;255;0;0;A;x\n2;0;255;0;B;x\n3;0;0;255;C;x\n4;255;0;0;Duplicate;x\n");
  unsigned char bmp[70] = { 'B','M',70,0,0,0,0,0,0,0,54,0,0,0,40,0,0,0,2,0,0,0,2,0,0,0,1,0,24,0 };
  // Bottom row: blue, red. Top row: red, green. Each row is padded to eight bytes.
  bmp[54]=255; bmp[59]=255; bmp[64]=255; bmp[66]=255;
  { std::ofstream out(root / "map" / "provinces.bmp", std::ios::binary); out.write(reinterpret_cast<char*>(bmp), sizeof bmp); }
  auto map = mercator::eu4::load_map(root);
  assert(map.width==2 && map.height==2 && map.duplicate_colors==1);
  assert(map.at(0,0)==1 && map.at(1,0)==2 && map.at(0,1)==3 && map.at(1,1)==1);
  assert(map.provinces[1].wasteland && map.provinces[2].sea && map.provinces[3].lake);
  assert(map.provinces[1].pixel_count==2 && map.provinces[1].min_x==0 && map.provinces[1].max_x==1);
  assert(map.provinces[1].centroid_x==0.5 && map.provinces[1].centroid_y==0.5);
  assert(map.geometry.offsets.size()==map.provinces.size()+1);
  assert(map.geometry.begin(1)!=map.geometry.end(1));
  assert(map.traversable.begin(1)==map.traversable.end(1)); // impassable, despite shared borders
  fs::remove(root / "map" / "provinces.bmp");
  bool missing = false;
  try { (void)mercator::eu4::load_map(root); } catch (...) { missing = true; }
  assert(missing);
  fs::remove_all(root);
  std::cout << "map fixtures passed\n";
}

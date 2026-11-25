#pragma once
#include "mercator/eu4/data_files.hpp"
#include "mercator/eu4/script.hpp"

namespace mercator::eu4 {
struct Definition {
  std::string category, identifier;
  unsigned document=0, node=0;
};
struct StaticDefinitions {
  std::vector<script::Document> documents;
  std::vector<Definition> entries;
  std::vector<std::string> diagnostics;
};
StaticDefinitions load_static_definitions(const DataFiles& files);
}

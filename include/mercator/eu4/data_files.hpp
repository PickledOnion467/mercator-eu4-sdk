#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace mercator::eu4 {
struct Mod {
  std::string name, workshop_id;
  std::filesystem::path descriptor, directory, archive;
  std::vector<std::string> dependencies;
  std::vector<std::filesystem::path> replace_paths;
};
std::vector<Mod> discover_mods(const std::filesystem::path& user_directory,
                              const std::vector<std::filesystem::path>& workshop_directories);
class DataFiles {
public:
  // Mods are enabled in the given order, low to high priority.
  explicit DataFiles(std::filesystem::path vanilla, std::vector<Mod> mods={});
  std::filesystem::path resolve(const std::filesystem::path& relative) const;
  // Returns immediate child files in layer order, then by relative name within each layer.
  std::vector<std::filesystem::path> list(const std::filesystem::path& relative,
                                         const std::filesystem::path& extension={}) const;
private:
  std::vector<Mod> layers_;
};
}

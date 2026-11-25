#include "mercator/eu4/data_files.hpp"
#include "mercator/eu4/script.hpp"
#include <algorithm>
#include <fstream>
#include <map>
#include <stdexcept>
#include <unordered_set>

namespace mercator::eu4 {
namespace {
namespace fs=std::filesystem;
fs::path relative_path(const fs::path& path) {
  if(path.empty() || path.has_root_path() || std::find(path.begin(),path.end(),fs::path(".."))!=path.end())
    throw std::runtime_error("Invalid virtual path: "+path.string());
  auto result=path.lexically_normal();
  if(result.filename().empty()) result=result.parent_path();
  return result;
}
bool replaces(const Mod& mod,const fs::path& path) {
  for(const auto& prefix : mod.replace_paths) {
    const auto [a,b]=std::mismatch(prefix.begin(),prefix.end(),path.begin(),path.end());
    if(a==prefix.end()) return true;
  }
  return false;
}
Mod descriptor(const fs::path& file,const fs::path& root,bool workshop) {
  std::ifstream input(file,std::ios::binary);
  if(!input) throw std::runtime_error("Cannot read mod descriptor: "+file.string());
  const auto doc=script::parse(std::string(std::istreambuf_iterator<char>(input),{}),file.string());
  Mod mod;
  mod.descriptor=file;
  mod.name=doc.scalar(0,"name");
  if(mod.name.empty()) throw std::runtime_error("Missing mod name: "+file.string());
  mod.workshop_id=doc.scalar(0,"remote_file_id");
  const fs::path path(doc.scalar(0,"path")), archive(doc.scalar(0,"archive"));
  if(workshop) {
    mod.directory=file.parent_path();
    if(mod.workshop_id.empty()) mod.workshop_id=mod.directory.filename().string();
  } else {
    if(!path.empty()) mod.directory=root/path;
    if(!archive.empty()) mod.archive=root/archive;
  }
  for(auto block : doc.children(0,"dependencies"))
    for(auto entry : doc.children(block)) mod.dependencies.push_back(doc.nodes[entry].value);
  for(auto entry : doc.children(0,"replace_path"))
    mod.replace_paths.push_back(relative_path(doc.nodes[entry].value));
  return mod;
}
}
std::vector<Mod> discover_mods(const fs::path& user_directory,const std::vector<fs::path>& workshop_directories) {
  std::vector<Mod> mods;
  const auto local=user_directory/"mod";
  if(fs::is_directory(local)) for(const auto& entry : fs::directory_iterator(local))
    if(entry.is_regular_file() && entry.path().extension()==".mod") mods.push_back(descriptor(entry.path(),user_directory,false));
  for(const auto& workshop : workshop_directories) if(fs::is_directory(workshop))
    for(const auto& entry : fs::directory_iterator(workshop)) {
      const auto file=entry.path()/"descriptor.mod";
      if(entry.is_directory() && fs::is_regular_file(file)) mods.push_back(descriptor(file,{},true));
    }
  std::sort(mods.begin(),mods.end(),[](const auto& a,const auto& b){return a.descriptor<b.descriptor;});
  return mods;
}
Mod read_mounted_mod(const fs::path& file,const fs::path& payload) {
  auto mod=descriptor(file,{},true);
  mod.directory=payload;
  return mod;
}
DataFiles::DataFiles(fs::path vanilla,std::vector<Mod> mods) {
  Mod base;
  base.directory=std::move(vanilla);
  if(!fs::is_directory(base.directory)) throw std::runtime_error("Missing vanilla data directory");
  layers_.push_back(std::move(base));
  std::unordered_set<std::string> names;
  for(auto& mod : mods) {
    if(!mod.archive.empty()) throw std::runtime_error("Archive mounting is unsupported: "+mod.archive.string());
    if(mod.directory.empty() || !fs::is_directory(mod.directory)) throw std::runtime_error("Missing mod directory: "+mod.name);
    for(const auto& dependency : mod.dependencies)
      if(!names.contains(dependency)) throw std::runtime_error("Missing or misordered dependency for "+mod.name+": "+dependency);
    if(!names.insert(mod.name).second) throw std::runtime_error("Duplicate enabled mod: "+mod.name);
    for(auto& path : mod.replace_paths) path=relative_path(path);
    layers_.push_back(std::move(mod));
  }
}
fs::path DataFiles::resolve(const fs::path& path) const {
  const auto relative=relative_path(path);
  for(auto layer=layers_.rbegin();layer!=layers_.rend();++layer) {
    const auto file=layer->directory/relative;
    if(fs::is_regular_file(file)) return file;
    if(replaces(*layer,relative)) break;
  }
  return {};
}
std::vector<fs::path> DataFiles::list(const fs::path& path,const fs::path& extension) const {
  const auto relative=relative_path(path);
  std::map<fs::path,std::size_t> visible;
  for(std::size_t i=0;i<layers_.size();++i) {
    const auto& layer=layers_[i];
    std::erase_if(visible,[&](const auto& item){return replaces(layer,item.first);});
    const auto directory=layer.directory/relative;
    if(!fs::is_directory(directory)) continue;
    for(const auto& entry : fs::directory_iterator(directory))
      if(entry.is_regular_file() && (extension.empty() || entry.path().extension()==extension))
        visible[relative/entry.path().filename()]=i;
  }
  std::vector<std::pair<std::size_t,fs::path>> ordered;
  for(const auto& [file,layer] : visible) ordered.emplace_back(layer,file);
  std::sort(ordered.begin(),ordered.end());
  std::vector<fs::path> result;
  for(const auto& [layer,file] : ordered) result.push_back(file);
  return result;
}
}

#include "mercator/eu4/data_files.hpp"
#include "mercator/eu4/history.hpp"
#include "mercator/eu4/trade.hpp"
#include "mercator/eu4/definitions.hpp"
#include <fstream>
#include <stdexcept>

int main() {
  namespace fs=std::filesystem;
  using namespace mercator::eu4;
  const auto root=fs::current_path()/"data-files-fixture";
  const auto base=root/"base", user=root/"user", workshop=root/"workshop";
  auto write=[](const fs::path& path,const char* content) {
    fs::create_directories(path.parent_path());
    std::ofstream(path)<<content;
  };
  write(base/"history/provinces/1-A.txt","owner=AAA");
  write(base/"history/provinces/2-B.txt","owner=AAA");
  write(base/"history/provinces_extra/untouched.txt","untouched");
  write(user/"mod/a.mod","name=A path=\"mod/a\" replace_path=\"history/provinces/\"");
  write(user/"mod/a/history/provinces/1-A.txt","owner=BBB");
  write(workshop/"42/descriptor.mod","name=B dependencies={A}");
  write(workshop/"42/history/provinces/1-A.txt","owner=CCC 1444.11.12={owner=DDD}");
  write(base/"history/diplomacy/test.txt",
        "vassal={first=AAA second=BBB start_date=1444.11.10 end_date=1444.11.12} "
        "alliance={first=AAA second=CCC start_date=1444.11.12}");
  write(base/"history/wars/test.txt",
        "name=\"Fixture War\" 1444.11.12={rem_attacker=AAA} "
        "1444.11.10={add_attacker=AAA add_defender=BBB}");
  write(base/"common/tradenodes/test.txt",
        "upstream={location=1 inland=yes members={1} outgoing={name=downstream path={2}}} "
        "downstream={location=2 members={2}}");
  write(base/"common/buildings/test.txt","foundation={} upgrade={previous=foundation} broken={previous=missing}");
  const auto mods=discover_mods(user,{workshop});
  if(mods.size()!=2 || mods[1].workshop_id!="42") return 1;
  const DataFiles files(base,mods);
  if(files.list("history/provinces",".txt").size()!=1 ||
     !files.resolve("history/provinces/2-B.txt").empty() ||
     files.resolve("history/provinces_extra/untouched.txt").empty()) return 2;
  if(load_province_history(files,14441111,2)[1].owner!="CCC") return 3;
  const auto before=load_international_history(files,14441111);
  const auto after=load_international_history(files,14441112);
  if(before.active_relations.size()!=1 || before.active_relations[0].kind!="vassal" ||
     before.active_wars.size()!=1 || !after.active_wars.empty() ||
     after.active_relations.size()!=1 || after.active_relations[0].kind!="alliance") return 5;
  const auto trade=load_trade(files,2);
  if(trade.nodes.size()!=3 || trade.routes.size()!=1 || trade.routes[0].destination!=2 ||
     trade.province_node[1]!=1 || trade.province_node[2]!=2 ||
     trade.route_provinces!=std::vector<unsigned>{2} ||
     trade.outgoing_offsets!=std::vector<unsigned>{0,0,1,1}) return 6;
  const auto definitions=load_static_definitions(files);
  if(definitions.entries.size()!=3 || definitions.diagnostics.size()!=1 ||
     definitions.diagnostics[0].find("missing building prerequisite missing for broken")==std::string::npos) return 7;
  try { const DataFiles bad(base,{mods[1],mods[0]}); }
  catch(const std::runtime_error&) { return 0; }
  return 4;
}

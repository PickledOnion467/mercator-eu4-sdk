#include "mercator/eu4/script.hpp"
#include <cassert>
#include <stdexcept>
int main() {
  using namespace mercator::eu4::script;
  auto doc=parse("# comment\nowner = SWE\nadd_core = SWE\nadd_core = DAN\n1444.11.11 = { owner = DAN name = \"two words\" nested = { yes no } }", "fixture");
  assert(doc.scalar(0,"owner")=="SWE");
  assert(doc.children(0,"add_core").size()==2);
  auto dated=doc.children(0,"1444.11.11"); assert(dated.size()==1);
  assert(doc.scalar(dated[0],"owner")=="DAN" && doc.scalar(dated[0],"name")=="two words");
  assert(date_key("1444.11.11")==14441111 && date_key("owner")==0);
  bool failed=false; try { (void)parse("a = {", "broken"); } catch(const std::runtime_error&) { failed=true; } assert(failed);
}

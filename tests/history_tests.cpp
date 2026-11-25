#include "mercator/eu4/history.hpp"
#include <cassert>
int main() {
  auto doc=mercator::eu4::script::parse("owner = SWE\nbase_tax=5\nadd_core=SWE\n1444.11.12={owner=DAN add_base_tax=2}\n1440.9.1={controller=SWE}\n1444.11.11={culture=swedish}");
  auto a=mercator::eu4::evaluate_province(doc,1,14441111);
  assert(a.owner=="SWE" && a.controller=="SWE" && a.base_tax==5 && a.culture=="swedish" && a.cores.size()==1);
  auto b=mercator::eu4::evaluate_province(doc,1,14441112);
  assert(b.owner=="DAN" && b.base_tax==7);
}

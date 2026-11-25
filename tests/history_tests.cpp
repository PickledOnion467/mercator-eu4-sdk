#include "mercator/eu4/history.hpp"
#include <cassert>
int main() {
  auto doc=mercator::eu4::script::parse("owner = SWE\nbase_tax=5\nadd_core=SWE\n1444.11.12={owner=DAN add_base_tax=2}\n1440.9.1={controller=SWE}\n1444.11.11={culture=swedish}");
  auto a=mercator::eu4::evaluate_province(doc,1,14441111);
  assert(a.owner=="SWE" && a.controller=="SWE" && a.base_tax==5 && a.culture=="swedish" && a.cores.size()==1);
  auto b=mercator::eu4::evaluate_province(doc,1,14441112);
  assert(b.owner=="DAN" && b.base_tax==7);
  auto changes=mercator::eu4::script::parse(
    "owner=A01 add_core=A01 add_claim=B01 base_manpower=2 "
    "1444.11.11={owner=C01 add_base_manpower=4 remove_core=A01 remove_claim=B01} "
    "1440.1.1={owner=B01 base_manpower=3 add_claim=C01} "
    "1444.11.11={add_base_manpower=1 add_core=C01}");
  auto selected=mercator::eu4::evaluate_province(changes,77,14441111);
  assert(selected.original_id==77 && selected.owner=="C01" && selected.base_manpower==8);
  assert(selected.cores.size()==1 && selected.cores[0]=="C01");
  assert(selected.claims.size()==1 && selected.claims[0]=="C01");
}

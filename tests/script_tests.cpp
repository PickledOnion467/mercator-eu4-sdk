#include "mercator/eu4/script.hpp"
#include "mercator/eu4/save.hpp"
#include <cassert>
#include <stdexcept>
int main() {
  using namespace mercator::eu4;
  assert(identify_save("PK\x03\x04")==SaveEncoding::zip);
  assert(identify_save("EU4bin")==SaveEncoding::binary);
  assert(parse_text_save("EU4txt\r\ndate=1444.11.11").scalar(0,"date")=="1444.11.11");
  using namespace mercator::eu4::script;
  auto doc=parse("# comment\nowner = SWE\nadd_core = SWE\nadd_core = DAN\n1444.11.11 = { owner = DAN name = \"two words\" nested = { yes no } }", "fixture");
  assert(doc.scalar(0,"owner")=="SWE");
  assert(doc.children(0,"add_core").size()==2);
  auto dated=doc.children(0,"1444.11.11"); assert(dated.size()==1);
  assert(doc.scalar(dated[0],"owner")=="DAN" && doc.scalar(dated[0],"name")=="two words");
  assert(date_key("1444.11.11")==14441111 && date_key("owner")==0);
  bool failed=false; try { (void)parse("a = {", "broken"); } catch(const std::runtime_error&) { failed=true; } assert(failed);
  const auto punctuation=parse("\xef\xbb\xbf" "a=\"\" b=\"}\" c=\"x#y\" d={{x} {y}}", "quotes");
  assert(punctuation.children(0,"a").size()==1);
  assert(punctuation.scalar(0,"b")=="}" && punctuation.scalar(0,"c")=="x#y");
  const auto nested=punctuation.children(0,"d").front();
  assert(punctuation.children(nested).size()==2);
  const auto comparisons=parse("tax>=3 count < 5 tag!=AAA literal=\"a>b\"");
  const auto operations=comparisons.children(0);
  assert(operations.size()==4 && comparisons.nodes[operations[0]].operation==Operation::greater_equal);
  assert(comparisons.nodes[operations[1]].operation==Operation::less && comparisons.nodes[operations[2]].operation==Operation::not_equal);
  failed=false;
  try { (void)parse("# comment\n a=}", "broken"); }
  catch(const std::runtime_error& e) { failed=std::string_view(e.what()).find("broken:2")!=std::string_view::npos; }
  assert(failed);
}

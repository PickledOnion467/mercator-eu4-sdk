#include "mercator/eu4/definitions.hpp"
#include <fstream>
#include <iostream>

int main(int argc,char** argv) {
  if(argc!=3) { std::cerr<<"Usage: eu4_definitions GAME_ROOT OUTPUT.tsv\n"; return 2; }
  try {
    const auto catalog=mercator::eu4::load_static_definitions(mercator::eu4::DataFiles(argv[1]));
    std::ofstream out(argv[2],std::ios::binary);
    out<<"category\tidentifier\tfile\tline\n";
    for(const auto& entry : catalog.entries) {
      const auto& doc=catalog.documents[entry.document];
      out<<entry.category<<'\t'<<entry.identifier<<'\t'<<doc.source<<'\t'<<doc.nodes[entry.node].line<<'\n';
    }
    for(const auto& issue : catalog.diagnostics) std::cerr<<issue<<'\n';
    std::cout<<catalog.documents.size()<<" documents, "<<catalog.entries.size()
             <<" declarations, "<<catalog.diagnostics.size()<<" diagnostics\n";
    return out && !catalog.entries.empty() ? 0 : 1;
  } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}

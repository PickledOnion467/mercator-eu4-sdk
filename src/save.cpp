#include "mercator/eu4/save.hpp"
#include <stdexcept>

namespace mercator::eu4 {
SaveEncoding identify_save(std::string_view bytes) {
  if(bytes.starts_with("EU4txt")) return SaveEncoding::text;
  if(bytes.starts_with("EU4bin")) return SaveEncoding::binary;
  if(bytes.starts_with("PK\x03\x04") || bytes.starts_with("PK\x05\x06")) return SaveEncoding::zip;
  return SaveEncoding::unknown;
}
script::Document parse_text_save(std::string_view bytes,std::string source) {
  if(identify_save(bytes)!=SaveEncoding::text ||
     (bytes.substr(6,1)!="\n" && bytes.substr(6,2)!="\r\n"))
    throw std::runtime_error(source+": expected an uncompressed EU4txt save");
  return script::parse(bytes.substr(6),std::move(source));
}
}

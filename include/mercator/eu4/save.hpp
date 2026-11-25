#pragma once
#include "mercator/eu4/script.hpp"
namespace mercator::eu4 {
enum class SaveEncoding { unknown, text, binary, zip };
SaveEncoding identify_save(std::string_view bytes);
script::Document parse_text_save(std::string_view bytes,std::string source={});
}

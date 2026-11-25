#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace mercator::eu4::script {
enum class Operation : std::uint8_t { none, assign, less, greater, less_equal, greater_equal, not_equal };
struct Node { std::string key, value; std::uint32_t parent = 0, first_child = 0, next_sibling = 0, line = 0; bool block = false; Operation operation=Operation::none; };
struct Document {
  std::string source;
  std::vector<Node> nodes; // Zero is the synthetic root; child order is source order.
  std::string_view scalar(std::uint32_t parent, std::string_view key) const;
  std::vector<std::uint32_t> children(std::uint32_t parent, std::string_view key = {}) const;
};
Document parse(std::string_view input, std::string source = {});
std::uint32_t date_key(std::string_view value); // YYYY.MM.DD -> YYYYMMDD; zero for non-dates.
}

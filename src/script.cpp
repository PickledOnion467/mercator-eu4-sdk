#include "mercator/eu4/script.hpp"
#include <charconv>
#include <stdexcept>

namespace mercator::eu4::script {
std::string_view Document::scalar(std::uint32_t parent, std::string_view key) const {
  for (auto id = nodes.at(parent).first_child; id; id = nodes[id].next_sibling) if (nodes[id].key == key && !nodes[id].block) return nodes[id].value;
  return {};
}
std::vector<std::uint32_t> Document::children(std::uint32_t parent, std::string_view key) const {
  std::vector<std::uint32_t> result;
  for (auto id = nodes.at(parent).first_child; id; id = nodes[id].next_sibling) if (key.empty() || nodes[id].key == key) result.push_back(id);
  return result;
}
std::uint32_t date_key(std::string_view value) {
  unsigned parts[3]{};
  for (auto& part : parts) {
    const auto dot=value.find('.'); auto token=value.substr(0,dot);
    auto [end,error]=std::from_chars(token.data(),token.data()+token.size(),part);
    if(error!=std::errc{} || end!=token.data()+token.size()) return 0;
    if(dot==value.npos) { if(&part != &parts[2]) return 0; value={}; }
    else value.remove_prefix(dot+1);
  }
  if(!value.empty() || parts[1]<1 || parts[1]>12 || parts[2]<1 || parts[2]>31) return 0;
  return parts[0]*10000+parts[1]*100+parts[2];
}
Document parse(std::string_view input, std::string source) {
  if (input.starts_with("\xef\xbb\xbf")) input.remove_prefix(3);
  Document result; result.source=std::move(source); result.nodes.emplace_back();
  struct Token { std::string text; std::uint32_t line=0; char punctuation=0; Operation operation=Operation::none; };
  std::size_t pos=0; std::uint32_t line=1;
  const auto operator_start=[&](char c,std::size_t following) {
    return c=='=' || c=='<' || c=='>' || (c=='!' && following<input.size() && input[following]=='=');
  };
  auto next=[&]() -> Token {
    while(pos<input.size()) {
      char c=input[pos];
      if(c=='#') { while(pos<input.size() && input[pos]!='\n') ++pos; continue; }
      if(c=='\n') { ++line; ++pos; continue; }
      if(c==' ' || c=='\t' || c=='\r') { ++pos; continue; }
      break;
    }
    if(pos==input.size()) return {};
    Token token; token.line=line; char c=input[pos++];
    if(c=='{' || c=='}') { token.punctuation=c; return token; }
    if(operator_start(c,pos)) {
      const bool with_equals=c!='=' && pos<input.size() && input[pos]=='=';
      if(with_equals) ++pos;
      token.punctuation='=';
      switch(c) {
        case '<': token.operation=with_equals ? Operation::less_equal : Operation::less; break;
        case '>': token.operation=with_equals ? Operation::greater_equal : Operation::greater; break;
        case '!': token.operation=Operation::not_equal; break;
        default: token.operation=Operation::assign; break;
      }
      return token;
    }
    if(c=='"') {
      while(pos<input.size()) { c=input[pos++]; if(c=='"') return token; if(c=='\\' && pos<input.size()) c=input[pos++]; if(c=='\n') ++line; token.text+=c; }
      throw std::runtime_error(result.source+":"+std::to_string(token.line)+": unterminated quote");
    }
    token.text+=c;
    while(pos<input.size()) { c=input[pos]; if(c==' '||c=='\t'||c=='\r'||c=='\n'||c=='#'||c=='{'||c=='}'||operator_start(c,pos+1)) break; token.text+=c; ++pos; }
    return token;
  };
  std::vector<std::uint32_t> stack{0}; std::vector<std::uint32_t> tails{0};
  Token pending;
  auto consume=[&]() { if(pending.line) { auto t=std::move(pending); pending={}; return t; } return next(); };
  while(true) {
    auto key=consume(); if(!key.line) break;
    if(key.punctuation=='}') { if(stack.size()==1) throw std::runtime_error(result.source+":"+std::to_string(key.line)+": unmatched brace"); stack.pop_back(); tails.pop_back(); continue; }
    if(key.punctuation=='=') throw std::runtime_error(result.source+":"+std::to_string(key.line)+": unexpected assignment");
    Token value;
    Operation operation=Operation::none;
    if(key.punctuation=='{') value=key;
    else {
      auto equals=consume();
      if(equals.punctuation=='=') { operation=equals.operation; value=consume(); }
      else { value=key; key.text.clear(); pending=std::move(equals); }
    }
    if(!value.line || value.punctuation=='}' || value.punctuation=='=') throw std::runtime_error(result.source+":"+std::to_string(key.line)+": missing value");
    Node node; node.parent=stack.back(); node.key=std::move(key.text); node.line=key.line; node.block=value.punctuation=='{';
    node.operation=operation;
    if(!node.block) node.value=std::move(value.text);
    auto id=static_cast<std::uint32_t>(result.nodes.size()); result.nodes.push_back(std::move(node));
    if(tails.back()) result.nodes[tails.back()].next_sibling=id; else result.nodes[stack.back()].first_child=id;
    tails.back()=id;
    if(result.nodes[id].block) { stack.push_back(id); tails.push_back(0); }
  }
  if(stack.size()!=1) throw std::runtime_error(result.source+":"+std::to_string(line)+": unclosed block");
  return result;
}
}

#include "./semantic.hpp"

using namespace LiminalAnalysis;
using LiminalAst::BaseType;

void Analyzer::analyze() {
  resolution();
  inference();
  check();
}

bool Analyzer::is_fp(BaseType type) {
  switch (type) {
  case BaseType::fp16:
  case BaseType::fp32:
  case BaseType::fp64:
    return true;
  default:
    return false;
  }
}

bool Analyzer::is_uint(BaseType type) {
  switch (type) {
  case BaseType::int8:
  case BaseType::int16:
  case BaseType::int24:
  case BaseType::int32:
  case BaseType::int48:
  case BaseType::int64:
    return true;
  default:
    return false;
  }
}

bool Analyzer::is_int(BaseType type) {
  switch (type) {
  case BaseType::uint8:
  case BaseType::uint16:
  case BaseType::uint24:
  case BaseType::uint32:
  case BaseType::uint48:
  case BaseType::uint64:
    return true;
  default:
    return false;
  }
}

// an annoying pickle
// >> << + - * / % ^ & |
bool Analyzer::valid_binary(TypeInfo ltype, TypeInfo rtype, TokenType op) {}

// user types can be tricky don't allow for now
// make more concrete rules later
bool Analyzer::valid_unary(TypeInfo utype, TokenType op) {
  if ((utype.base == BaseType::string &&
       (op != TOKEN_ASTERISK && op != TOKEN_AND)) ||
      utype.base == BaseType::user) {
    return false;
  }

  switch (op) {
  case TOKEN_PLUS:
    return true;
  case TOKEN_MINUS:
    return true;
  case TOKEN_ASTERISK:
    if (utype.pointer_depth == 0) {
      // error message
      return false;
    }
    return true;
  case TOKEN_EXCLAM:
    if (is_fp(utype.base)) {
      // warning
    }
    return true;
  case TOKEN_BIT_NOT:
    if (is_fp(utype.base)) {
      // error message
      return false;
    }
    return true;
  case TOKEN_AND:
    return true;
  case TOKEN_PLUSPLUS:
    return true;
  case TOKEN_MINUSMINUS:
    return true;
  default:
    return false;
  }
}

bool Analyzer::has_field(string name) {
  return utypemembers.find(name) != utypemembers.end();
}

void Analyzer::add_cast(TypeInfo casted_type, NodePtr castee) {}

TypeInfo Analyzer::field_type(string name) {
  if (utypemembers.find(name) != utypemembers.end()) {
    Declarator *dec = utypemembers[name]->get_if<Declarator>();
    if (dec) {
      return dec->type;
    }
  }

  return TypeInfo{BaseType::invalid, {}, 0, "", nullptr, {}};
}

void Analyzer::enter_scope() { scope_stack.push_back({}); }

void Analyzer::exit_scope() { scope_stack.pop_back(); }

void Analyzer::add_symbol(string name, NodePtr node) {
  if (scope_stack.size() == 0) {
    return;
  }

  map<string, NodePtr> scope = scope_stack.back();
  if (scope.find(name) != scope.end()) {
    // error redefinition handle
  } else {
    scope[name] = std::move(node);
  }
}

NodePtr Analyzer::get_symbol(string name) {
  for (map<string, NodePtr> scope : scope_stack) {
    if (scope.find(name) != scope.end()) {
      return std::move(scope[name]);
    }
  }

  return nullptr;
}

NodePtr Analyzer::get_function_symbol(string name) {
  if (scope_stack.size() == 0) {
    return nullptr;
  }

  map<string, NodePtr> scope = scope_stack.front();
  if (scope.find(name) != scope.end()) {
    return std::move(scope[name]);
  }

  return nullptr;
}

void Analyzer::resolution() {}

void Analyzer::inference() {}

void Analyzer::check() {}

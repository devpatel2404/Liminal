#include "../include/ast.hpp"
#include "../include/token.hpp"
#include <cstdint>
#include <set>
#include <stack>

using namespace LiminalAst;
using namespace LiminalTokens;
using std::set;
using std::stack;

namespace LiminalParser {

enum class RecoveryLevel {
  expression,
  declaration,
  statement,
  compound,
  top_level
};

enum class Result {
  matched,
  ignored,
  mismatched,
  unmatched_closer,
  opened,
};

class DelimiterGuard {
public:
  Result observe(TokenType type) {
    switch (type) {
    case TOKEN_LPAREN:
    case TOKEN_LBRACE:
    case TOKEN_LBRACKET:
      stack.push(type);
      return Result::opened;
    case TOKEN_RPAREN:
      return match_closer(TOKEN_LPAREN);
    case TOKEN_RBRACKET:
      return match_closer(TOKEN_LBRACKET);
    case TOKEN_RBRACE:
      return match_closer(TOKEN_LBRACE);

    default:
      return Result::ignored;
    }
  }

  bool empty() { return stack.size() == 0; }

  void reset() {
    while (!stack.empty()) {
      stack.pop();
    }
  }

private:
  stack<TokenType> stack = {};

  Result match_closer(TokenType expected) {
    if (empty())
      return Result::unmatched_closer;
    if (stack.top() != expected)
      return Result::mismatched;
    stack.pop();
    return Result::matched;
  }
};

struct CheckPoint {
  uint32_t pos;
  TokenType type;

  CheckPoint(uint32_t pos, TokenType type) : pos(pos), type(type) {}
};

class Parser {
public:
  vector<Token> tokens;
  NodePtr root;
  void parse();

  Parser(vector<Token> toks) : tokens(std::move(toks)) {
    if (tokens.size() == 0 || tokens.back().type != TOKEN_EOF) {
      std::cout << "Parser got malformed token list exiting." << std::endl;
      exit(1);
    }
  }

private:
  uint32_t pos = 0;
  size_t depth = 0;
  const size_t max_d = 200;
  DelimiterGuard guard;
  set<string> user_types;

  // utils
  const Token &peek();
  const Token &curr();
  const Token &previous();
  void advance();
  bool check(TokenType type);
  bool match(TokenType type);
  const Token &consume(TokenType type);
  bool expect(TokenType type, string msg);
  bool is_invalid_token(Token tok);
  bool at_end();
  bool is_literal(TokenType type);
  bool is_type(Token t);
  LiminalAst::BaseType get_type(TokenType t);
  bool is_unary_op(TokenType type);
  bool is_postfix_op(TokenType type);
  bool start_expr(TokenType type);
  CheckPoint point();
  bool check_progress(CheckPoint prev);
  uint32_t get_binding_power(TokenType type);
  bool is_right_assoc(TokenType type);
  void synchronize(RecoveryLevel level, vector<TokenType> sync_toks); // this
  void report_error();
  void increment_depth();
  void decrement_depth();
  bool max_depth();
  NodePtr make_error_node(Node *parent, bool phantom);
  void add_child(Node *parent, NodeList &parent_list, NodePtr child);
  TypeInfo make_unresolved();

  // top level
  NodePtr parse_top(Node *parent);
  NodePtr parse_function(Node *parent);
  NodePtr parse_enum(Node *parent);
  NodePtr parse_type(Node *parent);
  NodePtr parse_global_declaration(Node *parent);

  // statement level
  NodePtr parse_statement(Node *parent);
  NodePtr parse_compound_statement(Node *parent);
  NodePtr parse_declaration(Node *parent);
  NodePtr parse_declarator(Node *parent, TypeInfo info);
  NodePtr parse_expression_statement(Node *parent);
  NodePtr parse_if_statement(Node *parent);
  NodePtr parse_for_loop(Node *parent);
  NodePtr parse_for_iteration(Node *parent);
  NodePtr parse_while(Node *parent);
  NodePtr parse_switch_statement(Node *parent);
  CaseArm parse_case_statement(Node *parent);
  NodePtr parse_return_statement(Node *parent);
  NodePtr parse_break(Node *parent);
  NodePtr parse_continue(Node *parent);

  // expresion level
  NodePtr parse_expression(Node *parent);
  NodePtr pratt_parse(Node *parent, size_t bp);
  NodePtr parse_primary(Node *parent);
  NodePtr parse_prefix(Node *parent);
  NodePtr parse_postfix(NodePtr left);
  NodePtr parse_infix(NodePtr left);
  NodePtr parse_function_call(Node *parent);
  NodePtr parse_array_literal(Node *parent);
  NodePtr parse_instance(Node *parent);
  FieldInit parse_instance_field(Node *parent);
  NodePtr parse_member(NodePtr left, bool ptr);
  NodePtr parse_cast(Node *parent);
  NodePtr parse_index(NodePtr left);
  NodePtr parse_literal(Node *parent);
  NodePtr parse_reference(Node *parent);
};
} // namespace LiminalParser

#include "./parser.hpp"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>

// Make Error handling better and add depth limits
// need to add delimiter guard

using namespace LiminalParser;
using LiminalAst::BaseType;
using LiminalTokens::TokenType;

const Token &Parser::peek() {
  if (pos + 1 >= tokens.size()) {
    return tokens.back();
  }

  return tokens[pos + 1];
}

const Token &Parser::curr() {
  if (pos >= tokens.size()) {
    throw std::invalid_argument("Token went past EOF");
  }

  return tokens[pos];
}

const Token &Parser::previous() {
  static const Token none(LiminalTokens::TOKEN_ERROR, "", invalid_pos,
                          invalid_pos);
  if (pos == 0) {
    return none;
  }

  return tokens[pos - 1];
}

void Parser::advance() {
  if (pos + 1 == tokens.size()) {
    return;
  }

  pos++;
}

bool Parser::check(TokenType type) { return curr().type == type; }

bool Parser::match(TokenType type) {
  if (curr().type == type) {
    advance();
    return true;
  }

  return false;
}

const Token &Parser::consume(TokenType type) {
  static const Token none(LiminalTokens::TOKEN_ERROR, "", invalid_pos,
                          invalid_pos);
  Token t = curr();
  if (t.type == type) {
    advance();
    return previous();
  }

  return none;
}

bool Parser::expect(TokenType type, string msg) {
  if (match(type)) {
    return true;
  }

  std::cout << msg << std::endl;
  return false;
}

bool Parser::is_invalid_token(Token tok) {
  return tok.start == invalid_pos && tok.end == invalid_pos &&
         tok.type == LiminalTokens::TOKEN_ERROR;
}

bool Parser::at_end() { return pos + 1 == tokens.size(); }

bool Parser::is_literal(TokenType type) {
  switch (type) {
  case TOKEN_LITERAL_NUMERIC:
  case TOKEN_LITERAL_BINARY:
  case TOKEN_LITERAL_CHARACTER:
  case TOKEN_LITERAL_FLOAT:
  case TOKEN_LITERAL_HEX:
  case TOKEN_LITERAL_OCTAL:
  case TOKEN_LITERAL_STRING:
  case TOKEN_TRUE:
  case TOKEN_FALSE:
  case TOKEN_NULL:
    return true;
  default:
    return false;
  }
}

bool Parser::is_type(Token t) {
  switch (t.type) {
  case TOKEN_TYPE_BOOLEAN:
  case TOKEN_TYPE_CHARACTER:
  case TOKEN_TYPE_FP16:
  case TOKEN_TYPE_FP32:
  case TOKEN_TYPE_FP64:
  case TOKEN_TYPE_INT8:
  case TOKEN_TYPE_INT16:
  case TOKEN_TYPE_INT24:
  case TOKEN_TYPE_INT32:
  case TOKEN_TYPE_INT48:
  case TOKEN_TYPE_INT64:
  case TOKEN_TYPE_UINT8:
  case TOKEN_TYPE_UINT16:
  case TOKEN_TYPE_UINT24:
  case TOKEN_TYPE_UINT32:
  case TOKEN_TYPE_UINT48:
  case TOKEN_TYPE_UINT64:
  case TOKEN_TYPE_STRING:
  case TOKEN_TYPE_VOID:
    return true;
  default:
    if (t.type == TOKEN_IDENT && user_types.find(t.value) != user_types.end())
      return true;
    return false;
  }
}

LiminalAst::BaseType Parser::get_type(TokenType t) {
  switch (t) {
  case TOKEN_TYPE_BOOLEAN:
    return BaseType::boolean;
  case TOKEN_TYPE_CHARACTER:
    return BaseType::character;
  case TOKEN_TYPE_FP16:
    return BaseType::fp16;
  case TOKEN_TYPE_FP32:
    return BaseType::fp32;
  case TOKEN_TYPE_FP64:
    return BaseType::fp64;
  case TOKEN_TYPE_INT8:
    return BaseType::int8;
  case TOKEN_TYPE_INT16:
    return BaseType::int8;
  case TOKEN_TYPE_INT24:
    return BaseType::int16;
  case TOKEN_TYPE_INT32:
    return BaseType::int32;
  case TOKEN_TYPE_INT48:
    return BaseType::int48;
  case TOKEN_TYPE_INT64:
    return BaseType::int64;
  case TOKEN_TYPE_UINT8:
    return BaseType::uint8;
  case TOKEN_TYPE_UINT16:
    return BaseType::uint16;
  case TOKEN_TYPE_UINT24:
    return BaseType::uint24;
  case TOKEN_TYPE_UINT32:
    return BaseType::uint32;
  case TOKEN_TYPE_UINT48:
    return BaseType::uint48;
  case TOKEN_TYPE_UINT64:
    return BaseType::uint64;
  case TOKEN_TYPE_STRING:
    return BaseType::string;
  case TOKEN_TYPE_VOID:
    return BaseType::void_type;
  case TOKEN_IDENT:
    return BaseType::user;
  default:
    return BaseType::invalid;
  }
}

bool Parser::is_unary_op(TokenType type) {
  switch (type) {
  case TOKEN_PLUS:
  case TOKEN_MINUS:
  case TOKEN_ASTERISK:
  case TOKEN_EXCLAM:
  case TOKEN_BIT_NOT:
  case TOKEN_AND:
  case TOKEN_PLUSPLUS:
  case TOKEN_MINUSMINUS:
    return true;
  default:
    return false;
  }
}

bool Parser::is_postfix_op(TokenType type) {
  switch (type) {
  case TOKEN_PLUSPLUS:
  case TOKEN_MINUSMINUS:
  case TOKEN_PERIOD:
  case TOKEN_RIGHT_ARROW:
  case TOKEN_LBRACKET:
    return true;
  default:
    return false;
  }
}

bool Parser::start_expr(TokenType type) {
  switch (type) {
  case TOKEN_IDENT:
  case TOKEN_LITERAL_BINARY:
  case TOKEN_LITERAL_CHARACTER:
  case TOKEN_LITERAL_FLOAT:
  case TOKEN_LITERAL_HEX:
  case TOKEN_LITERAL_NUMERIC:
  case TOKEN_LITERAL_OCTAL:
  case TOKEN_LITERAL_STRING:
  case TOKEN_TRUE:
  case TOKEN_FALSE:
  case TOKEN_NULL:
  case TOKEN_LPAREN:
  case TOKEN_LBRACKET:
  case TOKEN_LBRACE:
  case TOKEN_EXCLAM:
  case TOKEN_BIT_NOT:
  case TOKEN_ASTERISK:
  case TOKEN_AND:
  case TOKEN_PLUSPLUS:
  case TOKEN_MINUSMINUS:
  case TOKEN_PLUS:
  case TOKEN_MINUS:
    return true;
  default:
    return false;
  }
}

CheckPoint Parser::point() { return CheckPoint(pos, curr().type); }

bool Parser::check_progress(CheckPoint prev) {
  if (pos == prev.pos) {
    // emit diag
    advance();
    return false; // progress check failed
  }

  return true; // progress check succeeded
}

uint32_t Parser::get_binding_power(TokenType type) {
  switch (type) {
  case TOKEN_PLUSEQ:
  case TOKEN_MINUSEQ:
  case TOKEN_ASTERISKEQ:
  case TOKEN_BACKSLASHEQ:
  case TOKEN_ANDEQ:
  case TOKEN_OREQ:
  case TOKEN_XOREQ:
  case TOKEN_MODULOEQ:
  case TOKEN_SHIFTLEFTEQU:
  case TOKEN_SHIFTRIGHTEQU:
  case TOKEN_EQU:
    return 1;
  case TOKEN_OROR:
    return 2;
  case TOKEN_ANDAND:
    return 3;
  case TOKEN_OR:
    return 4;
  case TOKEN_XOR:
    return 5;
  case TOKEN_AND:
    return 6;
  case TOKEN_EXCLAMEQ:
  case TOKEN_EQEQ:
    return 7;
  case TOKEN_GREATER:
  case TOKEN_GREATEROREQ:
  case TOKEN_LESS:
  case TOKEN_LESSOREQ:
    return 8;
  case TOKEN_SHIFTLEFT:
  case TOKEN_SHIFTRIGHT:
    return 9;
  case TOKEN_PLUS:
  case TOKEN_MINUS:
    return 10;
  case TOKEN_ASTERISK:
  case TOKEN_BACKSLASH:
  case TOKEN_MODULO:
    return 11;
  case TOKEN_PLUSPLUS:
  case TOKEN_MINUSMINUS:
  case TOKEN_EXCLAM:
  case TOKEN_BIT_NOT:
    return 12;
  default:
    return 0;
  }
}

bool Parser::is_right_assoc(TokenType type) {
  switch (type) {
  case TOKEN_EQU:
  case TOKEN_PLUSEQ:
  case TOKEN_MINUSEQ:
  case TOKEN_ASTERISKEQ:
  case TOKEN_BACKSLASHEQ:
  case TOKEN_ANDEQ:
  case TOKEN_OREQ:
  case TOKEN_XOREQ:
  case TOKEN_MODULOEQ:
  case TOKEN_SHIFTLEFTEQU:
  case TOKEN_SHIFTRIGHTEQU:
    return true;
  default:
    return false;
  }
}

// should sync statement also consider other statements ?
void Parser::synchronize(RecoveryLevel level, vector<TokenType> sync_toks) {
  Token start = curr();

  while (!at_end()) {
    TokenType c = curr().type;
    for (TokenType t : sync_toks) {
      if (c == t) {
        break;
      }
    }

    switch (level) {
    case RecoveryLevel::expression:
      if (check(TOKEN_COMMA) || check(TOKEN_SEMICOLON) || check(TOKEN_RPAREN) ||
          check(TOKEN_RBRACKET) || check(TOKEN_RBRACE) || check(TOKEN_COLON))
        return;
      break;

    case RecoveryLevel::declaration:
      if (check(TOKEN_SEMICOLON) || check(TOKEN_RBRACE) || check(TOKEN_EOF))
        return;
      break;

    case RecoveryLevel::statement:
      if (check(TOKEN_RBRACE) || check(TOKEN_CASE) || check(TOKEN_DEFAULT) ||
          check(TOKEN_EOF))
        return;
      break;

    case RecoveryLevel::compound:
      if (check(TOKEN_RBRACE) || check(TOKEN_EOF))
        return;
      break;

    case RecoveryLevel::top_level:
      if (check(TOKEN_FUNCTION) || check(TOKEN_TYPE) || check(TOKEN_ENUM) ||
          check(TOKEN_EOF))
        return;
      break;
    }

    advance();
  }

  // get token string for better printing
  if (at_end()) {
    std::cout << "Token Start: " << start.start << ", End: " << start.end
              << ", Type: " << token_type_to_string(start.type)
              << ", Value: " << start.value << " Recovered to EOF" << std::endl;
  }
}

void Parser::report_error() { return; }

void Parser::increment_depth() { depth++; }

void Parser::decrement_depth() { depth--; }

bool Parser::max_depth() { return depth >= max_d; }

NodePtr Parser::make_error_node(Node *parent, bool phantom) {
  if (parent == nullptr) {
    throw std::invalid_argument("Error node parent cannot be null");
  }

  Token t = curr();
  NodePtr node = LiminalAst::make_node<LiminalAst::ErrorNode>(
      Span({t.start, t.end}), parent,
      ErrorNode{.phantom = phantom, .message = ""});
  return node;
}

void Parser::add_child(Node *parent, NodeList &parent_list, NodePtr child) {
  if (parent == nullptr || child == nullptr) {
    throw std::invalid_argument("Add child did not get valid arguments");
  }

  if (ExprStmt *expr = child->get_if<LiminalAst::ExprStmt>()) {
    parent_list.reserve(parent_list.size() + expr->expressions.size());
    for (NodePtr &n : expr->expressions) {
      if (!n) {
        continue;
      }

      n->parent = parent;
      parent_list.push_back(std::move(n));
    }

    expr->expressions.clear();
  } else if (VarDeclStmt *decls = child->get_if<VarDeclStmt>()) {
    parent_list.reserve(parent_list.size() + decls->declarators.size());
    for (NodePtr &n : decls->declarators) {
      if (!n) {
        continue;
      }

      n->parent = parent;
      parent_list.push_back(std::move(n));
    }

    decls->declarators.clear();
  } else if (!child->holds<EmptyStmt>()) {
    child->parent = parent;
    parent_list.push_back(std::move(child));
  }
}

TypeInfo Parser::make_unresolved() {
  return {
      .base = BaseType::unresolved,
      .qualifiers = {},
      .pointer_depth = 0,
      .name = "",
      .resolved_type = nullptr,
      .dimensions = {},
  };
}

void Parser::parse() {
  root = LiminalAst::make_node<LiminalAst::Program>(
      {invalid_pos, invalid_pos}, nullptr,
      LiminalAst::Program{.declarations = {}});

  auto program = root->get_if<Program>();
  while (!at_end()) {
    NodePtr top_statement = parse_top(root.get());
    if (!top_statement->holds<ErrorNode>()) {
      add_child(root.get(), program->declarations, std::move(top_statement));
    }
  }

  return;
}

NodePtr Parser::parse_top(Node *parent) {
  Token t = curr();
  switch (t.type) {
  case TOKEN_FUNCTION:
    return parse_function(parent);
  case TOKEN_ENUM:
    return parse_enum(parent);
  case TOKEN_TYPE:
    return parse_type(parent);
  default:
    if (is_type(t))
      return parse_global_declaration(parent);
    break;
  }

  uint32_t start = t.start;
  synchronize(RecoveryLevel::top_level, {});
  return make_node<ErrorNode>({start, previous().end}, parent,
                              ErrorNode{.phantom = false, .message = ""});
}

NodePtr Parser::parse_function(Node *parent) {
  uint32_t start = consume(TOKEN_FUNCTION).start;
  TypeInfo info = make_unresolved();
  NodePtr func;
  // qualifier

  Token type = curr();
  if (is_type(type)) {
    info.name = type.value;
    info.base = get_type(type.type);
  } else {
    // might be too lenient or should i just give up function ?
    synchronize(RecoveryLevel::top_level,
                {TOKEN_ASTERISK, TOKEN_IDENT, TOKEN_LPAREN, TOKEN_RPAREN,
                 TOKEN_LBRACE, TOKEN_RBRACE});
  }

  while (match(TOKEN_ASTERISK)) {
    info.pointer_depth++;
  }

  Token name = consume(TOKEN_IDENT);
  if (name.type != TOKEN_IDENT) {
    // error sync? does it matter
    synchronize(RecoveryLevel::top_level,
                {TOKEN_LPAREN, TOKEN_RPAREN, TOKEN_LBRACE, TOKEN_RBRACE});
  }

  // recover to RPAREN or LBRACE, RBRACE
  expect(TOKEN_LPAREN, "expected '(' to open parameter list");

  // param list
  vector<Parameter> params = {};
  if (curr().type != TOKEN_RPAREN) {
    do {
      if (curr().type == TOKEN_COMMA) {
        // report error continue;
        continue;
      }

      TypeInfo param_info = make_unresolved();

      // qualifiers

      Token t = curr();
      if (is_type(t)) {
        param_info.name = t.value;
        param_info.base = get_type(t.type);
        advance();
      } else {
        // error
        synchronize(RecoveryLevel::declaration,
                    {TOKEN_COMMA, TOKEN_RPAREN, TOKEN_LBRACE});
        continue;
      }

      t = consume(TOKEN_IDENT);
      if (t.type != TOKEN_IDENT) {
        synchronize(RecoveryLevel::declaration,
                    {TOKEN_COMMA, TOKEN_RPAREN, TOKEN_LBRACE});
        continue;
      }

      if (match(TOKEN_LBRACKET)) {
        advance();
        do {
          NodePtr dim = nullptr;
          if (!check(TOKEN_RBRACKET)) {
            // if error just make it null again?
            dim = parse_expression(parent);
          }

          if (!expect(TOKEN_RBRACKET, "expected ']'")) {
            synchronize(RecoveryLevel::declaration,
                        {TOKEN_RPAREN, TOKEN_LBRACKET, TOKEN_COMMA});
          }
          info.dimensions.push_back(dim);
        } while (match(TOKEN_LBRACKET));
      }

      Parameter param = Parameter{
          .type = param_info, .name = t.value, .name_span = {t.start, t.end}};
      params.push_back(param);
    } while (match(TOKEN_COMMA));
  }

  if (!expect(TOKEN_RPAREN, "expected ')' to close parameter list")) {
    synchronize(RecoveryLevel::top_level, {TOKEN_LBRACE, TOKEN_SEMICOLON});
  }

  if (match(TOKEN_SEMICOLON)) {
    func = make_node<Function>({start, previous().end}, parent,
                               Function{.return_type = info,
                                        .name = name.value,
                                        .name_span = {name.start, name.end},
                                        .params = params,
                                        .body = {make_node<EmptyStmt>(
                                            {previous().start, previous().end},
                                            func.get(), EmptyStmt{})},
                                        .is_declaration = true});
  }

  NodePtr body = parse_compound_statement(func.get());
  func = make_node<Function>({start, body->span.end}, parent,
                             Function{.return_type = info,
                                      .name = name.value,
                                      .name_span = {name.start, name.end},
                                      .params = params,
                                      .body = std::move(body),
                                      .is_declaration = false});
  return func;
}

NodePtr Parser::parse_enum(Node *parent) {
  uint32_t start = consume(TOKEN_ENUM).start;
  Token name = consume(TOKEN_IDENT);
  if (name.type != TOKEN_IDENT) {
    // error
  }

  expect(TOKEN_LBRACE, "expected '{' to open enum member list");
  vector<EnumMember> members;
  if (!check(TOKEN_RBRACE)) {
    do {
      if (peek().type == TOKEN_COMMA) {
        // error sync
        continue;
      }

      Token mem_name = consume(TOKEN_IDENT);
      if (mem_name.type != TOKEN_IDENT) {
        synchronize(RecoveryLevel::expression, {});
        continue;
      }

      EnumMember member = {
          .name = mem_name.value,
          .name_span = {.start = mem_name.start, .end = mem_name.end},
          .explicit_value = std::nullopt};
      members.push_back(member);
    } while (match(TOKEN_COMMA));
  }

  expect(TOKEN_RBRACE, "expected '}' to close enum member list");
  return make_node<EnumDecl>({start, previous().end}, parent,
                             EnumDecl{.name = name.value,
                                      .name_span = {name.start, name.end},
                                      .members = members});
}

NodePtr Parser::parse_type(Node *parent) {
  uint32_t start = consume(TOKEN_TYPE).start;
  Token ident = consume(TOKEN_IDENT);
  if (ident.type != TOKEN_IDENT) {
    Token e = curr();
    synchronize(RecoveryLevel::top_level, {TOKEN_LBRACE});
    if (peek().type != TOKEN_LBRACE)
      return make_node<ErrorNode>({curr().start, curr().end}, parent,
                                  ErrorNode{.phantom = false, .message = ""});
  }

  expect(TOKEN_LBRACE, "expected type opening brace");
  // if not LBRACE Try speculative and if not valid then comeback and sync

  vector<Field> fields;
  if (!check(TOKEN_RBRACE)) {
    do {
      TypeInfo type = make_unresolved();

      // qualifier

      if (is_type(curr())) {
        Token t = curr();
        type.name = t.value;
        type.base = get_type(t.type);
        advance();
      } else {
        synchronize(RecoveryLevel::declaration, {TOKEN_COMMA});
        continue;
      }

      while (match(TOKEN_SEMICOLON)) {
        type.pointer_depth++;
      }

      Token name = consume(TOKEN_IDENT);
      if (name.type != TOKEN_IDENT) {
        synchronize(RecoveryLevel::declaration, {TOKEN_COMMA});
        continue;
      }

      if (match(TOKEN_LBRACKET)) {
        advance();
        do {
          NodePtr dim = nullptr;
          if (!check(TOKEN_RBRACKET)) {
            // if error just make it null again?
            dim = parse_expression(parent);
          }

          expect(TOKEN_RBRACKET, "expected ']'");
          if (!expect(TOKEN_RBRACKET, "expected ']'")) {
            synchronize(RecoveryLevel::declaration,
                        {TOKEN_LBRACKET, TOKEN_RBRACKET});
          }

          type.dimensions.push_back(dim);
        } while (match(TOKEN_LBRACKET));
      }

      // allow for default init

      Field field = Field{
          .name = name.value, .type = type, .offset = (uint32_t)fields.size()};
      fields.push_back(field);
    } while (!check(TOKEN_RBRACE));
  }

  expect(TOKEN_RBRACE, "expected type closing brace");

  return make_node<TypeDecl>({start, previous().end}, parent,
                             TypeDecl{.name = ident.value,
                                      .name_span = {ident.start, ident.end},
                                      .fields = fields});
}

NodePtr Parser::parse_global_declaration(Node *parent) {
  return parse_declaration(parent);
}

// top_level and parse_statement sync is different from other syncs
NodePtr Parser::parse_statement(Node *parent) {
  Token t = curr();
  switch (t.type) {
  case TOKEN_RETURN:
    return parse_return_statement(parent);
  case TOKEN_SWITCH:
    return parse_switch_statement(parent);
  case TOKEN_BREAK:
    return parse_break(parent);
  case TOKEN_CONTINUE:
    return parse_continue(parent);
  case TOKEN_IF:
    return parse_if_statement(parent);
  case TOKEN_FOR:
    return parse_for_loop(parent);
  case TOKEN_WHILE:
    return parse_while(parent);
  case TOKEN_ELSE:
    advance();
    if (curr().type == TOKEN_IF) {
      // print error
      return parse_if_statement(parent);
    }
    return parse_statement(parent);
  case TOKEN_LBRACE:
    return parse_compound_statement(parent);
  case TOKEN_SEMICOLON:
    advance();
    return make_node<EmptyStmt>({t.start, t.end}, parent, EmptyStmt{});
  default:
    // eventually check for qualifiers
    if (is_type(t))
      return parse_declaration(parent);
    if (start_expr(t.type))
      return parse_expression_statement(parent);
  }

  synchronize(RecoveryLevel::statement, {});
  return make_error_node(parent, false);
}

NodePtr Parser::parse_compound_statement(Node *parent) {
  uint32_t start = curr().start;
  uint32_t end = curr().end;
  expect(TOKEN_LBRACE, "compound_statement is missing opening brace");
  // more difficult to know what to do with the opening delimiter
  NodePtr compound;
  vector<NodePtr> statements = {};
  while (!check(TOKEN_RBRACE)) {
    NodePtr stmt = parse_statement(compound.get());
    if (!stmt->holds<ErrorNode>() && !stmt->holds<EmptyStmt>()) {
      statements.push_back(stmt);
    }
    end = stmt->span.end;
  }

  if (!expect(TOKEN_RBRACE, "compound_statement is missing closing brace")) {
    synchronize(RecoveryLevel::statement, {});
  }
  return make_node<Block>({start, end}, parent,
                          Block{.statements = statements, .flags = 0});
}

// handle qualifiers
NodePtr Parser::parse_declaration(Node *parent) {
  uint32_t start = curr().start;
  NodePtr decl;
  NodeList decls;
  TypeInfo base = make_unresolved();

  // qualififers

  Token c = curr();
  if (is_type(c)) {
    base.base = get_type(c.type);
    base.name = c.value;
  } else if (c.type == TOKEN_IDENT) {
    // unknown type
    base.base = BaseType::invalid; // user / invalid / unresolved
    base.name = c.value;
  } else {
    base.name = "";
    base.base = BaseType::invalid;
    // error
  }
  advance();

  do {
    if (check(TOKEN_COMMA)) {
      // error
      continue;
    }

    CheckPoint p = point();
    TypeInfo info = base;
    while (match(TOKEN_ASTERISK)) {
      info.pointer_depth++;
    }

    NodePtr declaration = parse_declarator(decl.get(), info);
    if (declaration->holds<ErrorNode>()) {
      synchronize(RecoveryLevel::declaration, {TOKEN_COMMA});
    } else {
      decls.push_back(declaration);
    }

    check_progress(p);
  } while (match(TOKEN_COMMA));

  if (!expect(TOKEN_SEMICOLON, "expected ';' after declarations")) {
    synchronize(RecoveryLevel::statement, {});
  }

  decl = make_node<VarDeclStmt>({start, invalid_pos}, parent,
                                VarDeclStmt{.declarators = decls});
  return decl;
}

NodePtr Parser::parse_declarator(Node *parent, TypeInfo info) {
  NodePtr dec, init = nullptr;
  Token t = curr();
  uint32_t start = t.start;
  if (!match(TOKEN_IDENT)) {
    return make_node<ErrorNode>({t.start, t.start}, parent,
                                ErrorNode{.phantom = true, .message = ""});
  }

  if (match(TOKEN_LBRACKET)) {
    advance();
    do {
      NodePtr dim = nullptr;
      if (!check(TOKEN_RBRACKET)) {
        // if error just make it null again?
        dim = parse_expression(dec.get());
      }

      if (!expect(TOKEN_RBRACKET, "expected ']'"))
        synchronize(RecoveryLevel::declaration,
                    {TOKEN_COMMA, TOKEN_LBRACKET, TOKEN_RBRACKET});
      info.dimensions.push_back(dim);
    } while (match(TOKEN_LBRACKET));
  }

  if (match(TOKEN_EQU)) {
    init = parse_expression(dec.get());
  }

  dec = make_node<Declarator>({start, previous().end}, parent,
                              Declarator{.type = info,
                                         .name = t.value,
                                         .name_span = {t.start, t.end},
                                         .flags = DeclFlags::none,
                                         .scope_level = 0,
                                         .initializer = std::move(init)});
  return dec;
}

NodePtr Parser::parse_expression_statement(Node *parent) {
  uint32_t start = curr().start;
  NodeList exprs;
  NodePtr exprstmt;
  NodePtr expr = parse_expression(exprstmt.get());
  if (expr->holds<ErrorNode>()) {
    synchronize(RecoveryLevel::expression, {});
  } else {
    exprs.push_back(expr);
  }

  while (match(TOKEN_SEMICOLON)) {
    expr = parse_expression(exprstmt.get());
    if (expr->holds<ErrorNode>()) {
      synchronize(RecoveryLevel::expression, {});
      continue;
    }
    exprs.push_back(expr);
  }

  exprstmt = make_node<ExprStmt>({start, invalid_pos}, parent, ExprStmt{exprs});
  return exprstmt;
}

NodePtr Parser::parse_if_statement(Node *parent) {
  uint32_t start = consume(TOKEN_IF).start;
  NodePtr if_stmt;
  // sync ?
  expect(TOKEN_LPAREN, "expected if condition opening parenthesis");
  NodePtr cond = parse_expression(if_stmt.get());

  if (!expect(TOKEN_RPAREN, "expected if condition closing parenthesis")) {
    synchronize(RecoveryLevel::statement, {TOKEN_SEMICOLON, TOKEN_LBRACE});
  }

  NodePtr body = parse_statement(if_stmt.get());
  NodePtr else_part = nullptr;
  if (check(TOKEN_ELSE)) {
    if (peek().type == TOKEN_IF) {
      advance();
      else_part = parse_if_statement(if_stmt.get());
    } else {
      else_part = parse_statement(if_stmt.get());
    }
  }

  if_stmt = make_node<IfStmt>({start, (else_part->span.end == invalid_pos)
                                          ? body->span.end
                                          : else_part->span.end},
                              parent,
                              IfStmt{.condition = std::move(cond),
                                     .then_branch = std::move(body),
                                     .else_branch = std::move(else_part)});
  return if_stmt;
}

NodePtr Parser::parse_for_loop(Node *parent) {
  uint32_t start = consume(TOKEN_FOR).start;
  expect(LiminalTokens::TOKEN_LPAREN, "expected '(' to open for loop header");

  // step 1 decl / expressionstmt
  NodePtr for_loop, init, cond, iter;
  NodeList inits = {}, iters = {};
  Token t = curr();
  if (is_type(t)) {
    init = parse_declaration(for_loop.get());
    inits = init->get_if<VarDeclStmt>()->declarators;
  } else if (start_expr(t.type)) {
    init = parse_expression_statement(for_loop.get());
    inits = init->get_if<ExprStmt>()->expressions;
  } else if (t.type == TOKEN_SEMICOLON) {
    init = parse_statement(for_loop.get());
    inits = {};
  } else {
    // error not correct
    synchronize(RecoveryLevel::expression, {});
  }

  // step 2 cond expr
  t = curr();
  if (start_expr(t.type)) {
    cond = parse_expression(for_loop.get());
  } else if (t.type == TOKEN_SEMICOLON) {
    cond = parse_statement(for_loop.get());
  } else {
    // error recover
    synchronize(RecoveryLevel::expression, {});
  }

  // step 3 exprstmt
  t = curr();
  if (start_expr(t.type)) {
    init = parse_expression_statement(for_loop.get());
    inits = init->get_if<ExprStmt>()->expressions;
  } else if (t.type == TOKEN_RPAREN) {
    inits = {};
  } else {
    // error
    synchronize(RecoveryLevel::expression, {TOKEN_LBRACE});
  }

  if (!expect(LiminalTokens::TOKEN_RPAREN,
              "expected ')' to close for loop header")) {
    synchronize(RecoveryLevel::statement, {TOKEN_LBRACE, TOKEN_SEMICOLON});
  }

  NodePtr body = parse_statement(parent);
  for_loop = make_node<ForStmt>({start, body->span.end}, parent,
                                ForStmt{.initializers = std::move(inits),
                                        .condition = std::move(cond),
                                        .updates = std::move(iters),
                                        .body = std::move(body)});
  return for_loop;
}

NodePtr Parser::parse_while(Node *parent) {
  uint32_t start = consume(TOKEN_WHILE).start;
  expect(TOKEN_LPAREN, "expected '(' after while");
  NodePtr while_loop, cond = parse_expression(while_loop.get());
  if (!expect(LiminalTokens::TOKEN_RPAREN,
              "expected ')' to close while condition")) {
    synchronize(RecoveryLevel::expression, {TOKEN_LBRACE});
  }

  // should not call parse_statement immediately
  NodePtr body = parse_statement(while_loop.get());
  if (body->holds<ErrorNode>()) {
    // error
    // sync to next statement ?
  }

  return make_node<WhileStmt>(
      {start, body->span.end}, parent,
      WhileStmt{.condition = std::move(cond), .body = std::move(body)});
}

// start adding delimiter guard
NodePtr Parser::parse_switch_statement(Node *parent) {
  uint32_t start = curr().start;
  NodePtr switch_stmt;
  advance();
  expect(TOKEN_LPAREN, "expected '(' to open switch condition");

  NodePtr cond = parse_expression(switch_stmt.get());
  expect(TOKEN_RPAREN, "expected ')' to close switch condition");
  expect(TOKEN_LBRACE, "expected '{' to open switch body");

  Token tok = curr();
  vector<CaseArm> cases;
  while (!at_end() && tok.type != TOKEN_RBRACE) {
    if (tok.type == TOKEN_CASE || tok.type == TOKEN_DEFAULT) {
      cases.push_back(parse_case_statement(switch_stmt.get()));
    } else {
      synchronize(RecoveryLevel::statement, {});
    }
  }

  // sync
  expect(TOKEN_RBRACE, "expected '}' to close switch body");

  return make_node<SwitchStmt>(
      {start, previous().end}, parent,
      SwitchStmt{.condition = std::move(cond), .arms = cases});
}

// Dont liek CaseArm handling
CaseArm Parser::parse_case_statement(Node *parent) {
  Token tok = curr();
  advance();
  bool c = tok.type == TOKEN_CASE;
  CaseArm case_arm = CaseArm{.label = (c) ? parse_expression(parent) : nullptr,
                             .statements = {},
                             .span = {tok.start, invalid_pos}};
  expect(TOKEN_SEMICOLON, (c ? "Case expected semicolon after label"
                             : "Default expected semicolon"));

  tok = curr();
  while (!at_end() && tok.type != TOKEN_CASE && tok.type != TOKEN_DEFAULT &&
         tok.type != TOKEN_RBRACE) {
    NodePtr stmt = parse_statement(parent);
    add_child(parent, case_arm.statements, std::move(stmt));
    tok = curr();
  }

  case_arm.span.end = case_arm.statements.back()->span.end;
  return case_arm;
}

NodePtr Parser::parse_return_statement(Node *parent) {
  uint32_t start = curr().start;
  advance();
  if (check(TOKEN_SEMICOLON)) {
    advance();
    return make_node<ReturnStmt>(
        {start, previous().end}, parent,
        ReturnStmt{.type = make_unresolved(), .value = nullptr});
  }

  NodePtr ret;
  NodePtr ret_val = parse_expression(ret.get());
  // recover ?
  expect(TOKEN_SEMICOLON, "expected ';' at the end of a return statement");
  ret = make_node<ReturnStmt>(
      {start, previous().end}, parent,
      ReturnStmt{.type = make_unresolved(), .value = std::move(ret_val)});
  return ret;
}

NodePtr Parser::parse_break(Node *parent) {
  Token b = curr();
  advance();
  Token s = curr();

  if (s.type != TOKEN_SEMICOLON) {
    // error
    s = b;
  } else {
    advance();
  }

  return make_node<BreakStmt>({b.start, s.end}, parent, BreakStmt{});
}

NodePtr Parser::parse_continue(Node *parent) {
  Token c = curr();
  advance();
  Token s = curr();

  if (s.type != TOKEN_SEMICOLON) {
    // error
    s = c;
  } else {
    advance();
  }

  return make_node<ContinueStmt>({c.start, s.end}, parent, ContinueStmt{});
}

NodePtr Parser::parse_expression(Node *parent) {
  return pratt_parse(parent, 0);
}

NodePtr Parser::pratt_parse(Node *parent, size_t bp) {
  NodePtr left = parse_primary(parent);
  if (left->holds<ErrorNode>()) {
    return left;
  }

  while (true) {
    CheckPoint p = point();
    Token tok = curr();
    if (is_postfix_op(tok.type)) {
      left = parse_postfix(std::move(left));
      continue;
    }

    if (get_binding_power(tok.type) <= bp) {
      break;
    }

    left = parse_infix(std::move(left));
    check_progress(p);
  }

  left->span.end = previous().end;
  return left;
}

NodePtr Parser::parse_primary(Node *parent) {
  Token t = curr();
  if (t.type == TOKEN_LPAREN) {
    if (is_type(peek())) {
      return parse_cast(parent);
    }

    advance();
    NodePtr expr = pratt_parse(parent, 0);
    if (expr->holds<ErrorNode>()) {
      return expr;
    }

    expect(TOKEN_RPAREN, "expected ')' to close expression");
    return expr;
  } else if (is_unary_op(t.type)) {
    return parse_prefix(parent);
  } else if (curr().type == TOKEN_IDENT) {
    if (peek().type == TOKEN_LPAREN) {
      return parse_function_call(parent);
    }

    return parse_reference(parent);
  } else if (t.type == TOKEN_LBRACKET) {
    return parse_array_literal(parent);
  } else if (t.type == TOKEN_LBRACE) {
    return parse_instance(parent);
  } else if (is_literal(t.type)) {
    return parse_literal(parent);
  }

  // error parse primary could not parse x
  // sync ?
  return make_node<ErrorNode>({t.start, t.end}, parent,
                              ErrorNode{.phantom = false, .message = ""});
}

NodePtr Parser::parse_prefix(Node *parent) {
  Token op = curr();
  advance();
  NodePtr unary;
  NodePtr operand = pratt_parse(unary.get(), 11);

  if (operand->holds<ErrorNode>()) {
    return make_node<ErrorNode>({op.start, operand->span.end}, parent,
                                ErrorNode{.phantom = false, .message = ""});
  } else {
    unary = make_node<UnaryExpr>({op.start, operand->span.end}, parent,
                                 UnaryExpr{.type = make_unresolved(),
                                           .op = op.value,
                                           .operand = std::move(operand),
                                           .postfix = false});
  }

  return unary;
}

NodePtr Parser::parse_postfix(NodePtr left) {
  Token op = curr();

  if (op.type == TOKEN_PERIOD) {
    return parse_member(std::move(left), false);
  } else if (op.type == TOKEN_RIGHT_ARROW) {
    return parse_member(std::move(left), true);
  } else if (op.type == TOKEN_LBRACKET) {
    return parse_index(std::move(left));
  }

  advance();
  uint32_t start = left->span.start;
  Node *parent = left->parent;
  return make_node<UnaryExpr>({start, op.end}, parent,
                              UnaryExpr{.type = make_unresolved(),
                                        .op = op.value,
                                        .operand = std::move(left),
                                        .postfix = true});
}

NodePtr Parser::parse_infix(NodePtr left) {
  Token op = curr();
  advance();
  uint32_t start = left->span.start;
  Node *grandparent = left->parent;
  NodePtr parent;
  left->parent = parent.get();
  uint32_t bp = get_binding_power(op.type);
  uint32_t next_bp = is_right_assoc(op.type) ? bp - 1 : bp;
  NodePtr right = pratt_parse(parent.get(), next_bp);
  if (right->holds<ErrorNode>()) {
    return make_node<ErrorNode>({start, right->span.end}, grandparent,
                                ErrorNode{.phantom = false, .message = ""});
  }

  return make_node<BinaryExpr>({start, right->span.end}, grandparent,
                               BinaryExpr{.type = make_unresolved(),
                                          .op = op.value,
                                          .lhs = std::move(left),
                                          .rhs = std::move(right)});
}

NodePtr Parser::parse_function_call(Node *parent) {
  Token t = consume(TOKEN_IDENT);
  string name = t.value;
  uint32_t start = t.start, end = t.end;
  NodePtr func_call;
  advance();
  if (!is_invalid_token((t = consume(TOKEN_RPAREN)))) {
    return make_node<CallExpr>({start, t.end}, parent,
                               CallExpr{.info = make_unresolved(),
                                        .func_name = name,
                                        .callee = nullptr,
                                        .arguments = {}});
  }

  end = t.end;
  NodeList args = {};
  do {
    if (check(TOKEN_COMMA)) {
      // error
      continue;
    }

    CheckPoint p = point();
    NodePtr expr = parse_expression(func_call.get());
    if (!expr->holds<ErrorNode>()) {
      args.push_back(std::move(expr));
    }
    end = expr->span.end;
    check_progress(p);
  } while (match(TOKEN_COMMA));

  if (!expect(TOKEN_RPAREN, "expected ')' to close the function call")) {
    // sync
  }

  // what is callee ? for later parts
  func_call = make_node<CallExpr>({start, end}, parent,
                                  CallExpr{.info = make_unresolved(),
                                           .func_name = name,
                                           .callee = nullptr,
                                           .arguments = args});
  return func_call;
}

NodePtr Parser::parse_array_literal(Node *parent) {
  Token t = consume(TOKEN_LBRACKET);
  if (match(TOKEN_RBRACKET)) {
    return make_node<ArrayLiteralExpr>(
        {t.start, previous().end}, parent,
        ArrayLiteralExpr{.info = make_unresolved(), .elements = {}});
  }

  NodePtr array;
  NodeList elements = {};
  uint32_t start = t.start, end = t.end;
  do {
    if (check(TOKEN_COMMA)) {
      // error
      continue;
    }

    CheckPoint p = point();
    NodePtr element = parse_expression(array.get());
    if (!element->holds<ErrorNode>()) {
      elements.push_back(element);
    }
    end = element->span.end;
    check_progress(p);
  } while (match(TOKEN_COMMA));

  return array;
}

NodePtr Parser::parse_instance(Node *parent) {
  uint32_t start = consume(TOKEN_LBRACE).start;
  Token t = curr();
  vector<FieldInit> fields;
  NodePtr inst;
  while (t.type != TOKEN_RBRACE) {
    FieldInit field = parse_instance_field(inst.get());
    if (field.name == "" || field.value == nullptr) {
      // get rid of anything i cannot work with
      continue;
    }
    fields.push_back(parse_instance_field(inst.get()));
  }

  // sync here
  expect(TOKEN_RBRACE, "instaced expected cloasing brace");
  return make_node<InstanceExpr>(
      {start, previous().end}, parent,
      InstanceExpr{.info = make_unresolved(), .fields = fields});
}

FieldInit Parser::parse_instance_field(Node *parent) {
  Token t = curr();
  if (t.type != TOKEN_PERIOD) {
    NodePtr field_val = parse_expression(parent);
    return FieldInit{.info = make_unresolved(),
                     .name = std::nullopt,
                     .value = std::move(field_val),
                     .span = field_val->span};
  }

  uint32_t start = t.start;
  advance();
  Token ident = consume(TOKEN_IDENT);
  if (is_invalid_token(ident)) {
    // error sync return
    synchronize(RecoveryLevel::expression, {});
    return FieldInit{.info = make_unresolved(),
                     .name = "",
                     .value = nullptr,
                     .span{invalid_pos, invalid_pos}};
  }

  if (!expect(TOKEN_EQU, "instance field needs to have a value")) {
    synchronize(RecoveryLevel::expression, {});
    return FieldInit{.info = make_unresolved(),
                     .name = std::nullopt,
                     .value = nullptr,
                     .span = {start, ident.end}};
  }

  NodePtr field_val = parse_expression(parent);
  return FieldInit{.info = make_unresolved(),
                   .name = ident.value,
                   .value = std::move(field_val),
                   .span = {start, field_val->span.end}};
}

NodePtr Parser::parse_member(NodePtr left, bool ptr) {
  uint32_t start = left->span.start;
  Node *grandparent = left->parent;
  advance();
  NodePtr access;
  string member = "";
  Span memspan = Span();

  Token t = curr();
  if (t.type == TOKEN_IDENT) {
    member = t.value;
    memspan = Span({t.start, t.end});
    advance();
  } else {
    // error reporting
  }

  return make_node<MemberExpr>({start, access->span.end}, grandparent,
                               MemberExpr{.info = make_unresolved(),
                                          .object = std::move(left),
                                          .member = member,
                                          .member_span = memspan,
                                          .arrow = ptr});
}

// can you cast uint32 [] ?
NodePtr Parser::parse_cast(Node *parent) {
  uint32_t start = consume(TOKEN_LPAREN).start;
  Token t = curr();
  TypeInfo type = TypeInfo{.base = get_type(t.type),
                           .qualifiers = {},
                           .pointer_depth = 0,
                           .name = t.value,
                           .resolved_type = nullptr,
                           .dimensions = {}};

  advance();

  while (match(TOKEN_ASTERISK)) {
    type.pointer_depth++;
  }

  // sync here
  expect(TOKEN_RPAREN, "expected ')' to close cast type");
  NodePtr caster, castee = parse_expression(caster.get());
  return make_node<CastExpr>({start, castee->span.end}, parent,
                             CastExpr{.target_type = type,
                                      .expr = std::move(castee),
                                      .explicit_cast = true});
}

NodePtr Parser::parse_index(NodePtr left) {
  uint32_t start = left->span.start;
  Node *grandparent = left->parent;
  advance();
  NodePtr idx, idx_expr = parse_expression(idx.get());
  // sync here
  expect(TOKEN_RBRACKET, "expected ']' to close index expression");
  return make_node<IndexExpr>({start, previous().end}, grandparent,
                              IndexExpr{.info = make_unresolved(),
                                        .target = std::move(left),
                                        .index = std::move(idx_expr)});
}

NodePtr Parser::parse_literal(Node *parent) {
  Token current = curr();
  advance();
  NodePtr node = LiminalAst::make_node<LiteralExpr>(
      {current.start, current.end}, parent,
      LiteralExpr{.info = make_unresolved(), .raw = current.value});
  return node;
}

NodePtr Parser::parse_reference(Node *parent) {
  Token ident = consume(TOKEN_IDENT);
  return LiminalAst::make_node<RefExpr>({ident.start, ident.end}, parent,
                                        RefExpr{
                                            .info = make_unresolved(),
                                            .name = ident.value,
                                            .declaration = nullptr,
                                            .ssa_value = nullptr,
                                        });
}

#include "./parser.h"
#include "../analysis/semantic_utils.h"
#include "../diagnostics/print_output.h"
#include "../general/arena_alloc.h"
#include "../general/checkallocation.h"
#include "./parse_expressions.h"
#include "./parser_util.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdnoreturn.h>
#include <string.h>

// imports maybe definitions
// where to use forward progress mostly when I would ever use !match_or_end
// right
ASTNode *parse(ArenaAlloc *alloc, Diagnostic *diagnostic, List *tokens) {
  assert(tokens != NULL);

  if (tokens->size == 0) {
    printf("Parse did not receive compatible arguments.\n");
    return NULL;
  }

  printf("Starting Parser.\n");

  token_handler *handler = arena_malloc(alloc, sizeof(token_handler));
  handler->current = 0;
  handler->depth = 0;
  handler->tokens = tokens;

  ParserContext *cntxt = arena_malloc(alloc, sizeof(ParserContext));
  cntxt->handler = handler;
  cntxt->alloc = alloc;
  cntxt->diagnostic = diagnostic;
  cntxt->user_types = hashmap_new(sizeof(char *), 0, 0, 0, user_type_hash,
                                  user_type_compare, NULL, NULL);

  ASTNode *node = make_typed_node(alloc, Program, NULL);
  node->start = get_current(cntxt)->start;

  List *decl = arena_malloc(alloc, sizeof(List));
  make_list(alloc, decl, 10);

  while (!consume(cntxt, TOKEN_EOF)) {
    add_child(cntxt->alloc, decl, parser_driver(cntxt, node));
  }

  if (get_previous(cntxt)) {
    node->end = get_previous(cntxt)->end;
  }

  hashmap_free(cntxt->user_types);
  node->as.program.decl = decl;
  return node;
}

ASTNode *parser_driver(ParserContext *cntxt, ASTNode *parent) {
  Token *t = get_current(cntxt);
  if (is_user_type(cntxt, t->value) || is_type(t->type)) {
    return parse_declaration_statement(cntxt, parent);
  }

  switch (t->type) {
  case TOKEN_FUNCTION:
    return parse_function_definition(cntxt, parent);
  case TOKEN_TYPE:
    return parse_type(cntxt, parent);
  case TOKEN_ENUM:
    return parse_enum(cntxt, parent);
  case TOKEN_RETURN:
    return parse_return_statement(cntxt, parent);
  case TOKEN_SWITCH:
    return parse_switch(cntxt, parent);
  case TOKEN_CASE:
    return parse_case(cntxt, parent);
  case TOKEN_WHILE:
    return parse_while_loop(cntxt, parent);
  case TOKEN_FOR:
    return parse_for_loop(cntxt, parent);
  case TOKEN_IF:
    return parse_if_statement(cntxt, parent);
  case TOKEN_ELSE:
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR, "else without if",
              get_current(cntxt)->start, get_current(cntxt)->start,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    consume(cntxt, TOKEN_ELSE);
    if (match(cntxt, TOKEN_IF)) {
      return parser_driver(cntxt, parent);
    }

    break;
  case TOKEN_CONTINUE:
    return parse_continue(cntxt, parent);
  case TOKEN_BREAK:
    return parse_break(cntxt, parent);
  case TOKEN_IDENT:
  case TOKEN_LITERAL_BINARY:
  case TOKEN_LITERAL_HEX:
  case TOKEN_LITERAL_OCTAL:
  case TOKEN_LITERAL_STRING:
  case TOKEN_LITERAL_NUMERIC:
  case TOKEN_LITERAL_CHARACTER:
  case TOKEN_LITERAL_FLOAT:
    return parse_expression_statement(cntxt, parent);
  default:
    break;
  }

  ASTNode *error = make_error_node(cntxt->alloc, cntxt, parent);
  increment(cntxt);
  diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
            "driver did not know what to do with this token",
            get_current(cntxt)->start, get_current(cntxt)->end - 1,
            LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
  return error;
}

ASTNode *parse_function_definition(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  ASTNode *node = make_typed_node(cntxt->alloc, Func, parent);
  node->as.func.name = NULL;
  node->as.func.func_block = NULL;
  node->as.func.param_list = NULL;
  node->start = get_current(cntxt)->start;
  consume(cntxt, TOKEN_FUNCTION);

  if (is_type(get_current(cntxt)->type)) {
    node->type.base = token_type_to_liminal(get_current(cntxt)->type);
    node->type.name =
        make_list_from_str_deep(cntxt->alloc, get_current(cntxt)->value);
    increment(cntxt);
  } else if (is_user_type(cntxt, get_current(cntxt)->value)) {
    node->type.base = TYPE_USER;
    node->type.name =
        make_list_from_str_deep(cntxt->alloc, get_current(cntxt)->value);
    consume(cntxt, TOKEN_IDENT);
  } else if (match(cntxt, TOKEN_IDENT)) {
    node->type.base = TYPE_UNRESOLVED;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "function definition is missing typespecifier",
              get_current(cntxt)->start, get_current(cntxt)->start,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
  } else {
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "function definition is missing typespecifier",
              get_current(cntxt)->start, get_current(cntxt)->start,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    decrement_depth(cntxt);
    return make_error_node(cntxt->alloc, cntxt, parent);
  }

  // handle pointers here mate
  while (consume(cntxt, TOKEN_ASTERISK)) {
    node->type.depth++;
  }

  if (expect(cntxt, TOKEN_IDENT, "expected identifier")) {
    node->as.func.name = get_previous(cntxt);
  }

  expect(cntxt, TOKEN_LPAREN, "expected '('");
  node->as.func.param_list = NULL;
  if (match(cntxt, TOKEN_IDENT) || is_type(get_current(cntxt)->type) ||
      is_user_type(cntxt, get_current(cntxt)->value)) {
    node->as.func.param_list = parse_parameter_list(cntxt, node);
  }

  expect(cntxt, TOKEN_RPAREN, "expected ')'");
  ASTNode *block = parse_compound_statement(cntxt, node);
  if (block) {
    node->as.func.func_block = block;
  } else {
    node->as.func.func_block = make_error_node(cntxt->alloc, cntxt, node);
  }

  if (get_previous(cntxt)) {
    node->end = get_previous(cntxt)->end;
  }

  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_global_declaration(ParserContext *cntxt, ASTNode *parent) {
  ASTNode *decs = parse_declaration_statement(cntxt, parent);
  List *decls = decs->as.decls.decls;
  for (size_t i = 0; i < decls->size; i++) {
    ASTNode *dec = get_item(decls, i);

    if (dec && dec->nodetype == Declaration) {
      set_flag(&dec->as.decl.flags, GLOBAL_FLAG);
      dec->as.decl.scope_level = 0;
    }
  }

  return decs;
}

List *parse_parameter_list(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  List *list = create_list(cntxt->alloc, 10);

  ASTNode *parameter = parse_parameter(cntxt, parent);
  if (parameter->nodetype == Error) {
    recover_parse(cntxt, LIMINAL_PARSER_PARAMETER_LIST_CONTEXT);
  }
  insert_item(cntxt->alloc, list, parameter);
  while (match(cntxt, TOKEN_COMMA) || is_type(get_current(cntxt)->type)) {
    expect(cntxt, TOKEN_COMMA, "expected ','");

    if (match(cntxt, TOKEN_COMMA)) {
      uint32_t pos = get_current(cntxt)->start;
      diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
                "parameter is missing", pos, pos, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      increment(cntxt);
      continue;
    }

    parameter = parse_parameter(cntxt, parent);
    if (parameter->nodetype == Error) {
      recover_parse(cntxt, LIMINAL_PARSER_PARAMETER_LIST_CONTEXT);
    }
    insert_item(cntxt->alloc, list, parameter);
  }

  decrement_depth(cntxt);
  return list;
}

// get this to handle arrays and matrixes
ASTNode *parse_parameter(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);

  ASTNode *node = make_typed_node(cntxt->alloc, Declaration, parent);
  node->as.decl.flags = 0;
  set_flag(&node->as.decl.flags, INLINE_INIT_FLAG | INITALIZED_FLAG);
  node->start = get_current(cntxt)->start;

  if (is_type(get_current(cntxt)->type)) {
    node->type.base = token_type_to_liminal(get_current(cntxt)->type);
    increment(cntxt);
  } else if (match(cntxt, TOKEN_IDENT)) {
    node->type.base = TYPE_UNRESOLVED;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "parameter is missing type_specifier", get_current(cntxt)->start,
              get_current(cntxt)->start, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  }

  while (consume(cntxt, TOKEN_ASTERISK)) {
    node->type.depth++;
  }

  if (!expect(cntxt, TOKEN_IDENT, "expected identifier")) {
    ASTNode *err = make_error_node(cntxt->alloc, cntxt, parent);
    err->start = node->start;
    err->type.base = node->type.base;
    node = err;
  } else {
    node->as.decl.name = get_previous(cntxt);
  }

  node->end = get_previous(cntxt)->end;
  decrement_depth(cntxt);
  return node;
}

// add prints for this
ASTNode *parse_type(ParserContext *cntxt, ASTNode *parent) {
  ASTNode *type = make_typed_node(cntxt->alloc, TypeCreation, parent);
  consume(cntxt, TOKEN_TYPE);
  type->start = get_current(cntxt)->start;

  if (expect(cntxt, TOKEN_IDENT, "expected identifier")) {
    type->as.tc.type_name = get_previous(cntxt);
    hashmap_set(cntxt->user_types, &get_previous(cntxt)->value);
  }

  if (!consume(cntxt, TOKEN_LBRACE)) {
    uint32_t pos = get_current(cntxt)->start;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "missing opening brace", pos, pos, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  }

  List *fields = create_list(cntxt->alloc, 4);
  while (!match_or_end(cntxt, TOKEN_RBRACE)) {
    ASTNode *field = parse_declaration_statement(cntxt, type);
    add_child(cntxt->alloc, fields, field);
  }

  if (!consume(cntxt, TOKEN_RBRACE)) {
    uint32_t pos = get_current(cntxt)->start;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "missing closing brace", pos, pos, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  }

  if (!consume(cntxt, TOKEN_SEMICOLON)) {
    uint32_t pos = get_current(cntxt)->start;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "missing semicolon", pos, pos, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  }

  type->as.tc.fields = fields;
  type->end = get_previous(cntxt)->end;
  return type;
}

ASTNode *parse_enum(ParserContext *cntxt, ASTNode *parent) {
  ASTNode *em = make_typed_node(cntxt->alloc, EnumCreation, parent);
  consume(cntxt, TOKEN_ENUM);
  em->start = get_current(cntxt)->start;

  if (expect(cntxt, TOKEN_IDENT, "expected identifier")) {
    em->as.ec.enum_name = get_previous(cntxt);
    hashmap_set(cntxt->user_types, &get_previous(cntxt)->value);
  }

  if (!consume(cntxt, TOKEN_LBRACE)) {
    uint32_t pos = get_current(cntxt)->start;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "missing opening brace", pos, pos, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  }

  List *fields = create_list(cntxt->alloc, 10);
  while (!match_or_end(cntxt, TOKEN_RBRACE)) {
    ASTNode *ev = parse_enum_value(cntxt, em);
    insert_item(cntxt->alloc, fields, ev);
    consume(cntxt, TOKEN_COMMA);
  }

  if (!consume(cntxt, TOKEN_RBRACE)) {
    uint32_t pos = get_current(cntxt)->start;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "missing closing brace", pos, pos, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  }

  if (!consume(cntxt, TOKEN_SEMICOLON)) {
    uint32_t pos = get_current(cntxt)->start;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "missing semicolon", pos, pos, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  }

  em->as.ec.enum_vals = fields;
  em->end = get_previous(cntxt)->end;
  return em;
}

ASTNode *parse_enum_value(ParserContext *cntxt, ASTNode *parent) {
  if (match(cntxt, TOKEN_COMMA)) {
    uint32_t pos = get_current(cntxt)->start;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "missing identifier", pos, pos, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
    return make_phantom_node(cntxt->alloc, cntxt, parent);
  } else if (!match(cntxt, TOKEN_IDENT)) {
    uint32_t pos = get_current(cntxt)->start;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "expected an identifier", pos, pos, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
    return make_error_node(cntxt->alloc, cntxt, parent);
  }

  ASTNode *emval = make_typed_node(cntxt->alloc, EnumValue, parent);
  emval->as.ev.val_str = get_current(cntxt);
  emval->start = emval->as.ev.val_str->start;
  emval->end = emval->as.ev.val_str->end;
  consume(cntxt, TOKEN_IDENT);
  return emval;
}

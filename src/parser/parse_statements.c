#include "./parse_statements.h"
#include "../analysis/semantic_utils.h"
#include "../diagnostics/print_output.h"
#include "./parse_expressions.h"
#include "./parser_util.h"
#include <stdint.h>
#include <stdio.h>

ASTNode *parse_compound_statement(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  if (reached_max_depth(cntxt)) {
    return make_error_node(cntxt->alloc, cntxt, parent);
  }

  ASTNode *node = make_typed_node(cntxt->alloc, Block, parent);
  node->start = get_current(cntxt)->start;
  List *children = create_list(cntxt->alloc, 10);
  if (consume(cntxt, TOKEN_SEMICOLON)) {
    decrement_depth(cntxt);
    return node;
  }

  expect(cntxt, TOKEN_LBRACE, "expected '{'");
  size_t prev_start = 0;

  while (!match_or_end(cntxt, TOKEN_RBRACE)) {
    if (!forward_progress(cntxt, prev_start, cntxt->handler->current)) {
      continue;
    }

    prev_start = cntxt->handler->current;
    ASTNode *child = parser_driver(cntxt, node);
    add_child(cntxt->alloc, children, child);
    if (child->nodetype == Error) {
      recover_parse(cntxt, LIMINAL_PARSER_BLOCK_CONTEXT);
    }
  }

  expect(cntxt, TOKEN_RBRACE, "expected '}'");
  node->as.block.statements = children;
  node->end = get_previous(cntxt)->end;
  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_statement(ParserContext *cntxt, ASTNode *parent) {
  if (match(cntxt, TOKEN_IF)) {
    return parse_if_statement(cntxt, parent);
  } else if (match(cntxt, TOKEN_ELSE)) {
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "need an if statement for an else to work",
              get_current(cntxt)->start, get_current(cntxt)->start,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    if (match_peek(cntxt, TOKEN_IF)) {
      consume(cntxt, TOKEN_ELSE);
      return parse_else_block(cntxt, parent);
    } else {
      return parse_else_block(cntxt, parent);
    }
  } else if (match(cntxt, TOKEN_RETURN)) {
    return parse_return_statement(cntxt, parent);
  } else if (match(cntxt, TOKEN_FOR)) {
    return parse_for_loop(cntxt, parent);
  } else if (match(cntxt, TOKEN_WHILE)) {
    return parse_while_loop(cntxt, parent);
  } else if (match(cntxt, TOKEN_SWITCH)) {
    return parse_switch(cntxt, parent);
  } else if (match(cntxt, TOKEN_CONTINUE)) {
    return parse_continue(cntxt, parent);
  } else if (match(cntxt, TOKEN_BREAK)) {
    return parse_break(cntxt, parent);
  } else if (is_type(get_current(cntxt)->type) ||
             is_user_type(cntxt, get_current(cntxt)->value)) {
    return parse_declaration_statement(cntxt, parent);
  } else if (!match(cntxt, TOKEN_EOF)) {
    return parse_expression_statement(cntxt, parent);
  }

  return make_error_node(cntxt->alloc, cntxt, parent);
}

ASTNode *parse_declaration_statement(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  List *decls = create_list(cntxt->alloc, 3);
  LiminalType general_type = make_unresolved_type();
  bool flag = true;

  if (is_type(get_current(cntxt)->type)) {
    general_type.base = token_type_to_liminal(get_current(cntxt)->type);
    general_type.depth = 0;
    increment(cntxt);
  } else if (is_user_type(cntxt, get_current(cntxt)->value)) {
    general_type.base = TYPE_USER;
    general_type.name =
        make_list_from_str_deep(cntxt->alloc, get_current(cntxt)->value);
    consume(cntxt, TOKEN_IDENT);
  } else {
    general_type.base = TYPE_INVALID;
    uint32_t pos = get_current(cntxt)->start;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "declaration is missing typespecifier", pos, pos,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
  }

  size_t prev_start = 0;
  // every while needs some forward progress make it a sperate function
  while (consume(cntxt, TOKEN_COMMA) || flag) {
    if (flag) {
      flag = false;
    }

    if (!forward_progress(cntxt, prev_start, cntxt->handler->current)) {
      continue;
    }

    prev_start = cntxt->handler->current;
    ASTNode *node = make_typed_node(cntxt->alloc, Declaration, parent);
    node->as.decl.flags = 0;
    node->type = general_type;
    while (consume(cntxt, TOKEN_ASTERISK)) {
      node->type.depth++;
    }

    if (consume(cntxt, TOKEN_IDENT)) {
      node->start = get_previous(cntxt)->start;
      node->end = get_previous(cntxt)->end;
      node->as.decl.name = get_previous(cntxt);
    } else {
      ASTNode *err_node = make_phantom_node(cntxt->alloc, cntxt, parent);
      recover_parse(cntxt, LIMINAL_PARSER_DECLARATION_CONTEXT);
      Token *prev = get_previous(cntxt);
      const char *msg = "declaration missing identifier";
      diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR, msg,
                prev->start, prev->end, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      insert_item(cntxt->alloc, decls, err_node);
      continue;
    }

    // change this to while
    while (match(cntxt, TOKEN_LBRACKET) || match(cntxt, TOKEN_RBRACKET)) {
      if (!node->type.dimensions) {
        node->type.dimensions = create_list(cntxt->alloc, 4);
      }

      if (expect(cntxt, TOKEN_LBRACKET, "expected '['")) {
        if (!match(cntxt, TOKEN_RBRACKET)) {
          insert_item(cntxt->alloc, node->type.dimensions,
                      parse_expression(cntxt, node));
        } else {
          insert_item(cntxt->alloc, node->type.dimensions, NULL);
        }

        expect(cntxt, TOKEN_RBRACKET, "expected ']'");
      } else {
        insert_item(cntxt->alloc, node->type.dimensions, NULL);
        consume(cntxt, TOKEN_RBRACKET);
      }
    }

    if (consume(cntxt, TOKEN_EQU)) {
      if (match(cntxt, TOKEN_COMMA) || match(cntxt, TOKEN_SEMICOLON)) {
        diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
                  "declaration missing expression", get_current(cntxt)->start,
                  get_current(cntxt)->start, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
        node->as.decl.init = NULL;
      } else {
        ASTNode *init = parse_expression(cntxt, node);
        node->as.decl.init = init;
        set_flag(&node->as.decl.flags,
                 INITALIZED_FLAG | INLINE_INIT_FLAG | CONSTANT_VALUE_FLAG);
      }
    }

    node->end = get_previous(cntxt)->end;
    insert_item(cntxt->alloc, decls, node);
  }

  expect(cntxt, TOKEN_SEMICOLON, "expected ';'");
  ASTNode *node = make_typed_node(cntxt->alloc, DeclarationList, NULL);
  node->as.decls.decls = decls;
  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_if_statement(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  if (reached_max_depth(cntxt)) {
    return make_error_node(cntxt->alloc, cntxt, parent);
  }

  ASTNode *node = make_typed_node(cntxt->alloc, If, parent);
  node->as.if_stmt.condition = NULL;
  node->as.if_stmt.block = NULL;
  node->as.if_stmt.else_part = NULL;
  node->start = get_current(cntxt)->start;
  consume(cntxt, TOKEN_IF);
  expect(cntxt, TOKEN_LPAREN, "expected '('");

  if (match(cntxt, TOKEN_RPAREN)) {
    node->as.if_stmt.condition = make_error_node(cntxt->alloc, cntxt, node);
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "if statement is missing expression", get_current(cntxt)->start,
              get_current(cntxt)->start, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  } else {
    node->as.if_stmt.condition = parse_expression(cntxt, node);
  }

  expect(cntxt, TOKEN_RPAREN, "expected ')'");

  if (consume(cntxt, TOKEN_SEMICOLON)) {
    node->as.if_stmt.block = zero_line_block(cntxt->alloc, node);
  } else if (!match(cntxt, TOKEN_LBRACE)) {
    ASTNode *block = one_line_block(cntxt, node);
    node->as.if_stmt.block = block;
  } else {
    node->as.if_stmt.block = parse_compound_statement(cntxt, node);
  }

  if (match(cntxt, TOKEN_ELSE)) {
    if (match_peek(cntxt, TOKEN_IF)) {
      consume(cntxt, TOKEN_ELSE);
      node->as.if_stmt.else_part = parse_if_statement(cntxt, node);
    } else {
      node->as.if_stmt.else_part = parse_else_block(cntxt, node);
    }
  }

  node->end = get_previous(cntxt)->end;
  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_else_block(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  if (reached_max_depth(cntxt)) {
    return make_error_node(cntxt->alloc, cntxt, parent);
  }

  ASTNode *node = make_typed_node(cntxt->alloc, ElseBlock, parent);
  node->start = get_current(cntxt)->start;
  consume(cntxt, TOKEN_ELSE);

  if (consume(cntxt, TOKEN_SEMICOLON)) {
    node->as.block.statements =
        zero_line_block(cntxt->alloc, node)->as.block.statements;
    decrement_depth(cntxt);
    return node;
  }

  if (!consume(cntxt, TOKEN_LBRACE)) {
    ASTNode *block = one_line_block(cntxt, node);
    node->as.block.statements = block->as.block.statements;
    decrement_depth(cntxt);
    return node;
  }

  List *stmts = create_list(cntxt->alloc, 10);
  while (!match_or_end(cntxt, TOKEN_RBRACE)) {
    ASTNode *child = parse_statement(cntxt, node);
    add_child(cntxt->alloc, stmts, child);
  }

  expect(cntxt, TOKEN_RBRACE, "expected '}'");
  node->end = get_previous(cntxt)->end;
  node->as.block.statements = stmts;
  decrement_depth(cntxt);
  return node;
}

// need to be better this is the most complex part of the parser
ASTNode *parse_for_loop(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  ASTNode *node = make_typed_node(cntxt->alloc, ForLoop, parent);
  node->start = get_current(cntxt)->start;
  node->as.for_loop.cond = NULL;
  node->as.for_loop.block = NULL;
  node->as.for_loop.inits = NULL;
  node->as.for_loop.iteration = NULL;
  consume(cntxt, TOKEN_FOR);
  expect(cntxt, TOKEN_LPAREN, "expected '('");

  if (is_type(get_current(cntxt)->type)) {
    ASTNode *decls = parse_declaration_statement(cntxt, node);
    node->as.for_loop.inits = decls->as.decls.decls;
  } else if (get_current(cntxt)->type != TOKEN_SEMICOLON) {
    ASTNode *l = parse_expression_statement(cntxt, node);
    node->as.for_loop.inits = l->as.expr_stmt.expr;
  }

  if (!match(cntxt, TOKEN_SEMICOLON)) {
    node->as.for_loop.cond = parse_expression(cntxt, node);
  } else {
    node->as.for_loop.cond = NULL;
  }

  expect(cntxt, TOKEN_SEMICOLON, "expected ';'");
  if (!match(cntxt, TOKEN_RPAREN)) {
    ASTNode *l = parse_for_iteration(cntxt, node);
    node->as.for_loop.iteration = l->as.expr_stmt.expr;

    for (size_t i = 0; i < l->as.expr_stmt.expr->size; i++) {
      ASTNode *expr = get_item(l->as.expr_stmt.expr, i);
    }
  } else {
    node->as.for_loop.iteration = NULL;
  }

  expect(cntxt, TOKEN_RPAREN, "expected ')'");
  node->as.for_loop.clause_end = get_previous(cntxt)->end;
  if (match(cntxt, TOKEN_LBRACE)) {
    node->as.for_loop.block = parse_compound_statement(cntxt, node);
  } else if (!consume(cntxt, TOKEN_SEMICOLON)) {
    ASTNode *block = one_line_block(cntxt, node);
    node->as.for_loop.block = block;
  } else {
    node->as.for_loop.block = zero_line_block(cntxt->alloc, node);
  }

  decrement_depth(cntxt);
  return node;
}

// this need work not working at all
ASTNode *parse_for_iteration(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  ASTNode *node = make_typed_node(cntxt->alloc, ExprStmt, parent);
  node->as.expr_stmt.expr = create_list(cntxt->alloc, 4);
  node->start = get_current(cntxt)->start;

  ASTNode *expr = parse_expression(cntxt, node);
  insert_item(cntxt->alloc, node->as.expr_stmt.expr, expr);

  while (consume(cntxt, TOKEN_COMMA)) {
    if (match(cntxt, TOKEN_EOF)) {
      break;
    }

    if (match(cntxt, TOKEN_RPAREN) || match(cntxt, TOKEN_COMMA)) {
      diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
                "need an expression after a comma", get_current(cntxt)->start,
                get_current(cntxt)->start, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      continue;
    }

    expr = parse_expression(cntxt, node);
    insert_item(cntxt->alloc, node->as.expr_stmt.expr, expr);
  }

  if (!match(cntxt, TOKEN_RPAREN)) {
    recover_parse(cntxt, LIMINAL_FOR_LOOP_ITERATION_CONTEXT);
  }

  node->end = get_previous(cntxt)->end;
  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_while_loop(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  if (reached_max_depth(cntxt)) {
    return make_error_node(cntxt->alloc, cntxt, parent);
  }

  ASTNode *node = make_typed_node(cntxt->alloc, WhileLoop, parent);
  node->as.while_loop.cond = NULL;
  node->as.while_loop.block = NULL;
  node->start = get_current(cntxt)->start;
  consume(cntxt, TOKEN_WHILE);
  expect(cntxt, TOKEN_LPAREN, "expected '('");

  if (match(cntxt, TOKEN_RPAREN)) {
    node->as.if_stmt.condition = make_error_node(cntxt->alloc, cntxt, node);
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "while loop is missing expression", get_previous(cntxt)->start,
              get_previous(cntxt)->start, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  } else {
    node->as.if_stmt.condition = parse_expression(cntxt, node);
  }

  expect(cntxt, TOKEN_RPAREN, "expected ')'");
  node->as.while_loop.cond_end = get_previous(cntxt)->end;
  if (consume(cntxt, TOKEN_SEMICOLON)) {
    node->as.while_loop.block = zero_line_block(cntxt->alloc, node);
  } else if (!match(cntxt, TOKEN_LBRACE)) {
    node->as.while_loop.block = one_line_block(cntxt, node);
  } else {
    node->as.while_loop.block = parse_compound_statement(cntxt, node);
  }

  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_switch(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  consume(cntxt, TOKEN_SWITCH);

  ASTNode *node = make_typed_node(cntxt->alloc, Switch, parent);
  node->as.switch_stmt.cases = create_list(cntxt->alloc, 10);
  node->start = get_current(cntxt)->start;
  expect(cntxt, TOKEN_LPAREN, "expected '('");

  if (match(cntxt, TOKEN_RPAREN)) {
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "switch is missing condition variable", get_current(cntxt)->start,
              get_current(cntxt)->start, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  } else {
    node->as.switch_stmt.cond = parse_expression(cntxt, node);
  }

  expect(cntxt, TOKEN_RPAREN, "expected ')'");
  expect(cntxt, TOKEN_LBRACE, "expected '{'");

  while (match(cntxt, TOKEN_CASE)) {
    ASTNode *indiv_case = parse_case(cntxt, node);
    insert_item(cntxt->alloc, node->as.switch_stmt.cases, indiv_case);
  }

  node->as.switch_stmt.dft = NULL;
  while (match(cntxt, TOKEN_DEFAULT)) {
    if (node->as.switch_stmt.dft != NULL) {
      diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
                "multiple defaults in switch", get_current(cntxt)->start,
                get_current(cntxt)->start, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      recover_parse(cntxt, LIMINAL_PARSER_BLOCK_CONTEXT);
    }

    ASTNode *dft = make_typed_node(cntxt->alloc, Block, node);
    dft->as.block.statements = create_list(cntxt->alloc, 10);
    while (!match_or_end(cntxt, TOKEN_DEFAULT) && !match(cntxt, TOKEN_RBRACE)) {
      ASTNode *stmt = parse_statement(cntxt, dft);
      insert_item(cntxt->alloc, dft->as.block.statements, stmt);
    }

    if (!node->as.switch_stmt.dft) {
      node->as.switch_stmt.dft = dft;
    }
  }

  expect(cntxt, TOKEN_RBRACE, "expected '}'");
  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_case(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  ASTNode *node = make_typed_node(cntxt->alloc, Case, parent);
  consume(cntxt, TOKEN_CASE);

  if (match(cntxt, TOKEN_COLON)) {
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "case is missing condition", get_current(cntxt)->start,
              get_current(cntxt)->start, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  } else {
    node->as.case_stmt.cond = parse_expression(cntxt, node);
  }

  expect(cntxt, TOKEN_COLON, "expected ':'");
  node->as.case_stmt.block = make_typed_node(cntxt->alloc, Block, node);
  ASTNode *block = node->as.case_stmt.block;
  block->as.block.statements = create_list(cntxt->alloc, 10);

  while (!match_or_end(cntxt, TOKEN_DEFAULT) && !match(cntxt, TOKEN_CASE) &&
         !match(cntxt, TOKEN_RBRACE)) {
    ASTNode *stmt = parse_statement(cntxt, block);
    insert_item(cntxt->alloc, block->as.block.statements, stmt);
  }

  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_return_statement(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  ASTNode *node = make_typed_node(cntxt->alloc, Return, parent);
  node->as.ret.return_val = NULL;
  node->start = get_current(cntxt)->start;
  consume(cntxt, TOKEN_RETURN);

  if (!match(cntxt, TOKEN_SEMICOLON)) {
    ASTNode *ret_val = parse_expression(cntxt, node);
    node->as.ret.return_val = ret_val;
  }

  expect(cntxt, TOKEN_SEMICOLON, "expected ';'");
  node->end = get_previous(cntxt)->end;
  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_expression_statement(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  ASTNode *node = make_typed_node(cntxt->alloc, ExprStmt, parent);
  node->as.expr_stmt.expr = create_list(cntxt->alloc, 4);
  node->start = get_current(cntxt)->start;

  ASTNode *expr = parse_expression(cntxt, node);
  insert_item(cntxt->alloc, node->as.expr_stmt.expr, expr);

  while (!match_or_end(cntxt, TOKEN_SEMICOLON)) {
    expect(cntxt, TOKEN_COMMA, "expected ','");
    expr = parse_expression(cntxt, node);
    insert_item(cntxt->alloc, node->as.expr_stmt.expr, expr);
  }

  expect(cntxt, TOKEN_SEMICOLON, "expected ';'");
  node->end = get_previous(cntxt)->end;
  decrement_depth(cntxt);
  return node;
}

// these two are the same function
ASTNode *parse_continue(ParserContext *cntxt, ASTNode *parent) {
  ASTNode *node = make_typed_node(cntxt->alloc, Continue, parent);
  node->start = get_current(cntxt)->start;
  consume(cntxt, TOKEN_CONTINUE);
  expect(cntxt, TOKEN_SEMICOLON, "expected ';'");
  node->end = get_previous(cntxt)->end;
  return node;
}

ASTNode *parse_break(ParserContext *cntxt, ASTNode *parent) {
  ASTNode *node = make_typed_node(cntxt->alloc, Break, parent);
  node->start = get_current(cntxt)->start;
  consume(cntxt, TOKEN_BREAK);
  expect(cntxt, TOKEN_SEMICOLON, "expected ';'");
  node->end = get_previous(cntxt)->end;
  return node;
}

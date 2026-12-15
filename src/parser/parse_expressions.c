#include "./parse_expressions.h"
#include "../analysis/semantic_utils.h"
#include "../diagnostics/print_output.h"
#include "./parser_util.h"
#include <stdint.h>
#include <stdio.h>

ASTNode *parse_expression(ParserContext *cntxt, ASTNode *parent) {
  return pratt_parse(cntxt, 0, parent);
}

ASTNode *pratt_parse(ParserContext *cntxt, size_t min_power, ASTNode *parent) {
  increment_depth(cntxt);
  uint32_t start = 0;
  start = get_current(cntxt)->start;

  ASTNode *left = parse_primary(cntxt, parent);
  if (left->nodetype == Error) {
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "pratt parse could not parse left side", start, start,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    decrement_depth(cntxt);
    return make_error_node(cntxt->alloc, cntxt, parent);
  }

  size_t prev = cntxt->handler->current - 1;
  while (!match_or_end(cntxt, TOKEN_SEMICOLON) && !match(cntxt, TOKEN_RBRACE) &&
         !match(cntxt, TOKEN_RPAREN) && !match(cntxt, TOKEN_COMMA)) {
    if (!forward_progress(cntxt, prev, cntxt->handler->current)) {
      continue;
    }

    prev = cntxt->handler->current;

    Token *operator = get_current(cntxt);
    if (is_postfix_op(operator->type)) {
      ASTNode *nw = make_typed_node(cntxt->alloc, Unary, parent);
      left->parent = nw;
      nw->as.unary.op = get_current(cntxt);
      nw->as.unary.order = true;
      nw->as.unary.operand = left;
      left = nw;
      increment(cntxt);
      continue;
    }

    size_t binding_power = get_binding_power(operator);
    if (binding_power <= min_power) {
      break;
    }

    ASTNode *newNode = make_typed_node(cntxt->alloc, Binary, parent);
    newNode->as.binary.op = operator;
    newNode->as.binary.left = left;
    left->parent = newNode;
    increment(cntxt);
    bool is_assign = is_assign_op(operator->type);

    ASTNode *right = pratt_parse(cntxt, binding_power - is_assign, newNode);
    if (right == NULL) {
      uint32_t pos = get_current(cntxt)->start;
      diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
                "could not parse right side of expression", pos, pos,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
      right = make_error_node(cntxt->alloc, cntxt, newNode);
    }

    newNode->as.binary.right = right;
    left = newNode;
  }

  left->start = start;
  if (get_previous(cntxt)) {
    left->end = get_previous(cntxt)->end;
  }

  decrement_depth(cntxt);
  return left;
}

ASTNode *parse_primary(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  if (reached_max_depth(cntxt)) {
    return make_error_node(cntxt->alloc, cntxt, parent);
  }

  if (consume(cntxt, TOKEN_LPAREN)) {
    ASTNode *node = pratt_parse(cntxt, 0, parent);
    if (node->nodetype == Error) {
      decrement_depth(cntxt);
      return node;
    }

    node->parent = parent;
    expect(cntxt, TOKEN_RPAREN, "expected '('");
    decrement_depth(cntxt);
    return node;
  } else if (is_unary_op(get_current(cntxt)->type)) {
    Token *op = get_current(cntxt);
    increment(cntxt);
    ASTNode *node = make_typed_node(cntxt->alloc, Unary, parent);
    node->start = get_current(cntxt)->start;

    node->as.unary.order = false;
    node->as.unary.op = op;
    node->as.unary.operand = pratt_parse(cntxt, 110, node);
    node->end = node->as.unary.operand->end;
    decrement_depth(cntxt);
    return node;
  } else if (match(cntxt, TOKEN_IDENT)) {
    if (match_peek(cntxt, TOKEN_LPAREN)) {
      decrement_depth(cntxt);
      return parse_function_call(cntxt, parent);
    }

    decrement_depth(cntxt);
    return parse_reference(cntxt, parent);
  } else if (match(cntxt, TOKEN_LBRACKET)) {
    decrement_depth(cntxt);
    return parse_array_literal(cntxt, parent);
  } else if (match(cntxt, TOKEN_LBRACE)) {
    decrement_depth(cntxt);
    return parse_instance(cntxt, parent);
  }

  decrement_depth(cntxt);
  return parse_literal(cntxt, parent);
}

ASTNode *parse_function_call(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  if (reached_max_depth(cntxt)) {
    return make_error_node(cntxt->alloc, cntxt, parent);
  }

  ASTNode *node = make_typed_node(cntxt->alloc, FunctionCall, parent);
  node->as.func_call.func_name = NULL;
  node->as.func_call.func_name = get_current(cntxt);
  node->start = get_current(cntxt)->start;
  increment(cntxt);
  expect(cntxt, TOKEN_LPAREN, "expected '('");

  List *arguments = create_list(cntxt->alloc, 10);
  consume(cntxt, TOKEN_COMMA);
  size_t prev = cntxt->handler->current - 1;
  while (!match_or_end(cntxt, TOKEN_RPAREN)) {
    if (!forward_progress(cntxt, prev, cntxt->handler->current)) {
      continue;
    }

    prev = cntxt->handler->current;
    if (match(cntxt, TOKEN_COMMA)) {
      ASTNode *phantom = make_phantom_node(cntxt->alloc, cntxt, node);
      insert_item(cntxt->alloc, arguments, phantom);
      diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
                "function call is missing an expression", phantom->start,
                phantom->start, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      continue;
    }

    ASTNode *argument = parse_expression(cntxt, node);

    insert_item(cntxt->alloc, arguments, argument);
    if (!consume(cntxt, TOKEN_COMMA)) {
      break;
    }
  }

  node->as.func_call.arguments = arguments;
  expect(cntxt, TOKEN_RPAREN, "expected ')'");
  node->end = get_previous(cntxt)->end;
  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_literal(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  ASTNode *node = make_typed_node(cntxt->alloc, Literal, parent);
  node->as.lit.literal = get_current(cntxt);
  node->start = get_current(cntxt)->start;
  node->end = get_current(cntxt)->end;
  increment(cntxt);
  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_array_literal(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  ASTNode *node = make_typed_node(cntxt->alloc, ArrayLiteral, parent);
  node->start = get_current(cntxt)->start;
  List *elements = create_list(cntxt->alloc, 10);
  size_t prev = cntxt->handler->current - 1;
  consume(cntxt, TOKEN_LBRACKET);

  while (!match_or_end(cntxt, TOKEN_RBRACKET)) {
    if (!forward_progress(cntxt, prev, cntxt->handler->current)) {
      continue;
    }

    prev = cntxt->handler->current;
    if (consume(cntxt, TOKEN_COMMA)) {
      ASTNode *phantom = make_phantom_node(cntxt->alloc, cntxt, node);
      insert_item(cntxt->alloc, elements, phantom);
      diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
                "array literal is missing an expression", phantom->start,
                phantom->start, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      continue;
    }

    ASTNode *child = parse_expression(cntxt, node);
    insert_item(cntxt->alloc, elements, child);

    if (!consume(cntxt, TOKEN_COMMA)) {
      break;
    }
  }

  expect(cntxt, TOKEN_RBRACKET, "expected ']'");
  node->as.arr_lit.elements = elements;
  node->end = get_previous(cntxt)->end;
  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_reference(ParserContext *cntxt, ASTNode *parent) {
  increment_depth(cntxt);
  ASTNode *node = make_typed_node(cntxt->alloc, Reference, parent);
  node->as.ref.name = get_current(cntxt);
  node->start = get_current(cntxt)->start;
  node->end = get_current(cntxt)->end;

  consume(cntxt, TOKEN_IDENT);
  decrement_depth(cntxt);
  return node;
}

ASTNode *parse_instance(ParserContext *cntxt, ASTNode *parent) {
  consume(cntxt, TOKEN_LBRACE);
  ASTNode *node = make_typed_node(cntxt->alloc, Instance, parent);
  List *fields = create_list(cntxt->alloc, 8);

  while (!match_or_end(cntxt, TOKEN_RBRACE)) {
    ASTNode *field;
    if (consume(cntxt, TOKEN_PERIOD)) {
      field = make_typed_node(cntxt->alloc, InstanceField, node);
      field->as.inst_field.field_name = get_current(cntxt);
      expect(cntxt, TOKEN_IDENT, "expected identifier");
      expect(cntxt, TOKEN_EQU, "expected '='");
      field->as.inst_field.val = parse_expression(cntxt, field);
    } else if (match(cntxt, TOKEN_COMMA)) {
      field = make_error_node(cntxt->alloc, cntxt, node);
    } else {
      field = make_typed_node(cntxt->alloc, InstanceField, node);
      field->as.inst_field.val = parse_expression(cntxt, field);
    }

    insert_item(cntxt->alloc, fields, field);
    consume(cntxt, TOKEN_COMMA);
  }

  return node;
}

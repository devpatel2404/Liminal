#include "./inference_expressions.h"
#include "../../diagnostics/diagnostic_helper.h"
#include "../../diagnostics/print_output.h"
#include "../../include/floats.h"
#include "../../include/limits.h"
#include "../../parser/parser_util.h"
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>

void inference_expression(Analyze *analyzer, ASTNode *node) {
  if (!node) {
    return;
  }

  if (node->nodetype == Reference) {
    return inference_reference(analyzer, node);
  } else if (node->nodetype == Binary) {
    return inference_binary_expression(analyzer, node);
  } else if (node->nodetype == Unary) {
    return inference_unary_expression(analyzer, node);
  } else if (node->nodetype == FunctionCall) {
    return inference_function_call(analyzer, node);
  } else if (node->nodetype == ArrayLiteral) {
    return inference_array_literal(analyzer, node);
  } else if (node->nodetype == Literal) {
    return inference_literal(analyzer, node);
  }
}

void inference_binary_expression(Analyze *analyzer, ASTNode *node) {
  if (node->type.base == TYPE_INVALID) {
    return;
  }

  ASTNode *left = node->as.binary.left;
  ASTNode *right = node->as.binary.right;
  inference_expression(analyzer, left);
  inference_expression(analyzer, right);

  if (is_assign_op(node->as.binary.op->type) && left->nodetype == Reference) {
    node->type = left->type;
    if (left->as.ref.dec_node) {
      clear_flag(&left->as.ref.dec_node->as.decl.flags, CONSTANT_VALUE_FLAG);
    }
  } else if (is_comparison_op(node->as.binary.op->type)) {
    node->type = (LiminalType){.base = TYPE_BOOLEAN, 0, NULL, NULL, NULL};
  } else if (node->as.binary.op->type == TOKEN_PERIOD ||
             node->as.binary.op->type == TOKEN_LEFT_ARROW) {
    Field *field = find_field(left->type.resolved_type->field_map,
                              &(Field){.name = right->as.ref.name->value});
    node->type = field->type;
  } else {
    node->type = resolve_promotion_type(analyzer->alloc, analyzer->diagnostic,
                                        left->type, right->type);
  }
}

void inference_unary_expression(Analyze *analyzer, ASTNode *node) {
  ASTNode *child = node->as.unary.operand;
  TokenType op = node->as.unary.op->type;
  inference_expression(analyzer, child);
  node->type = child->type;

  if (op == TOKEN_AND) {
    if (node->type.depth == UINT_8_MAX) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "max pointer depth is 256 %addnewmsgfunc", node->start,
                node->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
    } else {
      node->type.depth++;
    }
  } else if (op == TOKEN_ASTERISK) {
    if (node->type.depth == 0) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "cannot dereference type %addnewmsgfunc", node->start,
                node->start, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
    } else {
      node->type.depth--;
    }
  }
}

void inference_function_call(Analyze *analyzer, ASTNode *node) {
  List *arguments = node->as.func_call.arguments;
  for (size_t i = 0; i < arguments->size; i++) {
    ASTNode *argument = get_item(arguments, i);
    inference_expression(analyzer, argument);
  }

  if (node->as.func_call.func_ref) {
    node->type = node->as.func_call.func_ref->type;
  }
}

void inference_reference(Analyze *analyzer, ASTNode *node) {
  if (node->type.resolved_type) {
    return;
  } else if (node->as.ref.dec_node) {
    node->type = node->as.ref.dec_node->type;
  } else {
    node->type.base = TYPE_INVALID;
  }
}

void inference_literal(Analyze *analyzer, ASTNode *node) {
  ASTNode *dup = make_typed_node(analyzer->alloc, Literal, node->parent);
  dup->start = node->start;
  dup->end = node->end;
  dup->as.lit.literal = node->as.lit.literal;
  node->nodetype = ConstantValue;
  Token *tok = node->as.lit.literal;

  if (tok->type == TOKEN_LITERAL_STRING) {
    node->type.base = TYPE_STRING;
    return;
  }

  if (tok->type == TOKEN_TRUE || tok->type == TOKEN_FALSE) {
    node->as.constant.val = (tok->type == TOKEN_TRUE);
    return;
  }

  if (tok->type == TOKEN_LITERAL_FLOAT) {
    // try 32 first ? then 64 or keep 64
    fp64 val = str_to_fp64(tok->value);
    node->type.base = TYPE_FP64;
    node->as.constant.val = val;
    return;
  }

  if (tok->type == TOKEN_LITERAL_CHARACTER) {
    uint32_t val;
    // check this
    if (!valid_character(tok, &val)) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "not a valid utf-8 character", tok->start, tok->end - 1,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
      return;
    }

    node->as.constant.val = val;
    node->type.base = TYPE_CHARACTER;
    return;
  }

  bool overflow = false;
  uint64_t val = 0;
  char *str = tok->value;
  uint32_t str_size = (uint32_t)strlen(str);

  if (tok->type == TOKEN_LITERAL_BINARY) {
    uint64_t t = 1;
    for (uint32_t i = str_size - 1; i > 1; i--) {
      if (str[i] < '0' || str[i] > '1') {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "invalid value for decimal integer", tok->start + i,
                  tok->start + i, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
        break;
      }

      if (val > (ULONG_MAX / t) && str[i] > '0') {
        overflow = true;
        break;
      }

      val += (uint64_t)(str[i] - '0') * t;
      t *= 2;
    }

  } else if (tok->type == TOKEN_LITERAL_OCTAL) {
    uint64_t t = 1;
    for (uint32_t i = str_size - 1; i > 1; i--) {
      if (str[i] < '0' || str[i] > '7') {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "invalid value for decimal integer", tok->start + i,
                  tok->start + i, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
        break;
      }

      if (val > (ULONG_MAX / t) && str[i] > '0') {
        overflow = true;
        break;
      }

      val += (uint64_t)(str[i] - '0') * t;
      t *= 8;
    }
  } else if (tok->type == TOKEN_LITERAL_NUMERIC) {
    for (uint32_t i = 0; i < str_size; i++) {
      if (str[i] < '0' || str[i] > '9') {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "invalid value for decimal integer", tok->start + i,
                  tok->start + i, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
        break;
      }

      if (val > ULONG_MAX / 10) {
        overflow = true;
        break;
      }

      val *= 10;
      val += (uint64_t)(str[i] - '0');
    }
  } else if (tok->type == TOKEN_LITERAL_HEX) {
    uint64_t t = 1;
    for (uint32_t i = str_size - 1; i > 1; i--) {
      if (!valid_for_hex(str[i])) {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "invalid value for hex integer", tok->start + i,
                  tok->start + i, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
        break;
      }

      if (val > (ULONG_MAX / t) && str[i] > '0') {
        overflow = true;
        break;
      }

      uint32_t hex_val = get_hex_val(str[i]);

      val += (uint64_t)(hex_val)*t;
      t *= 16;
    }
  }

  if (overflow) {
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
              "a value this large cannot be represented", node->start,
              node->end - 1, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
    node->type.base = TYPE_INVALID;
    return;
  } else if (val <= INT_MAX) {
    node->type.base = TYPE_INT32;
  } else if (val <= LLONG_MAX) {
    node->type.base = TYPE_INT64;
  } else {
    node->type.base = TYPE_UINT64;
  }

  node->as.constant.val = val;
}

void inference_array_literal(Analyze *analyzer, ASTNode *node) {
  List *elems = node->as.arr_lit.elements;
  if (!elems || elems->size == 0) {
    node->type.base = TYPE_UNRESOLVED;
    return;
  }

  LiminalType type = make_unresolved_type();
  for (size_t i = 0; i < elems->size; i++) {
    ASTNode *element = get_item(elems, i);
    inference_expression(analyzer, element);

    if (type.base == TYPE_INVALID) {
      continue;
    }

    if (element->type.base == TYPE_INVALID) {
      type.base = TYPE_INVALID;
      continue;
    }

    if (type.base == TYPE_UNRESOLVED) {
      type = element->type;
      continue;
    }

    if (!check_assignment(analyzer, type, element->type)) {
      char *msg = make_mismatch_msg(
          analyzer->alloc, make_type_string(analyzer->alloc, type),
          make_type_string(analyzer->alloc, element->type));
      // improve message
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR, msg,
                element->start, element->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      type.base = TYPE_INVALID;
      continue;
    }

    int val = compare_liminal_types(analyzer->alloc, analyzer->diagnostic, type,
                                    element->type);
    if (val == 0 || val == 1) {
      continue;
    }

    type = element->type;
  }

  ASTNode *size = make_typed_node(analyzer->alloc, ConstantValue, node);
  size->type = (LiminalType){.base = TYPE_INT32,
                             .dimensions = 0,
                             .depth = 0,
                             .name = NULL,
                             .resolved_type = NULL};
  size->as.constant.val = elems->size;
  if (!node->type.dimensions) {
    create_list(analyzer->alloc, 1);
  }

  insert_item(analyzer->alloc, node->type.dimensions, size);
  node->type = type;
}

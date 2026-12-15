#include "./resolve_expressions.h"
#include "../../parser/parser_util.h"
#include <complex.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

void resolve_expression(Analyze *analyzer, ASTNode *node) {
  if (!node || node->nodetype == Error) {
    return;
  }

  if (node->nodetype == Binary) {
    resolve_binary_expression(analyzer, node);
  } else if (node->nodetype == Unary) {
    resolve_unary_expression(analyzer, node);
  } else if (node->nodetype == FunctionCall) {
    resolve_function_call(analyzer, node);
  } else if (node->nodetype == Reference) {
    resolve_reference(analyzer, node);
  } else if (node->nodetype == ArrayLiteral) {
    resolve_array_literal(analyzer, node);
  } else if (node->nodetype == Literal) {
    return;
  } else {
    return;
  }
}

void resolve_binary_expression(Analyze *analyzer, ASTNode *node) {
  ASTNode *left = node->as.binary.left;
  ASTNode *right = node->as.binary.right;

  if (node->as.binary.op->type == TOKEN_EQU && left->nodetype == Reference) {
    ASTNode *dec = lookup_symbol(analyzer, left, SCOPE_ALL);
    if (!dec) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "Using undeclared identifier", left->start, left->end - 1,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);

      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "trying to assign value to undeclared identifier", right->start,
                right->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
      return;
    }

    if (has_flag(&dec->as.decl.flags, CONSTANT_MODIFIER_FLAG)) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "can only assign a constant at declaration", node->start,
                node->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      return;
    }

    left->as.ref.dec_node = dec;
    resolve_expression(analyzer, right);
    if (right->nodetype != Error) {
      set_flag(&dec->as.decl.flags, INITALIZED_FLAG);
    }

    return;
  }

  resolve_expression(analyzer, left);
  if (node->as.binary.op->type == TOKEN_PERIOD ||
      node->as.binary.op->type == TOKEN_LEFT_ARROW) {
    if (left->nodetype != Reference) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "left-hand side of accessor needs to be an identifier",
                left->start, left->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
    }

    if (left->type.depth > 0 && node->as.binary.op->type == TOKEN_PERIOD) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "correct accessor for pointers is -> not .", node->start,
                node->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
    }

    if (left->type.depth == 0 && node->as.binary.op->type == TOKEN_LEFT_ARROW) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "correct accessor for non-pointers is . not ->", node->start,
                node->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
    }

    if (left->type.base != TYPE_USER) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "can only use an accessor on user defined type", node->start,
                node->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
    } else if (node->type.base != TYPE_INVALID) {
      if (right->nodetype != Reference) {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "right-hand side of accessor needs to be an identifier",
                  right->start, right->end - 1, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
        node->type.base = TYPE_INVALID;
      } else if (!find_field(left->type.resolved_type->field_map,
                             &(Field){.name = right->as.ref.name->value})) {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "cannot resolve member for type %addnewmsgfunc", right->start,
                  right->end - 1, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
        node->type.base = TYPE_INVALID;
      }
    }

    return;
  }

  resolve_expression(analyzer, right);

  if (is_assign_op(node->as.binary.op->type)) {
    if (left->nodetype == Reference && left->as.ref.dec_node) {
      clear_flag(&left->as.ref.dec_node->as.decl.flags, CONSTANT_VALUE_FLAG);
    }
  }
}

void resolve_unary_expression(Analyze *analyzer, ASTNode *node) {
  ASTNode *child = node->as.unary.operand;
  if (!child || child->nodetype == Error) {
    return;
  }

  resolve_expression(analyzer, child);

  Token *un_op = node->as.unary.op;
  if (un_op && is_assign_op(un_op->type)) {
    if (child->nodetype == Reference && child->as.ref.dec_node) {
      ASTNode *dec = child->as.ref.dec_node;
      clear_flag(&dec->as.decl.flags, CONSTANT_VALUE_FLAG);

      if (has_flag(&dec->as.decl.flags, CONSTANT_MODIFIER_FLAG)) {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "cannot change the value of a constant", node->start,
                  node->end - 1, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
        return;
      }
    }
  }
}

void resolve_function_call(Analyze *analyzer, ASTNode *node) {
  ASTNode *func = lookup_symbol(analyzer, node, SCOPE_GLOBAL);
  if (!func) {
    Token *t = node->as.func_call.func_name;
    uint32_t start = (t) ? t->start : 0;
    uint32_t end = (t) ? t->end : 0;
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
              "a function with this identifier does not exist", start, end - 1,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    node->as.func_call.func_ref = NULL;
    return;
  }

  node->as.func_call.func_ref = func;
  List *arguments = node->as.func_call.arguments;
  for (size_t i = 0; i < arguments->size; i++) {
    ASTNode *argument = get_item(arguments, i);
    resolve_expression(analyzer, argument);
  }

  return;
}

void resolve_array_literal(Analyze *analyzer, ASTNode *node) {
  List *expr = node->as.arr_lit.elements;
  for (size_t i = 0; i < expr->size; i++) {
    ASTNode *argument = get_item(expr, i);
    resolve_expression(analyzer, argument);
  }
}

void resolve_reference(Analyze *analyzer, ASTNode *node) {
  ASTNode *dec = lookup_symbol(analyzer, node, SCOPE_ALL);
  bool is_e = is_enum(analyzer, node);
  if (!dec && !is_e) {
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
              "Using undeclared identifier", node->start, node->end - 1,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    return;
  }

  if (is_e && !dec) {
    UserType *type =
        find_type(analyzer, &(UserType){.name = node->as.ref.name->value});
    node->type.resolved_type = type;
    node->type.base = TYPE_USER;
    return;
  }

  if (!has_flag(&dec->as.decl.flags, INITALIZED_FLAG)) {
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_WARNING,
              "Using unitialized variable", node->start, node->end - 1,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
  }

  set_flag(&dec->as.decl.flags, USED_FLAG);
  node->as.ref.dec_node = dec;
  dec->type = dec->type;
}

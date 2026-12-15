#include "./cast_expressions.h"
#include "../../diagnostics/print_output.h"
#include "../../parser/parser_util.h"
#include <stddef.h>
#include <stdio.h>

void cast_expression(Analyze *analyzer, ASTNode *node) {
  if (node->nodetype == Binary) {
    return cast_binary_expression(analyzer, node);
  } else if (node->nodetype == Unary) {
    return cast_unary_expression(analyzer, node);
  } else if (node->nodetype == FunctionCall) {
    return cast_function_call(analyzer, node);
  } else if (node->nodetype == ArrayLiteral) {
    return cast_array_literal(analyzer, node);
  }
}

void cast_binary_expression(Analyze *analyzer, ASTNode *node) {
  if (node->type.base == TYPE_INVALID) {
    return;
  }

  ASTNode *left = node->as.binary.left;
  ASTNode *right = node->as.binary.right;

  if (left->type.base == TYPE_INVALID || right->type.base == TYPE_INVALID) {
    return;
  }

  cast_expression(analyzer, left);
  cast_expression(analyzer, right);

  if (compare_liminal_types(analyzer->alloc, analyzer->diagnostic, node->type,
                            left->type) != 0) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type = node->type;
    cast->as.cast.expr = left;
    cast->as.cast.is_explicit = false;
    node->as.binary.left = cast;
  }

  if (compare_liminal_types(analyzer->alloc, analyzer->diagnostic, node->type,
                            right->type) != 0) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type = node->type;
    cast->as.cast.expr = right;
    cast->as.cast.is_explicit = false;
    node->as.binary.right = cast;
  }
}

void cast_unary_expression(Analyze *analyzer, ASTNode *node) {
  if (node->type.base == TYPE_INVALID) {
    return;
  }

  // current thoughts are that there is nothing really needed here

  ASTNode *child = node->as.unary.operand;
  if (child->type.base == TYPE_INVALID) {
    node->type.base = TYPE_INVALID;
    return;
  }
}

void cast_function_call(Analyze *analyzer, ASTNode *node) {
  List *arguments = node->as.func_call.arguments;
  if (!arguments) {
    return;
  }

  ASTNode *func_node = node->as.func_call.func_ref;
  if (!func_node) {
    return;
  }

  List *parameters = func_node->as.func.param_list;
  if (!parameters) { // no parameters
    return;
  }

  for (size_t i = 0; i < arguments->size; i++) {
    ASTNode *arg = get_item(arguments, i);
    ASTNode *param = get_item(parameters, i);

    if (compare_liminal_types(analyzer->alloc, analyzer->diagnostic, arg->type,
                              param->type) != 0) {
      ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
      cast->type = param->type;
      cast->as.cast.is_explicit = false;
      cast->as.cast.expr = arg;
      replace_item(arguments, i, cast);
      continue;
    }
  }
}

void cast_array_literal(Analyze *analyzer, ASTNode *node) {
  List *elements = node->as.arr_lit.elements;
  for (size_t i = 0; i < elements->size; i++) {
    ASTNode *child = get_item(elements, i);

    if (child->type.base != node->type.base) {
      // think about more casts ex matrix and a row
      ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
      cast->type = node->type;
      cast->as.cast.is_explicit = false;
      cast->as.cast.expr = child;
      replace_item(elements, i, cast);
    }
  }
}

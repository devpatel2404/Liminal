#include "./check_expressions.h"
#include "../../diagnostics/diagnostic_helper.h"
#include "../../diagnostics/print_output.h"
#include "../../general/checkallocation.h"
#include "../../general/stack.h"
#include "../../parser/parser.h"
#include "../../parser/parser_util.h"
#include "../evaluator.h"
#include "../folder.h"
#include <iso646.h>
#include <stdint.h>
#include <stdio.h>

// can use the check assignments right here to cast values

void check_expression(Analyze *analyzer, ASTNode *node) {
  if (!node) {
    return;
  }

  if (node->nodetype == Binary) {
    return check_binary_expression(analyzer, node);
  } else if (node->nodetype == Unary) {
    return check_unary_expression(analyzer, node);
  } else if (node->nodetype == FunctionCall) {
    return check_function_call(analyzer, node);
  } else if (node->nodetype == ArrayLiteral) {
    return check_array_literal(analyzer, node);
  }
}

void check_binary_expression(Analyze *analyzer, ASTNode *node) {
  ASTNode *left = node->as.binary.left;
  ASTNode *right = node->as.binary.right;
  check_expression(analyzer, left);
  check_expression(analyzer, right);
  TokenType op = node->as.binary.op->type;
  LiminalType type1 = left->type;
  LiminalType type2 = right->type;

  if (type1.base == TYPE_INVALID || type2.base == TYPE_INVALID) {
    return;
  }

  if (op == TOKEN_PERIOD || op == TOKEN_LEFT_ARROW) {
    return;
  }

  if (is_shift_op(op)) {
    if (type1.depth != 0 || type1.base == TYPE_STRING || is_float_type(type1)) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "shift operand needs integer/bool/char types", left->start,
                left->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
    }

    if (type2.depth != 0 || type2.base == TYPE_STRING || is_float_type(type2)) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "shift operand needs integer/bool/char types", left->start,
                left->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
    }

    if (node->type.base == TYPE_INVALID) {
      return;
    }
  }

  if (is_assign_op(op)) {
    if (left->nodetype != Reference) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "can only assign a value to an identifier", left->start,
                left->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
      return;
    }

    if (!check_assignment(analyzer, type1, type2)) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "cannot assign type b to type a", node->start, node->end - 1,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
      return;
    }

    if (!is_node_constant(right)) {
      check_type(analyzer, left->type, right->type, right->start, right->end);
    } else {
      ConstantNode val = evaluate(analyzer->alloc, analyzer->diagnostic, right);
      check_value(analyzer, right->type, &val, left->type, right->start,
                  right->end);
    }

    return;
  }

  if (is_foldable_constant(node)) {
    if (!check_assignment(analyzer, type1, type2)) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "cannot op type b and type a", node->start, node->end - 1,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
      return;
    }

    fold_binary(analyzer->alloc, analyzer->diagnostic, node);
    return;
  }

  // handle this
  /*
  if (type1.mod == MOD_ARRAY || type2.mod == MOD_ARRAY) {
    // array / matrix operations
    // A = [1, 2, 3] B = [4, 5, 6]
    // C = A + B => [5, 7, 9]
    // size checking and handling scalars
    // compiler -> library functions is best ?
    // Operators that dispatch to library functions
    node->type.base = TYPE_INVALID;
    return;
  }

  if (type1.mod == MOD_MATRIX || type2.mod == MOD_MATRIX) {
    node->type.base = TYPE_INVALID;
    return;
  }
  */

  if (type1.base == TYPE_STRING || type2.base == TYPE_STRING) {
    node->type.base = TYPE_INVALID;
    return;
  }

  if (type1.base == type2.base) {
    return;
  }
}

void check_unary_expression(Analyze *analyzer, ASTNode *node) {
  ASTNode *operand = node->as.unary.operand;
  TokenType op = node->as.unary.op->type;

  check_expression(analyzer, operand);

  if (operand->type.dimensions == NULL || operand->type.dimensions->size == 0) {
    if (operand->type.base == TYPE_STRING) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "cannot have a unary with a string type", node->start,
                node->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
      return;
    }

    if (op == TOKEN_BIT_NOT && is_float_type(operand->type)) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "don't use ~ on a float negating the value will give you the "
                "right value",
                node->start, node->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
      return;
    }

    if (op == TOKEN_BIT_NOT && operand->type.base == TYPE_BOOLEAN) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_WARNING,
                "did you mean to use ! on boolean", node->start, node->end - 1,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    }

    if (node->type.depth != 0 && (op == TOKEN_PLUS || op == TOKEN_MINUS)) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "not a valid unary for type", node->start, node->start,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    }

    if (operand->nodetype == ConstantValue) {
      fold_unary(analyzer->alloc, analyzer->diagnostic, node);
    }

    return;
  } else {
    if (op == TOKEN_PLUSPLUS || op == TOKEN_MINUSMINUS) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "not a valid unary for type", node->start, node->start,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    }
  }
}

void check_function_call(Analyze *analyzer, ASTNode *node) {
  ASTNode *func = node->as.func_call.func_ref;
  if (!func) {
    return;
  }

  List *parameters = func->as.func.param_list;
  List *arguments = node->as.func_call.arguments;

  if (!parameters && !arguments) {
    return;
  }

  size_t param_size = (parameters) ? (parameters->size) : 0;
  size_t arg_size = (arguments) ? (arguments->size) : 0;

  if (param_size != arg_size) {
    char *diag_str =
        make_num_arg_not_match(analyzer->alloc, param_size, arg_size);
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR, diag_str,
              node->start, node->end - 1, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  }

  for (uint32_t idx = 0; idx < param_size; idx++) {
    ASTNode *param = get_item(parameters, idx);
    ASTNode *arg = get_item(arguments, idx);

    if (!param || !arg) {
      break;
    }

    check_assignment(analyzer, param->type, arg->type);
  }
}

void check_array_literal(Analyze *analyzer, ASTNode *node) {
  if (node->type.base == TYPE_INVALID) {
    return;
  }

  List *elems = node->as.arr_lit.elements;
  for (size_t i = 0; i < elems->size; i++) {
    ASTNode *child = get_item(elems, i);
    check_assignment(analyzer, node->type, child->type);
  }
}

void check_instance(Analyze *analyzer, ASTNode *node) {
  // check every single field to see
  // needs knowledge of how to resolve a mixed struct
  // use an index I to get the current offset
  //  on name change i and increment
  //  on regular then just increment i
  //  more elements then the type then say too many elements
}

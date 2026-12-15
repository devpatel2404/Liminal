#include "./evaluator.h"
#include "../include/floats.h"
#include "../include/limits.h"
#include "./folder.h"
#include <stdio.h>

// change this whole thing to alloc and diagnostic
ConstantNode evaluate(ArenaAlloc *alloc, Diagnostic *diagnostic,
                      ASTNode *node) {
  if (node->nodetype == Binary) {
    return evaluate_binary(alloc, diagnostic, node);
  } else if (node->nodetype == Unary) {
    return evaluate_unary(alloc, diagnostic, node);
  } else if (node->nodetype == ConstantValue) {
    return node->as.constant;
  } else if (node->nodetype == Reference) {
    if (!node->as.ref.dec_node) {
      return (ConstantNode){.val = 0};
    }

    // maybe check each individual part by changing return to A constant node
    // for 1 or 2 parts and printing the value of it
    return evaluate(alloc, diagnostic, node->as.ref.dec_node->as.decl.init);
  }

  return (ConstantNode){.val = 0};
}

ConstantNode evaluate_binary(ArenaAlloc *alloc, Diagnostic *diagnostic,
                             ASTNode *bin) {
  TokenType operator = bin->as.binary.op->type;
  ASTNode *left = bin->as.binary.left;
  ASTNode *right = bin->as.binary.right;

  LiminalType bin_type = bin->type;
  if (is_comparison_op(operator)) {
    if (left->type.base == TYPE_BOOLEAN && right->type.base == TYPE_BOOLEAN) {
      bin_type = (LiminalType){.base = TYPE_INT32};
    } else {
      bin_type =
          resolve_promotion_type(alloc, diagnostic, left->type, right->type);
    }
  }

  ConstantNode left_val = evaluate(alloc, diagnostic, left);
  ConstantNode right_val = evaluate(alloc, diagnostic, right);

  if (compare_liminal_types(alloc, diagnostic, bin_type, left->type) != 0) {
    left_val = cast_constant(left_val, left->type, bin_type);
  }

  if (compare_liminal_types(alloc, diagnostic, bin_type, right->type) != 0) {
    right_val = cast_constant(right_val, right->type, bin_type);
  }

  ConstantNode constant;
  bool signedness = is_type_signed(bin_type.base);
  uint8_t size = (uint8_t)liminal_type_size(bin_type.base);
  switch (bin_type.base) {
  case TYPE_BOOLEAN:
    constant =
        evaluate_boolean(alloc, diagnostic, bin, left_val, right_val, operator);
    break;
  case TYPE_CHARACTER:
    constant = evaluate_character(alloc, diagnostic, bin, left_val, right_val,
                                  operator);
    break;
  case TYPE_FP64:
    constant =
        evaluate_float(alloc, diagnostic, bin, left_val, right_val, operator);
    break;
  default:
    if (signedness) {
      constant = evaluate_integer(alloc, diagnostic, bin, left_val, right_val,
                                  operator, size);
    } else {
      constant = evaluate_unsigned_integer(alloc, diagnostic, bin, left_val,
                                           right_val, operator, size);
    }
  }

  return constant;
}

ConstantNode evaluate_unary(ArenaAlloc *alloc, Diagnostic *diagnostic,
                            ASTNode *unary) {
  TokenType operator = unary->as.unary.op->type;
  ASTNode *operand = unary->as.unary.operand;
  ConstantNode val = {.val = 0};
  ConstantNode curr_val = evaluate(alloc, diagnostic, operand);

  if (operator == TOKEN_PLUS) {
    switch (operand->type.base) {
    case TYPE_BOOLEAN:
      break;
    case TYPE_FP64:
      val.val &= (EXP_MASK | FRAC_MASK);
      break;
    default:
      if (is_type_signed(operand->type.base)) {
        int64_t v = get_signed_value(curr_val, operand->type);
        if (v < 0) {
          v *= -1;
        }
        val.val = (uint64_t)v;
      } else {
        val.val = curr_val.val;
      }
    }
  } else if (operator == TOKEN_MINUS) {
    switch (operand->type.base) {
    case TYPE_BOOLEAN:
      val.val = -curr_val.val;
      break;
    case TYPE_FP64:
      val.val |= (SIGN_MASK);
      break;
    default:
      if (is_type_signed(operand->type.base)) {
        int64_t v = get_signed_value(curr_val, operand->type);
        v *= -1;
        val.val = (uint64_t)v;
      } else {
        val.val = (0ULL - curr_val.val);
      }
    }
  } else if (operator == TOKEN_EXCLAM) {
    switch (operand->type.base) {
    case TYPE_BOOLEAN:
      val.val = (curr_val.val == true) ? 0 : 1;
      break;
    case TYPE_FP64:
      val.val = (is_zero_fp64(val.val)) ? 0 : 1;
      break;
    default:
      val.val = (val.val == 0) ? 1 : 0;
    }
  } else if (operator == TOKEN_BIT_NOT) {
    // this
  }

  return val;
}

ConstantNode evaluate_integer(ArenaAlloc *alloc, Diagnostic *diagnostic,
                              ASTNode *binary, ConstantNode left,
                              ConstantNode right, TokenType operator,
                              uint8_t size) {
  ConstantNode val = {.val = 0};
  LiminalType left_type = binary->as.binary.left->type;
  LiminalType right_type = binary->as.binary.right->type;

  uint64_t l_val = left.val, r_val = right.val;
  int64_t ls_val = get_signed_value(left, left_type);
  int64_t rs_val = get_signed_value(right, right_type);
  bool l_pos = ls_val >= 0, r_pos = rs_val >= 0;

  bool pos;
  uint64_t temp_val;

  switch (operator) {
  case TOKEN_PLUS:
    val.val = l_val + r_val;
    break;
  case TOKEN_MINUS:
    val.val = l_val - r_val;
    break;
  case TOKEN_ASTERISK:
    val.val = l_val * r_val;
    break;
  case TOKEN_BACKSLASH:
    if (rs_val == 0) {
      diag_emit(alloc, diagnostic, LIMINAL_ERROR, "cannot divide by 0",
                binary->start, binary->end, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      val.val = 0;
      return val;
    }

    if (!l_pos) {
      l_val = magnitude(ls_val);
    }

    if (!r_pos) {
      r_val = magnitude(rs_val);
    }

    pos = (l_pos == r_pos);
    temp_val = l_val / r_val;
    val.val = ((pos) ? temp_val : -temp_val);
    break;
  case TOKEN_MODULO:
    if (rs_val == 0) {
      diag_emit(alloc, diagnostic, LIMINAL_ERROR, "cannot modulo by 0",
                binary->start, binary->end, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      val.val = 0;
      return val;
    }

    pos = (l_pos);

    if (!l_pos) {
      l_val = magnitude(ls_val);
    }

    if (!r_pos) {
      r_val = magnitude(rs_val);
    }

    temp_val = l_val % r_val;
    val.val = ((pos) ? temp_val : -temp_val);
    break;
  case TOKEN_AND:
    val.val = l_val & r_val;
    break;
  case TOKEN_OR:
    val.val = l_val | r_val;
    break;
  case TOKEN_XOR:
    val.val = l_val ^ r_val;
    break;
  case TOKEN_GREATER:
    val.val = ls_val > rs_val;
    break;
  case TOKEN_GREATEROREQ:
    val.val = ls_val >= rs_val;
    break;
  case TOKEN_LESS:
    val.val = ls_val < rs_val;
    break;
  case TOKEN_LESSOREQ:
    val.val = ls_val <= rs_val;
    break;
  case TOKEN_EQEQ:
    val.val = ls_val == rs_val;
    break;
  case TOKEN_EXCLAMEQ:
    val.val = ls_val != rs_val;
    break;
  case TOKEN_SHIFTLEFT:
    if (!r_pos) {
      diag_emit(alloc, diagnostic, LIMINAL_ERROR,
                "the right operand for shifts needs to be > 0", binary->start,
                binary->end, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      val.val = 0;
      return val;
    }

    if (r_val >= size) {
      val.val = 0;
    } else {
      val.val = l_val << r_val;
    }
    break;
  case TOKEN_SHIFTRIGHT:
    if (!r_pos) {
      diag_emit(alloc, diagnostic, LIMINAL_ERROR,
                "the right operand for shifts needs to be > 0", binary->start,
                binary->end, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      val.val = 0;
      return val;
    }

    if (!l_pos) {
      if (r_val >= size) {
        val.val = UINT_64_MAX;
        break;
      }

      if (r_val == 0) {
        break;
      }

      uint64_t integer_mask = get_mask_integer(false, size);
      uint64_t top_bits = (integer_mask >> (size - r_val)) << (size - r_val);
      val.val = (top_bits) | (l_val >> r_val);
    } else {
      if (r_val >= size) {
        val.val = 0;
      } else {
        val.val = (l_val >> r_val);
      }
    }

    break;
  default:
    diag_emit(alloc, diagnostic, LIMINAL_ERROR,
              "operation is not correct for signed integer", binary->start,
              binary->end, LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
  }

  return val;
}

ConstantNode evaluate_unsigned_integer(ArenaAlloc *alloc,
                                       Diagnostic *diagnostic, ASTNode *binary,
                                       ConstantNode left, ConstantNode right,
                                       TokenType operator, uint8_t size) {
  ConstantNode val = {.val = 0};

  uint64_t left_val = left.val, right_val = right.val;

  switch (operator) {
  case TOKEN_PLUS:
    val.val = (left_val + right_val);
    break;
  case TOKEN_MINUS:
    val.val = (left_val - right_val);
    break;
  case TOKEN_ASTERISK:
    val.val = (left_val * right_val);
    break;
  case TOKEN_BACKSLASH:
    if (right_val == 0) {
      diag_emit(alloc, diagnostic, LIMINAL_ERROR, "cannot divide by 0",
                binary->start, binary->end, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      val.val = 0;
      return val;
    }

    val.val = (left_val / right_val);
    break;
  case TOKEN_MODULO:
    if (right_val == 0) {
      diag_emit(alloc, diagnostic, LIMINAL_ERROR, "cannot modulo by 0",
                binary->start, binary->end, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      val.val = 0;
      return val;
    }

    val.val = left_val % right_val;
    break;
  case TOKEN_AND:
    val.val = left_val & right_val;
    break;
  case TOKEN_OR:
    val.val = left_val | right_val;
    break;
  case TOKEN_XOR:
    val.val = left_val ^ right_val;
    break;
  case TOKEN_GREATER:
    val.val = (left_val > right_val);
    break;
  case TOKEN_GREATEROREQ:
    val.val = (left_val >= right_val);
    break;
  case TOKEN_LESS:
    val.val = (left_val < right_val);
    break;
  case TOKEN_LESSOREQ:
    val.val = (left_val <= right_val);
    break;
  case TOKEN_EQEQ:
    val.val = (left_val == right_val);
    break;
  case TOKEN_EXCLAMEQ:
    val.val = (left_val != right_val);
    break;
  case TOKEN_SHIFTLEFT:
    if (right_val >= size) {
      val.val = 0;
    } else {
      val.val = (left_val << right_val);
    }
    break;
  case TOKEN_SHIFTRIGHT:
    if (right_val >= size) {
      val.val = 0;
    } else {
      val.val = (left_val >> right_val);
    }
    break;
  default:
    diag_emit(alloc, diagnostic, LIMINAL_ERROR,
              "operation is not correct for unsigned intger", binary->start,
              binary->end, LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
  }

  return val;
}

ConstantNode evaluate_boolean(ArenaAlloc *alloc, Diagnostic *diagnostic,
                              ASTNode *binary, ConstantNode left,
                              ConstantNode right, TokenType operator) {
  ConstantNode val = {.val = false};

  switch (operator) {
  case TOKEN_EQEQ:
    val.val = (left.val == right.val);
    break;
  case TOKEN_EXCLAMEQ:
    val.val = (left.val != right.val);
    break;
  case TOKEN_AND:
    val.val = (left.val & right.val);
    break;
  case TOKEN_ANDAND:
    val.val = (left.val && right.val);
    break;
  case TOKEN_OR:
    val.val = (left.val || right.val);
    break;
  case TOKEN_OROR:
    val.val = (left.val | right.val);
    break;
  case TOKEN_XOR:
    val.val = (left.val ^ right.val);
    break;
  default:
    diag_emit(alloc, diagnostic, LIMINAL_ERROR,
              "operation is not correct for boolean", binary->start,
              binary->end, LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
  }

  return val;
}

ConstantNode evaluate_character(ArenaAlloc *alloc, Diagnostic *diagnostic,
                                ASTNode *binary, ConstantNode left,
                                ConstantNode right, TokenType operator) {
  return evaluate_unsigned_integer(alloc, diagnostic, binary, left, right,
                                   operator, 32);
}

ConstantNode evaluate_float(ArenaAlloc *alloc, Diagnostic *diagnostic,
                            ASTNode *binary, ConstantNode left,
                            ConstantNode right, TokenType operator) {
  ConstantNode val = {.val = 0.0};
  fp64 l = left.val, r = right.val;

  switch (operator) {
  case TOKEN_PLUS:
    val.val = add_fp64(l, r);
    break;
  case TOKEN_MINUS:
    val.val = sub_fp64(l, r);
    break;
  case TOKEN_ASTERISK:
    val.val = mult_fp64(l, r);
    break;
  case TOKEN_BACKSLASH:
    val.val = div_fp64(l, r);
    break;
  case TOKEN_GREATER:
    val.val = float_gt_fp64(l, r);
    break;
  case TOKEN_GREATEROREQ:
    val.val = float_ge_fp64(l, r);
    break;
  case TOKEN_LESS:
    val.val = float_lt_fp64(l, r);
    break;
  case TOKEN_LESSOREQ:
    val.val = float_le_fp64(l, r);
    break;
  case TOKEN_EQEQ:
    val.val = float_eq_fp64(l, r);
    break;
  case TOKEN_EXCLAMEQ:
    val.val = float_ne_fp64(l, r);
    break;
  default:
    diag_emit(alloc, diagnostic, LIMINAL_ERROR,
              "operation is not correct for float", binary->start, binary->end,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    val.val = DOUBLE_NAN;
    return val;
  }

  return val;
}

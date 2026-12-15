#include "./codegen_expressions.h"
#include "../analysis/semantic_utils.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Value.h"
#include <assert.h>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <string>

// add no & | ^ ~ << >> for floats into the semantic analysis
// better error handling then asserts

/*
// handle cast eventually
Value *gen_unary(GenInfo *info, ASTNode *node) {
  if (!info || !node || !node->children || node->children->size != 1) {
    return nullptr;
  }

  ASTNode *data = get_child(node, 0);
  Value *left = gen_expression(info, data);
  return gen_unary_operation(info, left, node->token->type, nullptr);
}

Value *gen_function_call(GenInfo *info, ASTNode *node) {
  if (!info || !node) {
    return nullptr;
  }

  ASTNode *func_name = get_child(node, 0);
  Function *func = info->module.getFunction(func_name->token->value);

  ASTNode *para_node = (node->children->size == 2) ? get_child(node, 1) : NULL;
  if (!para_node) {
    info->builder.CreateCall(func, NULL);
    return nullptr;
  }

  std::vector<Value *> parameters(para_node->children->size);
  for (size_t index = 0; index < para_node->children->size; index++) {
    ASTNode *child = get_child(para_node, index);
    Value *expr = gen_expression(info, child);
    parameters[index] = expr;
  }

  info->builder.CreateCall(func, parameters);

  return nullptr;
}

// what is flag
Value *gen_expression(GenInfo *info, ASTNode *node) {
  assert(info != NULL);

  if (node->nodetype == Literal) {
  }

  return nullptr;
}

Value *gen_identifier_val(GenInfo *info, ASTNode *node) {
  if (!node) {
    return nullptr;
  }

  Value *val = find_value(info, node->token->value);
  if (!val) {
    log_error("Identifier used that was not previously defined.");
  }

  return val;
}

// is this allocation
Value *gen_identifier_all(GenInfo *info, ASTNode *node) {
  if (!node) {
    return nullptr;
  }

  Value *val = find_value(info, node->token->value);
  if (!val) {
    log_error("Identifier used that was not previously defined.");
  }

  return val;
}

// think about how to handle arrays
// eventually handle arrays in arrays
Value *gen_array_literal(GenInfo *info, ASTNode *node) {
  if (!info || !node) {
    return nullptr;
  }

  if (node->children->size == 0) {
    // would this be constant or make this a dynamic array
    return ConstantArray::get(
        ArrayType::get(get_llvm_type(info, node->type), 0), {});
  }

  bool constant = is_constant(node);

  if (constant) {
    std::vector<Constant *> vals(node->children->size);
    for (size_t i = 0; i < node->children->size; i++) {
      ASTNode *child = get_child(node, i);
      vals[i] = (Constant *)gen_expression(info, child);
    }

    Type *elem_type = get_element_type(info, node->type);
    ArrayType *arr_type = ArrayType::get(elem_type, node->children->size);
    return ConstantArray::get(arr_type, vals);
  }

  Type *element_type = get_llvm_type(info, node->type);
  ArrayType *array_type = ArrayType::get(element_type, node->children->size);
  AllocaInst *arr = info->builder.CreateAlloca(array_type, nullptr, "arr_lit");

  for (size_t i = 0; i < node->children->size; i++) {
    Value *element = gen_expression(info, get_child(node, i));
    Value *indices[2] = {info->builder.getInt32(0),
                         info->builder.getInt32((uint32_t)i)};
    Value *gep = info->builder.CreateGEP(array_type, arr, indices);
    info->builder.CreateStore(element, gep);
  }

  return arr;
}

// Remove cast_value to corerce... functions

Value *gen_expression(GenInfo *info, ASTNode *node) {
  assert(info != NULL);

  if (node->nodetype == Literal) {
    return gen_literal(info, node);
  } else if (node->nodetype == Binary) {
    return gen_binary(info, node);
  } else if (node->nodetype == Unary) {
    return gen_unary(info, node);
  } else if (node->nodetype == Identifier) {
    return gen_identifier(info, node);
  } else if (node->nodetype == Assignment) {
    return gen_assignment(info, node);
  } else if (node->nodetype == CompoundAssignment) {
    return gen_compound_assignment(info, node);
  } else if (node->nodetype == ArrayLiteral) {
    return gen_array_literal(info, node);
  } else if (node->nodetype == FunctionCall) {
    return gen_function_call(info, node);
  }

  return nullptr;
}

Value *gen_binary(GenInfo *info, ASTNode *node) {
  assert(info != NULL);

  ASTNode *left_node = get_child(node, 0);
  ASTNode *right_node = get_child(node, 1);
  Value *left = gen_expression(info, left_node);
  Value *right = gen_expression(info, right_node);

  if (left_node->cast_type != TYPE_INVALID) {
    left = cast_value(info, left, left_node->type, left_node->cast_type);
  }

  if (right_node->cast_type != TYPE_INVALID) {
    right = cast_value(info, right, right_node->type, right_node->cast_type);
  }

  Value *binary_res =
      gen_binary_operation(info, left, node->token->type, right, node->type);
  if (node->cast_type != TYPE_INVALID) {
    binary_res = cast_value(info, binary_res, node->type, node->cast_type);
  }

  return binary_res;
}

Value *gen_unary(GenInfo *info, ASTNode *node) {
  assert(info != NULL);
  return nullptr;
}

Value *gen_assignment(GenInfo *info, ASTNode *node) {
  assert(info != NULL);

  ASTNode *ident_node = get_child(node, 0);
  ASTNode *val_node = get_child(node, 1);
  Value *val = gen_expression(info, val_node);
  Value *ident_alloc = find_value(info, ident_node->token->value);

  if (val_node->cast_type != TYPE_INVALID) {
    val = cast_value(info, val, val_node->type, val_node->cast_type);
  }

  info->builder.CreateStore(val, ident_alloc);
  return val;
}

Value *gen_compound_assignment(GenInfo *info, ASTNode *node) {
  assert(info != NULL);

  ASTNode *ident_node = get_child(node, 0);
  ASTNode *val_node = get_child(node, 1);
  Value *val = gen_expression(info, val_node);
  Value *ident_alloc = find_value(info, ident_node->token->value);
  Type *elemTy = nullptr;
  Value *ident_val = info->builder.CreateLoad(elemTy, ident_alloc);
  TokenType op_type = remove_eq(node->token->type);

  if (val_node->cast_type != TYPE_INVALID) {
    val = cast_value(info, val, val_node->type, val_node->cast_type);
  }

  Value *nw_val =
      gen_binary_operation(info, ident_val, op_type, val, node->type);
  info->builder.CreateStore(nw_val, ident_alloc);
  return nw_val;
}

Value *gen_function_call(GenInfo *info, ASTNode *node) {
  assert(info != NULL);

  return nullptr;
}

Constant *gen_literal(GenInfo *info, ASTNode *node) {
  assert(info != NULL);

  if (node->type == TYPE_INT32) {
    uint64_t t = std::stoul(node->token->value);
    return ConstantInt::get(Type::getInt32Ty(info->context), t);
  } else if (node->type == TYPE_INT64) {
    uint64_t t = std::stoull(node->token->value);
    return ConstantInt::get(Type::getInt64Ty(info->context), t);
  }

  if (node->type == TYPE_FLOAT) {
    return ConstantFP::get(Type::getDoubleTy(info->context),
                           std::stod(node->token->value));
  }

  if (node->type == TYPE_BOOLEAN) {
    bool val = (std::strcmp(node->token->value, "true") == 0);
    return ConstantInt::get(Type::getInt1Ty(info->context), val ? 1 : 0);
  }

  if (node->type == TYPE_CHARACTER) {
    int val = node->token->value[0] - 0;
    return ConstantInt::get(Type::getInt8Ty(info->context), (uint64_t)val);
  }

  if (node->type == TYPE_STRING) {
    return info->builder.CreateGlobalString(node->token->value);
  }

  return nullptr;
}

Value *gen_identifier(GenInfo *info, ASTNode *node) {
  assert(info != NULL);

  return nullptr;
}

Value *gen_array_literal(GenInfo *info, ASTNode *node) {
  assert(info != NULL);

  return nullptr;
}

Value *gen_binary_operation(GenInfo *info, Value *lhs, TokenType op_type,
                            Value *rhs, enum Types type) {
  assert(lhs != NULL);
  assert(rhs != NULL);
  assert(info != NULL);

  Value *left = lhs;
  Value *right = rhs;

  int val = get_operator_type(op_type);
  if (val == 1) {
    return gen_arithmetic_op(info, left, right, op_type, type);
  } else if (val == 2) {
    return gen_comparison_op(info, left, right, op_type, type);
  } else if (val == 3) {
    return gen_logical_op(info, left, right, op_type, type);
  } else if (val == 4) {
    return gen_bitwise_op(info, left, right, op_type, type);
  }

  return nullptr;
}

Value *gen_unary_operation(GenInfo *info, Value *lhs, TokenType op_type,
                           Type *best, enum Types type) {
  if (!info) {
    return nullptr;
  }

  if (op_type == TOKEN_PLUS) {
    return lhs;
  } else if (op_type == TOKEN_MINUS) {
    if (lhs->getType()->isIntegerTy()) {
      return info->builder.CreateNeg(lhs);
    }

    return info->builder.CreateFNeg(lhs);
  } else if (op_type == TOKEN_EXCLAM) {
    if (lhs->getType()->isIntegerTy()) {
      return info->builder.CreateICmpEQ(
          lhs, info->builder.getIntN(lhs->getType()->getIntegerBitWidth(), 0));
    }

    Constant *fp_one = ConstantFP::get(lhs->getType(), 0);
    return info->builder.CreateFCmpOEQ(lhs, fp_one);
  } else if (op_type == TOKEN_BIT_NOT) {
    if (lhs->getType()->isIntegerTy()) {
      return info->builder.CreateNot(lhs);
    }

    Value *fp_cast_int = cast_value(info, lhs, TYPE_FLOAT, TYPE_INT64);
    Value *int_not = info->builder.CreateNot(fp_cast_int);
    return nullptr;
  } else if (op_type == TOKEN_PLUSPLUS) {
    if (lhs->getType()->isIntegerTy()) {
      return info->builder.CreateAdd(
          lhs, info->builder.getIntN(lhs->getType()->getIntegerBitWidth(), 1));
    }

    Constant *fp_one = ConstantFP::get(lhs->getType(), 1);
    return info->builder.CreateFAdd(lhs, fp_one);
  } else if (op_type == TOKEN_MINUSMINUS) {
    if (lhs->getType()->isIntegerTy()) {
      return info->builder.CreateSub(
          lhs, info->builder.getIntN(lhs->getType()->getIntegerBitWidth(), 1));
    }

    Constant *fp_one = ConstantFP::get(lhs->getType(), 1);
    return info->builder.CreateFSub(lhs, fp_one);
  }

  log_error("This is not a valid operation.");
  return lhs;
}

Value *gen_arithmetic_op(GenInfo *info, Value *left, Value *right,
                         TokenType op_type, enum Types type) {
  if (op_type == TOKEN_PLUS) {
    if (left->getType()->isIntegerTy()) {
      return info->builder.CreateAdd(left, right);
    } else {
      return info->builder.CreateFAdd(left, right);
    }
  } else if (op_type == TOKEN_MINUS) {
    if (left->getType()->isIntegerTy()) {
      return info->builder.CreateSub(left, right);
    } else {
      return info->builder.CreateFSub(left, right);
    }
  } else if (op_type == TOKEN_ASTERISK) {
    if (left->getType()->isIntegerTy()) {
      return info->builder.CreateMul(left, right);
    } else {
      return info->builder.CreateFMul(left, right);
    }
  } else if (op_type == TOKEN_BACKSLASH) {
    if (left->getType()->isIntegerTy()) {
      if (is_type_signed(type)) {
        return info->builder.CreateSDiv(left, right);
      }
      return info->builder.CreateUDiv(left, right);
    } else {
      return info->builder.CreateFDiv(left, right);
    }
  } else if (op_type == TOKEN_MODULO) {
    if (left->getType()->isIntegerTy()) {
      if (is_type_signed(type)) {
        return info->builder.CreateSRem(left, right);
      }
      return info->builder.CreateURem(left, right);
    }
    return info->builder.CreateFRem(left, right);
  }

  return nullptr;
}

Value *gen_comparison_op(GenInfo *info, Value *left, Value *right,
                         TokenType op_type, enum Types type) {
  if (op_type == TOKEN_GREATER) {
    if (left->getType()->isIntegerTy()) {
      if (is_type_signed(type)) {
        return info->builder.CreateICmpSGT(left, right);
      }

      return info->builder.CreateICmpUGT(left, right);
    }

    return info->builder.CreateFCmpOGT(left, right);
  } else if (op_type == TOKEN_LESS) {
    if (left->getType()->isIntegerTy()) {
      if (is_type_signed(type)) {
        return info->builder.CreateICmpSLT(left, right);
      }

      return info->builder.CreateICmpULT(left, right);
    }
    return info->builder.CreateFCmpOLT(left, right);
  } else if (op_type == TOKEN_GREATEROREQ) {
    if (left->getType()->isIntegerTy()) {
      if (is_type_signed(type)) {
        return info->builder.CreateICmpSGE(left, right);
      }

      return info->builder.CreateICmpUGE(left, right);
    }

    return info->builder.CreateFCmpOGE(left, right);
  } else if (op_type == TOKEN_LESSOREQ) {
    if (left->getType()->isIntegerTy()) {
      if (is_type_signed(type)) {
        return info->builder.CreateICmpSLE(left, right);
      }
      return info->builder.CreateICmpULE(left, right);
    }

    return info->builder.CreateFCmpOLE(left, right);
  }

  return nullptr;
}

Value *gen_logical_op(GenInfo *info, Value *left, Value *right,
                      TokenType op_type, enum Types type) {
  if (op_type == TOKEN_EXCLAMEQ) {
    if (left->getType()->isIntegerTy()) {
      return info->builder.CreateICmpNE(left, right);
    } else {
      return info->builder.CreateFCmpONE(left, right); //
    }
  } else if (op_type == TOKEN_EQEQ) { // INT FLOAT
    if (left->getType()->isIntegerTy()) {
      return info->builder.CreateICmpEQ(left, right);
    } else {
      return info->builder.CreateFCmpOEQ(left, right);
    }
  } else if (op_type == TOKEN_OROR) {
    // nneds CFG
    Constant *comp = ConstantInt::get(left->getType(), 0);
    Value *left_bool = info->builder.CreateICmpNE(left, comp);
    Value *right_bool = info->builder.CreateICmpNE(right, comp);
    return info->builder.CreateOr(left_bool, right_bool);
    // circuit breaker
  } else if (op_type == TOKEN_ANDAND) {
    Constant *comp = ConstantInt::get(left->getType(), 0);
    Value *left_bool = info->builder.CreateICmpNE(left, comp);
    Value *right_bool = info->builder.CreateICmpNE(right, comp);
    return info->builder.CreateAnd(left_bool, right_bool); // cast
  }

  return nullptr;
}

Value *gen_bitwise_op(GenInfo *info, Value *left, Value *right,
                      TokenType op_type, enum Types type) {
  if (op_type == TOKEN_AND) {
    return info->builder.CreateAnd(left, right);
  } else if (op_type == TOKEN_OR) {
    return info->builder.CreateOr(left, right);
  } else if (op_type == TOKEN_XOR) {
    return info->builder.CreateXor(left, right);
  } else if (op_type == TOKEN_SHIFTLEFT) {
    return info->builder.CreateShl(left, right);
  } else if (op_type == TOKEN_SHIFTRIGHT) {
    if (is_type_signed(type)) {
      return info->builder.CreateAShr(left, right);
    }

    return info->builder.CreateLShr(left, right);
  }

  return nullptr;
}

int get_operator_type(enum TokenType op_type) {
  switch (op_type) {
  case TOKEN_PLUS:
  case TOKEN_MINUS:
  case TOKEN_ASTERISK:
  case TOKEN_BACKSLASH:
  case TOKEN_MODULO:
    return 1;
  case TOKEN_GREATER:
  case TOKEN_LESS:
  case TOKEN_GREATEROREQ:
  case TOKEN_LESSOREQ:
    return 2;
  case TOKEN_EXCLAMEQ:
  case TOKEN_EQEQ:
  case TOKEN_OROR:
  case TOKEN_ANDAND:
    return 3;
  case TOKEN_AND:
  case TOKEN_OR:
  case TOKEN_XOR:
  case TOKEN_SHIFTLEFT:
  case TOKEN_SHIFTRIGHT:
    return 4;
  default:
    return 0;
  }
}

*/

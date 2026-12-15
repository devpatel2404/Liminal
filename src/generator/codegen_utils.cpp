#include "./codegen_utils.h"
#include "../analysis/semantic_utils.h"
#include "llvm/IR/BasicBlock.h"
#include <assert.h>
#include <iostream>

/*

Value *cast_value(GenInfo *info, Value *val, enum Types val_lim_type,
                  enum Types nw_lim_type) {
  assert(info != NULL);
  assert(val != NULL);

  if (val_lim_type == nw_lim_type) {
    return val;
  }

  if (nw_lim_type == TYPE_FLOAT) {
    if (is_type_signed(val_lim_type)) {
      return info->builder.CreateSIToFP(val, Type::getDoubleTy(info->context));
    }

    return info->builder.CreateUIToFP(val, Type::getDoubleTy(info->context));
  }

  if (nw_lim_type == TYPE_BOOLEAN || nw_lim_type == TYPE_CHARACTER) {
    if (val_lim_type == TYPE_INT8 || val_lim_type == TYPE_UINT8 ||
        val_lim_type == TYPE_BOOLEAN || val_lim_type == TYPE_CHARACTER) {
      return val;
    }

    if (val_lim_type == TYPE_FLOAT) {
      if (is_type_signed(nw_lim_type)) {
        return info->builder.CreateFPToSI(val, Type::getInt8Ty(info->context));
      }
      return info->builder.CreateFPToUI(val, Type::getInt8Ty(info->context));
    }

    if (is_type_signed(val_lim_type)) {
      return info->builder.CreateTrunc(val, Type::getInt8Ty(info->context));
    }
  }

  if (liminal_type_size(val_lim_type) > liminal_type_size(nw_lim_type)) {
    return info->builder.CreateTrunc(val, get_llvm_type(info, nw_lim_type));
  }

  if (is_type_signed(val_lim_type)) {
    return info->builder.CreateSExt(val, get_llvm_type(info, nw_lim_type));
  }

  return info->builder.CreateZExt(val, get_llvm_type(info, nw_lim_type));
}

Type *get_element_type(GenInfo *info, enum Types type) { return nullptr; }

bool is_constant(ASTNode *node) {
  if (node->nodetype == Identifier || node->nodetype == FunctionCall) {
    return false;
  }

  if (node->nodetype == Binary) {
    ASTNode *left = get_child(node, 0);
    ASTNode *right = get_child(node, 1);
    return is_constant(left) && is_constant(right);
  }

  if (node->nodetype == Unary) {
    ASTNode *left = get_child(node, 0);
    return is_constant(left);
  }

  if (node->nodetype == Literal) {
    return true;
  }

  if (node->nodetype == ArrayLiteral) {
    for (size_t i = 0; i < node->children->size; i++) {
      get_child(node, i);
      if (!is_constant(get_child(node, i))) {
        return false;
      }
    }

    return true;
  }

  return false;
}

Value *find_value(GenInfo *info, std::string name) {
  assert(info != NULL);

  Value *val = nullptr;
  for (size_t i = 0; i < info->variables.size(); i++) {
    if (info->variables[i].find(name) != info->variables[i].end()) {
      val = info->variables[i][name];
    }
  }

  return val;
}

std::string operator_to_string(char *op, int flag) {
  std::string str(op);
  if (flag) {
    str.pop_back();
  }

  return str;
}

Value *log_error(const char *str) {
  std::cerr << str << std::endl;
  return nullptr;
}

// turn all unresolved into int or something else
Type *get_llvm_type(GenInfo *info, enum Types type) {
  switch (type) {
  case TYPE_VOID:
    return Type::getVoidTy(info->context);
  case TYPE_BOOLEAN:
    return Type::getInt1Ty(info->context);
  case TYPE_CHARACTER:
    return Type::getInt8Ty(info->context);
  case TYPE_FLOAT:
  case TYPE_FLOAT_LITERAL:
    return Type::getDoubleTy(info->context);
  case TYPE_INT8:
  case TYPE_UINT8:
    return Type::getInt8Ty(info->context);
  case TYPE_INT16:
  case TYPE_UINT16:
    return Type::getInt16Ty(info->context);
  case TYPE_INT24:
  case TYPE_UINT24:
    return Type::getIntNTy(info->context, 24);
  case TYPE_INT32:
  case TYPE_UINT32:
  case TYPE_PSUEDO_INT:
    return Type::getInt32Ty(info->context);
  case TYPE_INT48:
  case TYPE_UINT48:
    return Type::getIntNTy(info->context, 48);
  case TYPE_INT64:
  case TYPE_UINT64:
  case TYPE_INT_LITERAL:
    return Type::getInt64Ty(info->context);
  default:
    return nullptr;
  }
}

*/

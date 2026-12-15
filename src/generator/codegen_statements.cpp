#include "./codegen_statements.h"
#include "../analysis/semantic_utils.h"
#include <cassert>

/*
Value *gen_statement(GenInfo *info, ASTNode *node, Function *func) {
  switch (node->nodetype) {
  case Block:
    return gen_block(info, node, func);
  case Declaration:
    return gen_declaration(info, node);
  case If:
    return gen_if(info, node);
  case Return:
    return gen_return(info, node);
  case FunctionCall:
    return gen_function_call(info, node);
  case Binary:
    return gen_binary(info, node);
  case Unary:
    return gen_unary(info, node);
  case Assignment:
    return gen_assignment(info, node);
  case CompoundAssignment:
    return gen_compound_assignment(info, node);
  default:
    return nullptr;
  }
}

BasicBlock *gen_block(GenInfo *info, ASTNode *node, Function *func) {
  assert(node != NULL);
  assert(node->children != NULL);
  assert(node->children->size > 0);

  BasicBlock *block = BasicBlock::Create(info->context, "entry", func);
  info->builder.SetInsertPoint(block);

  for (size_t child_idx = 0; child_idx < node->children->size; child_idx++) {
    ASTNode *child_node = get_child(node, child_idx);
    gen_statement(info, child_node, func);
  }

  if (!block->getTerminator()) {
    if (func) {
      info->builder.CreateRetVoid();
    } else {
      info->builder.CreateBr(block);
    }
  }

  return block;
}

Value *gen_declaration(GenInfo *info, ASTNode *node) {
  assert(node != NULL);
  assert(info != NULL);

  if (node->children->size == 2) {
    ASTNode *var_name = get_child(node, 1);
    AllocaInst *variable_allocation = info->builder.CreateAlloca(
        get_llvm_type(info, node->type), nullptr, var_name->token->value);
    size_t t = info->variables.size() - 1;
    info->variables[t][var_name->token->value] = variable_allocation;
  } else {
    ASTNode *var_name = get_child(node, 1);
    ASTNode *dec_val = get_child(node, 2);
    Value *right = gen_expression(info, dec_val);

    AllocaInst *variable_allocation = info->builder.CreateAlloca(
        get_llvm_type(info, node->type), nullptr, var_name->token->value);
    info->builder.CreateStore(right, variable_allocation);
    size_t t = info->variables.size() - 1;
    info->variables[t][var_name->token->value] = variable_allocation;
  }

  return nullptr;
}

Value *gen_if(GenInfo *info, ASTNode *node) {
  if (!info || !node) {
    return nullptr;
  }

  // go through condition get branch execute?
  return nullptr;
}

Value *gen_return(GenInfo *info, ASTNode *node) {
  if (!info || !node) {
    return nullptr;
  }

  if (node->type == TYPE_VOID) {
    return info->builder.CreateRetVoid();
  }

  ASTNode *ret_node = get_child(node, 0);
  Value *ret = gen_expression(info, ret_node);
  Type *expected = get_llvm_type(info, node->cast_type);
  Value *casted_val = cast_value(info, ret, node->type, node->cast_type);
  info->builder.CreateRet(casted_val);

  return nullptr;
}

TokenType remove_eq(enum TokenType type) { return TOKEN_TYPE_BOOLEAN; }

*/

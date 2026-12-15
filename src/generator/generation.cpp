#include "./generation.h"
#include "../analysis/semantic_utils.h"
#include "../general/checkallocation.h"
#include "./codegen_statements.h"
#include "llvm/ADT/ArrayRef.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constant.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/GlobalValue.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Value.h"
#include "llvm/IR/Verifier.h"
#include "llvm/Support/raw_ostream.h"
#include <cassert>
#include <complex.h>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stddef.h>
#include <string.h>

/*

Value *code_gen(ASTNode *node) {
  if (!node || !node->children) {
    return nullptr;
  }

  std::cout << std::endl;
  std::cout << "This is the C++ generation" << std::endl;

  GenInfo *info = new GenInfo();

  for (size_t i = 0; i < node->children->size; i++) {
    ASTNode *child = get_child(node, i);
    if (child->nodetype == Declaration) {
      gen_global(info, child);
    } else {
      gen_function_proto(info, child);
    }
  }

  for (size_t i = 0; i < node->children->size; i++) {
    ASTNode *child = get_child(node, i);

    if (child->nodetype == Func) {
      gen_function(info, child);
    }
  }

  // this is all the functions then optimize each
  for (auto &func : info->module.functions()) {
    info->fpm.run(func, info->fam);
  }

  if (verifyModule(info->module, &errs())) {
    // module has errors
  }

  // finialize, verify, emmit
  delete info;
  return nullptr;
}

Function *gen_function_proto(GenInfo *info, ASTNode *node) {
  if (!node || node->nodetype != Func || !node->children ||
      node->children->size != 3) {
    return nullptr;
  }

  //
  ASTNode *func_type_spec = get_child(node, 0);
  ASTNode *func_name = get_child(node, 1);
  ASTNode *param_list = get_child(node, 2); //
  Type *ret_type = get_llvm_type(info, func_type_spec->type);
  FunctionType *func_type = nullptr;
  if (param_list->children->size == 0) {
    func_type = FunctionType::get(ret_type, false);
  } else {
    std::vector<Type *> param_types(param_list->children->size);
    Symbol *func_symb = func_name->symbol;
    for (size_t p = 0; p < func_symb->param_count; p++) {
      param_types[p] = get_llvm_type(info, func_symb->param_types[p]);
    }

    func_type = FunctionType::get(ret_type, param_types, false);
  }

  info->module.getOrInsertFunction(func_name->token->value, func_type);
  return nullptr;
}

Function *gen_function(GenInfo *info, ASTNode *node) {
  assert(info != NULL);
  assert(node != NULL);
  assert(node->nodetype == Func);

  ASTNode *func_name = get_child(node, 1);
  Function *func = info->module.getFunction(func_name->token->value);
  if (!func) {
    // leg error here maybe
    return nullptr;
  }

  info->variables.push_back({});
  for (auto &param : func->args()) {
    std::string name(param.getName()); // this is wrong
    info->variables.back()[name] = &param;
  }

  BasicBlock *block = gen_block(info, get_child(node, 2), func);
  if (!block->getTerminator()) {
    // error slash block didn;t fully fnish
  }

  info->variables.pop_back();

  return nullptr;
}

GlobalVariable *gen_global(GenInfo *info, ASTNode *node) {
  assert(info != NULL);
  assert(node != NULL);
  assert(node->nodetype == Declaration);

  ASTNode *var_name = get_child(node, 1);
  ASTNode *dec_val = (node->children->size == 3) ? get_child(node, 2) : NULL;

  if (!dec_val) {
    GlobalVariable *global_val = new GlobalVariable(
        get_llvm_type(info, node->type), false, GlobalValue::CommonLinkage,
        nullptr, var_name->token->value);
    info->module.insertGlobalVariable(global_val);
  } else if (is_constant(node)) {
    Value *right = gen_expression(info, dec_val);
    GlobalVariable *global_val = new GlobalVariable(
        get_llvm_type(info, node->type), true, GlobalValue::CommonLinkage,
        (Constant *)right, var_name->token->value);
    info->module.insertGlobalVariable(global_val);
  }
  // if not constant handle this case later

  return nullptr;
}

*/

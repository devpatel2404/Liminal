#include "../parser/parser.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/IR/Value.h"
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Verifier.h>
#include <string>
#include <string_view>

#ifndef UTIL_H
#define UTIL_H

using namespace llvm;

typedef struct GenInfo {
  LLVMContext context;
  Module module;
  IRBuilder<> builder;
  std::vector<std::unordered_map<std::string_view, Value *>> variables;
  FunctionPassManager fpm;
  FunctionAnalysisManager fam;
  ModuleAnalysisManager mam;

  GenInfo() : context(), module("module_name", context), builder(context) {}
} GenInfo;

Value *log_error(const char *str);                     //
Value *find_value(GenInfo *info, std::string name);    //
Type *get_llvm_type(GenInfo *info, LiminalTypes type); //
Type *get_element_type(GenInfo *info, LiminalTypes type);
TokenType remove_eq(TokenType type);
// bool is_constant(ASTNode *node); //
int get_operator_type(TokenType op_type);
/*
Value *cast_value(GenInfo *info, Value *val, LiminalTypes val_lim_type,
                  Type *nw_type, LiminalTypes nw_lim_type);
*/
Value *cast_value(GenInfo *info, Value *val, LiminalTypes val_lim_type,
                  LiminalTypes nw_lim_type);

#endif

#include "../parser/parser.h"
#include "./codegen_expressions.h"
#include "./codegen_utils.h"
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Verifier.h>

#ifndef STATEMENTS_H
#define STATEMENTS_H

using namespace llvm;

Value *gen_statement(GenInfo *info, ASTNode *node, Function *func);
BasicBlock *gen_block(GenInfo *info, ASTNode *node, Function *func);
Value *gen_declaration(GenInfo *info, ASTNode *node);
Value *gen_if(GenInfo *info, ASTNode *node);
Value *gen_return(GenInfo *info, ASTNode *node);

#endif

#include "../parser/parser.h"
#include "./codegen_expressions.h"
#include "./codegen_statements.h"
#include "./codegen_utils.h"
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

#ifndef GENERATOR_H
#define GENERATOR_H

using namespace llvm;

// replace the uppercase variables with the lower case ones

Value *code_gen(ASTNode *node);
Function *gen_function_proto(GenInfo *info, ASTNode *node);
Function *gen_function(GenInfo *info, ASTNode *node);
GlobalVariable *gen_global(GenInfo *info, ASTNode *node);

// improve when i add more types

#endif

#include "../parser/parser.h"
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

#ifndef EXPRESSION_H
#define EXPRESSION_H

using namespace llvm;

Value *gen_binary(GenInfo *info, ASTNode *node);
Value *gen_unary(GenInfo *info, ASTNode *node);
Value *gen_assignment(GenInfo *info, ASTNode *node);
Value *gen_compound_assignment(GenInfo *info, ASTNode *node);
Value *gen_function_call(GenInfo *info, ASTNode *node);

/*
Value *gen_binary_operation(GenInfo *info, Value *lhs, Types lhs_type,
                            TokenType op_type, Value *rhs, Types rhs_type,
                            Type *best, Types best_type);
Value *gen_unary_operation(GenInfo *info, Value *lhs, Types lhs_type,
                           TokenType op_type, Type *best, Types cast_type);
*/

Value *gen_arithmetic_op(GenInfo *info, Value *left, Value *right,
                         TokenType op_type, LiminalTypes type);
Value *gen_comparison_op(GenInfo *info, Value *left, Value *right,
                         TokenType op_type, LiminalTypes type);
Value *gen_logical_op(GenInfo *info, Value *left, Value *right,
                      TokenType op_type, LiminalTypes type);
Value *gen_bitwise_op(GenInfo *info, Value *left, Value *right,
                      TokenType op_type, LiminalTypes type);

Value *gen_binary_operation(GenInfo *info, Value *lhs, TokenType op_type,
                            Value *rhs, LiminalTypes type);
Value *gen_unary_operation(GenInfo *info, Value *lhs, TokenType op_type,
                           Type *best, LiminalTypes type);

Value *gen_expression(GenInfo *info, ASTNode *node);
Constant *gen_type_literal(GenInfo *info, ASTNode *node);
Constant *gen_literal(GenInfo *info, ASTNode *node);
Value *gen_identifier(GenInfo *info, ASTNode *node);
Value *gen_identifier_val(GenInfo *info, ASTNode *node);
Value *gen_identifier_all(GenInfo *info, ASTNode *node);
Value *gen_array_literal(GenInfo *info, ASTNode *node);

#endif

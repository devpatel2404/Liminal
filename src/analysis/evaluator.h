#include "../general/stack.h"
#include "../lexer/Lexer.h"
#include "../parser/parser.h"
#include "./semantic_utils.h"
#include <stdint.h>

#ifndef LIMINAL_EVALUATOR_H
#define LIMINAL_EVALUATOR_H

#ifdef __cplusplus
extern "C" {
#endif

ConstantNode evaluate(ArenaAlloc *alloc, Diagnostic *diagnostic, ASTNode *node);

ConstantNode evaluate_binary(ArenaAlloc *alloc, Diagnostic *diagnostic,
                             ASTNode *bin);

ConstantNode evaluate_unary(ArenaAlloc *alloc, Diagnostic *diagnostic,
                            ASTNode *unary);

ConstantNode evaluate_integer(ArenaAlloc *alloc, Diagnostic *diagnostic,
                              ASTNode *binary, ConstantNode left,
                              ConstantNode right, TokenType operator,
                              uint8_t size);
ConstantNode evaluate_unsigned_integer(ArenaAlloc *alloc,
                                       Diagnostic *diagnostic, ASTNode *binary,
                                       ConstantNode left, ConstantNode right,
                                       TokenType operator, uint8_t size);
ConstantNode evaluate_boolean(ArenaAlloc *alloc, Diagnostic *diagnostic,
                              ASTNode *binary, ConstantNode left,
                              ConstantNode right, TokenType operator);
ConstantNode evaluate_character(ArenaAlloc *alloc, Diagnostic *diagnostic,
                                ASTNode *binary, ConstantNode left,
                                ConstantNode right, TokenType operator);
ConstantNode evaluate_float(ArenaAlloc *alloc, Diagnostic *diagnostic,
                            ASTNode *binary, ConstantNode left,
                            ConstantNode right, TokenType operator);

#ifdef __cplusplus
}
#endif

#endif

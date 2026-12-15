#include "../general/stack.h"
#include "../lexer/Lexer.h"
#include "../parser/parser.h"
#include "./semantic_utils.h"
#include <stdint.h>

#ifndef LIMINAL_FOLDER_H
#define LIMINAL_FOLDER_H

#ifdef __cplusplus
extern "C" {
#endif

void fold(ArenaAlloc *alloc, Diagnostic *diagnostic, ASTNode *node);

void fold_binary(ArenaAlloc *alloc, Diagnostic *diagnostic, ASTNode *bin);

void fold_unary(ArenaAlloc *alloc, Diagnostic *diagnostic, ASTNode *unary);

// think about changing type
ConstantNode fold_integer(ArenaAlloc *alloc, Diagnostic *diagnostic,
                          ASTNode *binary, ConstantNode left,
                          ConstantNode right, TokenType operator, uint8_t size);
ConstantNode fold_unsigned_integer(ArenaAlloc *alloc, Diagnostic *diagnostic,
                                   ASTNode *binary, ConstantNode left,
                                   ConstantNode right, TokenType operator,
                                   uint8_t size);
ConstantNode fold_boolean(ArenaAlloc *alloc, Diagnostic *diagnostic,
                          ASTNode *binary, ConstantNode left,
                          ConstantNode right, TokenType operator);
ConstantNode fold_character(ArenaAlloc *alloc, Diagnostic *diagnostic,
                            ASTNode *binary, ConstantNode left,
                            ConstantNode right, TokenType operator);
ConstantNode fold_float(ArenaAlloc *alloc, Diagnostic *diagnostic,
                        ASTNode *binary, ConstantNode left, ConstantNode right,
                        TokenType operator);

#ifdef __cplusplus
}
#endif

#endif

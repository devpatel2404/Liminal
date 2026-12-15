#include "../semantic_utils.h"
#include <stddef.h>

#ifndef CAST_EXPRESSION_H
#define CAST_EXPRESSION_H

#ifdef __cplusplus
extern "C" {
#endif

void cast_expression(Analyze *analyzer, ASTNode *node);
void cast_binary_expression(Analyze *analyzer, ASTNode *node);
void cast_unary_expression(Analyze *analyzer, ASTNode *node);
void cast_function_call(Analyze *analyzer, ASTNode *node);
void cast_array_literal(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

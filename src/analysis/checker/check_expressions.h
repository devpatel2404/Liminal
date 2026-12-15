#include "../semantic_utils.h"
#include <stddef.h>

#ifndef CHECK_EXPRESSION_H
#define CHECK_EXPRESSION_H

#ifdef __cplusplus
extern "C" {
#endif

void check_expression(Analyze *analyzer, ASTNode *node);
void check_binary_expression(Analyze *analyzer, ASTNode *node);
void check_unary_expression(Analyze *analyzer, ASTNode *node);
void check_function_call(Analyze *analyzer, ASTNode *node);
void check_array_literal(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

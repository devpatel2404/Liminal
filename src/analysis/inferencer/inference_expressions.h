#include "../../general/checkallocation.h"
#include "../../general/stack.h"
#include "../../parser/parser.h"
#include "../semantic_utils.h"
#include <stddef.h>

#ifndef INFERENCE_EXPRESSION_H
#define INFERENCE_EXPRESSION_H

#ifdef __cplusplus
extern "C" {
#endif

void inference_expression(Analyze *analyzer, ASTNode *node);
void inference_binary_expression(Analyze *analyzer, ASTNode *node);
void inference_unary_expression(Analyze *analyzer, ASTNode *node);
void inference_reference(Analyze *analyzer, ASTNode *node);
void inference_function_call(Analyze *analyzer, ASTNode *node);
void inference_array_literal(Analyze *analyzer, ASTNode *node);
void inference_literal(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

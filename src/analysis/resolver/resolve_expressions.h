#include "../../general/checkallocation.h"
#include "../../general/stack.h"
#include "../../parser/parser.h"
#include "../semantic_utils.h"
#include <stddef.h>

#ifndef RESOLVE_EXPRESSION_H
#define RESOLVE_EXPRESSION_H

#ifdef __cplusplus
extern "C" {
#endif

void resolve_expression(Analyze *analyzer, ASTNode *node);
void resolve_binary_expression(Analyze *analyzer, ASTNode *node);
void resolve_unary_expression(Analyze *analyzer, ASTNode *node);
void resolve_function_call(Analyze *analyzer, ASTNode *node);
void resolve_reference(Analyze *analyzer, ASTNode *node);
void resolve_array_literal(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

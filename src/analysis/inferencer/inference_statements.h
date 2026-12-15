#include "../../general/checkallocation.h"
#include "../../general/stack.h"
#include "../../parser/parser.h"
#include "../semantic_utils.h"
#include "./inference_expressions.h"
#include <stddef.h>

#ifndef INFERENCE_STATEMENT_H
#define INFERENCE_STATEMENT_H

#ifdef __cplusplus
extern "C" {
#endif

void inference_block(Analyze *analyzer, List *stmts);
void inference_statement(Analyze *analyzer, ASTNode *node);
void inference_declaration_statement(Analyze *analyzer, ASTNode *node);
void inference_if_statement(Analyze *analyzer, ASTNode *node);
void inference_return_statement(Analyze *analyzer, ASTNode *node);
void inference_while_loop(Analyze *analyzer, ASTNode *node);
void inference_for_loop(Analyze *analyzer, ASTNode *node);
void inference_switch(Analyze *analyzer, ASTNode *node);
void inference_case(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

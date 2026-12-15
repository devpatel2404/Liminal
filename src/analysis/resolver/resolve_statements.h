#include "../../general/checkallocation.h"
#include "../../general/stack.h"
#include "../../parser/parser.h"
#include "../semantic_utils.h"
#include "./resolve_expressions.h"
#include <stddef.h>

#ifndef RESOLVE_STATEMENT_H
#define RESOLVE_STATEMENT_H

#ifdef __cplusplus
extern "C" {
#endif

void resolve_block(Analyze *analyzer, List *stmts);
void resolve_statement(Analyze *analyzer, ASTNode *node);
void resolve_declaration_statement(Analyze *analyzer, ASTNode *node);
void resolve_if_statement(Analyze *analyzer, ASTNode *node);
void resolve_return_statement(Analyze *analyzer, ASTNode *node);
void resolve_while_loop(Analyze *analyzer, ASTNode *node);
void resolve_for_loop(Analyze *analyzer, ASTNode *node);
void resolve_switch(Analyze *analyzer, ASTNode *node);
void resolve_case(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

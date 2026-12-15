#include "./check_expressions.h"
#include <stddef.h>

#ifndef CHECK_STATEMENT_H
#define CHECK_STATEMENT_H

#ifdef __cplusplus
extern "C" {
#endif

void check_block(Analyze *analyzer, List *stmts);
void check_statement(Analyze *analyzer, ASTNode *node);
void check_declaration_statement(Analyze *analyzer, ASTNode *node);
void check_init_value(Analyze *analyzer, ASTNode *node);
// maybe one more for ndimension
void check_if_statement(Analyze *analyzer, ASTNode *node);
void check_return_statement(Analyze *analyzer, ASTNode *node);
void check_while_loop(Analyze *analyzer, ASTNode *node);
void check_for_loop(Analyze *analyzer, ASTNode *node);
void check_switch(Analyze *analyzer, ASTNode *node);
void check_case(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

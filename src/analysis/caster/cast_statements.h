#include "./cast_expressions.h"
#include <stddef.h>

#ifndef CAST_STATEMENT_H
#define CAST_STATEMENT_H

#ifdef __cplusplus
extern "C" {
#endif

void cast_block(Analyze *analyzer, ASTNode *node);
void cast_statement(Analyze *analyzer, ASTNode *node);
void cast_declaration_statement(Analyze *analyzer, ASTNode *node);
void cast_if_statement(Analyze *analyzer, ASTNode *node);
void cast_return_statement(Analyze *analyzer, ASTNode *node);
void cast_while_loop(Analyze *analyzer, ASTNode *node);
void cast_for_loop(Analyze *analyzer, ASTNode *node);
void cast_switch(Analyze *analyzer, ASTNode *node);
void cast_case(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

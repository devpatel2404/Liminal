#include "../diagnostics/diagnostic.h"
#include "../general/arena_alloc.h"
#include "../general/list.h"
#include "../include/ast.h"
#include "../include/token.h"
#include "./parser_util.h"
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#ifndef PARSE_STATEMENTS_H
#define PARSE_STATEMENTS_H

#ifdef __cplusplus
extern "C" {
#endif

ASTNode *parse_compound_statement(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_statement(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_declaration_statement(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_if_statement(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_else_block(ParserContext *cntxt, ASTNode *parent);

ASTNode *parse_for_loop(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_for_iteration(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_while_loop(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_switch(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_case(ParserContext *cntxt, ASTNode *parent);

ASTNode *parse_return_statement(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_expression_statement(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_break(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_continue(ParserContext *cntxt, ASTNode *parent);

#ifdef __cplusplus
}
#endif

#endif

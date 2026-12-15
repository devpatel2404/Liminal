#include "../diagnostics/diagnostic.h"
#include "../general/arena_alloc.h"
#include "../general/list.h"
#include "../include/ast.h"
#include "../include/token.h"
#include "./parser_util.h"
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#ifndef PARSE_EXPRESSIONS_H
#define PARSE_EXPRESSIONS_H

#ifdef __cplusplus
extern "C" {
#endif

ASTNode *parse_expression(ParserContext *cntxt, ASTNode *parent);
ASTNode *pratt_parse(ParserContext *cntxt, size_t min_power, ASTNode *parent);
ASTNode *parse_primary(ParserContext *cntxt, ASTNode *parent);

ASTNode *parse_function_call(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_literal(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_array_literal(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_matrix_literal(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_reference(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_instance(ParserContext *cntxt, ASTNode *parent);

#ifdef __cplusplus
}
#endif

#endif

#include "../diagnostics/diagnostic.h"
#include "../general/arena_alloc.h"
#include "../general/list.h"
#include "../include/ast.h"
#include "../include/token.h"
#include "./parse_statements.h"
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#ifndef PARSER_H
#define PARSER_H

#ifdef __cplusplus
extern "C" {
#endif

ASTNode *parse(ArenaAlloc *alloc, Diagnostic *diagnostic, List *tokens);
ASTNode *parser_driver(ParserContext *cntxt, ASTNode *parent);

ASTNode *parse_function_definition(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_global_declaration(ParserContext *cntxt, ASTNode *parent);

List *parse_parameter_list(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_parameter(ParserContext *cntxt, ASTNode *parent);

ASTNode *parse_type(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_type_field(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_enum(ParserContext *cntxt, ASTNode *parent);
ASTNode *parse_enum_value(ParserContext *cntxt, ASTNode *parent);

#ifdef __cplusplus
}
#endif

#endif

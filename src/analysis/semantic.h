#include "../general/checkallocation.h"
#include "../general/stack.h"
#include "../parser/parser.h"
#include "./semantic_utils.h"
#include <stddef.h>

#ifndef SEMANTIC_ANALYSIS_H
#define SEMANTIC_ANALYSIS_H

#ifdef __cplusplus
extern "C" {
#endif

void analysis(ArenaAlloc *alloc, ASTNode *node, Diagnostic *diagnostic);

void first_pass(Analyze *analyzer, ASTNode *node);

void resolve_type(Analyze *analyzer, ASTNode *node);
void resolve_enum(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

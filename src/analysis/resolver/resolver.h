#include "../../general/checkallocation.h"
#include "../../general/stack.h"
#include "../../parser/parser.h"
#include "../semantic_utils.h"
#include "./resolve_expressions.h"
#include "./resolve_statements.h"
#include <stddef.h>

#ifndef RESOLVER_H
#define RESOLVER_H

#ifdef __cplusplus
extern "C" {
#endif

// driver code for all
void resolver(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

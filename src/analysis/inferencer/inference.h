#include "../../general/checkallocation.h"
#include "../../general/stack.h"
#include "../../parser/parser.h"
#include "../semantic_utils.h"
#include "./inference_expressions.h"
#include "./inference_statements.h"
#include <stddef.h>

#ifndef INFERENCER_H
#define INFERENCER_H

#ifdef __cplusplus
extern "C" {
#endif

void inference(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

#include "../semantic_utils.h"
#include <stddef.h>

#ifndef CHECKER_H
#define CHECKER_H

#ifdef __cplusplus
extern "C" {
#endif

void check(Analyze *analyzer, ASTNode *node);

#ifdef __cplusplus
}
#endif

#endif

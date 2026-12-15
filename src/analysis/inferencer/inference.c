#include "./inference.h"
#include "../../diagnostics/print_output.h"
#include "./inference_statements.h"
#include <stddef.h>
#include <stdio.h>

void inference(Analyze *analyzer, ASTNode *node) {
  List *children = node->as.program.decl;

  for (size_t i = 0; i < children->size; i++) {
    ASTNode *child = get_item(children, i);

    if (child->nodetype == Declaration) {
      if (node->type.dimensions) {
        for (size_t j = 0; j < node->type.dimensions->size; j++) {
          ASTNode *dim = get_item(node->type.dimensions, j);
          inference_expression(analyzer, dim);
        }
      }

      inference_expression(analyzer, child->as.decl.init);
    } else if (child->nodetype == Func) {
      analyzer->current_function = child;
      ASTNode *block = child->as.func.func_block;

      inference_block(analyzer, block->as.block.statements);

      analyzer->current_function = NULL;
    }
  }

  return;
}

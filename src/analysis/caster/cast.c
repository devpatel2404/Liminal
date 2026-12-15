#include "./cast.h"
#include "./cast_expressions.h"
#include "./cast_statements.h"
#include <unistdio.h>

void cast(Analyze *analyzer, ASTNode *node) {
  List *children = node->as.program.decl;
  for (size_t i = 0; i < children->size; i++) {
    ASTNode *child = get_item(children, i);

    if (child->nodetype == Declaration) {
      cast_declaration_statement(analyzer, child);
    } else if (child->nodetype == Func) {
      analyzer->current_function = child;
      cast_block(analyzer, child->as.func.func_block);
      analyzer->current_function = NULL;
    }
  }

  return;
}

#include "./check.h"
#include "../../general/checkallocation.h"
#include "../../general/stack.h"
#include "../../parser/parser.h"
#include "./check_statements.h"
#include <stdint.h>

void check(Analyze *analyzer, ASTNode *node) {
  List *children = node->as.program.decl;

  uint32_t level = 3;

  for (size_t i = 0; i < children->size; i++) {
    ASTNode *child = get_item(children, i);
    if (child->nodetype == TypeCreation) {
      if (level < 3) {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "cannot have type creation after declarations", child->start,
                  child->end, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
      }
    } else if (child->nodetype == EnumCreation) {
      if (level < 3) {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "cannot have enum creation after declarations", child->start,
                  child->end, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
      }
    } else if (child->nodetype == Declaration) {
      if (level < 2) {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "cannot have global declaration after function declarations",
                  child->start, child->end, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
      }

      level = 2;
      check_declaration_statement(analyzer, child);
    } else if (child->nodetype == Func) {
      level = 1;
      analyzer->current_function = child;
      ASTNode *block = child->as.func.func_block;
      check_block(analyzer, block->as.block.statements);
      analyzer->current_function = NULL;
    }
  }

  return;
}

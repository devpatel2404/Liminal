#include "./resolver.h"
#include "../../diagnostics/print_output.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

void resolver(Analyze *analyzer, ASTNode *node) {
  enter_scope(analyzer);
  List *children = node->as.program.decl;
  for (size_t i = 0; i < children->size; i++) {
    ASTNode *child = get_item(children, i);
    if (child->nodetype == Declaration) {
      resolve_declaration_statement(analyzer, child);
    } else if (child->nodetype == Func) {
      List *param_list = child->as.func.param_list;
      ASTNode *block = child->as.func.func_block;

      enter_scope(analyzer);

      uint32_t size = (param_list) ? (uint32_t)param_list->size : 0;
      for (uint32_t idx = 0; idx < size; idx++) {
        ASTNode *parameter = get_item(param_list, idx);
        if (!declare_symbol(analyzer, parameter)) {
          ASTNode *first_def = lookup_symbol(analyzer, parameter, SCOPE_LOCAL);
          if (!first_def) {
            continue;
          }

          diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                    "Redefinition of parameter", parameter->start,
                    parameter->end - 1, first_def->start, first_def->end - 1);
        }
      }

      analyzer->current_function = child;
      resolve_block(analyzer, block->as.block.statements);
      analyzer->current_function = NULL;

      exit_scope(analyzer);
    }
  }

  exit_scope(analyzer);
}

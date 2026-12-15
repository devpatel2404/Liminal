#include "./resolve_statements.h"
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

void resolve_block(Analyze *analyzer, List *stmts) {
  for (size_t i = 0; i < stmts->size; i++) {
    ASTNode *stmt = get_item(stmts, i);
    resolve_statement(analyzer, stmt);
  }
}

void resolve_statement(Analyze *analyzer, ASTNode *node) {
  if (!node) {
    return;
  }

  if (node->nodetype == Error) {
    return;
  }

  if (node->nodetype == Declaration) {
    return resolve_declaration_statement(analyzer, node);
  } else if (node->nodetype == If) {
    return resolve_if_statement(analyzer, node);
  } else if (node->nodetype == Return) {
    return resolve_return_statement(analyzer, node);
  } else if (node->nodetype == ForLoop) {
    return resolve_for_loop(analyzer, node);
  } else if (node->nodetype == WhileLoop) {
    return resolve_while_loop(analyzer, node);
  } else if (node->nodetype == Switch) {
    return resolve_switch(analyzer, node);
  } else if (node->nodetype == Binary || node->nodetype == Unary ||
             node->nodetype == FunctionCall || node->nodetype == Literal ||
             node->nodetype == ArrayLiteral) {
    return resolve_expression(analyzer, node);
  } else {
    return;
  }
}

void resolve_declaration_statement(Analyze *analyzer, ASTNode *node) {
  if (node->type.base == TYPE_USER) {
    UserType *type =
        find_type(analyzer, &(UserType){.name = node->type.name->characters});
    node->type.resolved_type = type;
    if (!type) {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "cannot resolve type", node->start, node->start,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
      node->type.base = TYPE_INVALID;
    }
  }

  if (!declare_symbol(analyzer, node)) {
    ASTNode *first_def = lookup_symbol(analyzer, node, SCOPE_LOCAL);
    if (!first_def) {
      return;
    }

    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
              "Redefinition of identifier", node->start, node->end - 1,
              first_def->start, first_def->end - 1);
  }

  if (node->type.dimensions) {
    for (size_t i = 0; i < node->type.dimensions->size; i++) {
      ASTNode *dim = get_item(node->type.dimensions, i);
      resolve_expression(analyzer, dim);
    }
  }

  ASTNode *init = node->as.decl.init;
  if (!init) {
    return;
  }

  node->as.decl.init = NULL;
  resolve_expression(analyzer, init);
  node->as.decl.init = init;
  return;
}

void resolve_if_statement(Analyze *analyzer, ASTNode *node) {
  ASTNode *condition = node->as.if_stmt.condition;
  ASTNode *if_block = node->as.if_stmt.block;
  ASTNode *optional = node->as.if_stmt.else_part;

  resolve_expression(analyzer, condition);

  if (if_block->nodetype == Error) {
    return;
  } else {
    enter_scope(analyzer);
    resolve_block(analyzer, if_block->as.block.statements);
    exit_scope(analyzer);
  }

  if (optional && optional->nodetype != Error) {
    if (optional->nodetype == If) {
      resolve_if_statement(analyzer, optional);
    } else if (optional->nodetype == ElseBlock) {
      enter_scope(analyzer);
      resolve_block(analyzer, optional->as.block.statements);
      exit_scope(analyzer);
    } else {
      return;
    }
  }
}

void resolve_return_statement(Analyze *analyzer, ASTNode *node) {
  ASTNode *return_val = node->as.ret.return_val;
  if (!return_val) {
    return;
  }

  resolve_expression(analyzer, return_val);
}

void resolve_while_loop(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.while_loop.cond;
  ASTNode *block = node->as.while_loop.block;
  resolve_expression(analyzer, cond);

  if (block->nodetype == Block) {
    enter_scope(analyzer);
    resolve_block(analyzer, block->as.block.statements);
    exit_scope(analyzer);
  }
}

void resolve_for_loop(Analyze *analyzer, ASTNode *node) {
  enter_scope(analyzer);
  List *inits = node->as.for_loop.inits;
  ASTNode *cond = node->as.for_loop.cond;
  List *iteration = node->as.for_loop.iteration;
  ASTNode *block = node->as.for_loop.block;

  for (size_t i = 0; i < inits->size; i++) {
    ASTNode *init = get_item(inits, i);
    if (init->nodetype == Declaration) {
      resolve_declaration_statement(analyzer, init);
    } else if (init->nodetype != Error) {
      resolve_expression(analyzer, init);
    }
  }

  resolve_expression(analyzer, cond);

  for (size_t i = 0; i < iteration->size; i++) {
    ASTNode *iter = get_item(iteration, i);
    resolve_expression(analyzer, iter);
  }

  if (block->nodetype == Block) {
    resolve_block(analyzer, block->as.block.statements);
  }

  exit_scope(analyzer);
}

void resolve_switch(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.switch_stmt.cond;
  List *cases = node->as.switch_stmt.cases;
  ASTNode *dft = node->as.switch_stmt.dft;

  resolve_expression(analyzer, cond);
  for (size_t i = 0; i < cases->size; i++) {
    ASTNode *cs = get_item(cases, i);
    if (cs->nodetype == Case) {
      resolve_case(analyzer, cs);
    } else {
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                "all statements must be in a block", cs->start, cs->end - 1,
                LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    }
  }

  if (dft && dft->nodetype == Block) {
    enter_scope(analyzer);
    resolve_block(analyzer, dft->as.block.statements);
    exit_scope(analyzer);
  }
}

void resolve_case(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.case_stmt.cond;
  ASTNode *block = node->as.case_stmt.block;
  resolve_expression(analyzer, cond);

  if (block && block->nodetype == Block) {
    enter_scope(analyzer);
    resolve_block(analyzer, block->as.block.statements);
    exit_scope(analyzer);
  }
}

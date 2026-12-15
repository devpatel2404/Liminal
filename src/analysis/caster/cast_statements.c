#include "./cast_statements.h"
#include "../../diagnostics/print_output.h"
#include "../../parser/parser_util.h"
#include "./cast_expressions.h"
#include <complex.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

void cast_block(Analyze *analyzer, ASTNode *node) {
  List *statements = node->as.block.statements;
  for (size_t i = 0; i < statements->size; i++) {
    ASTNode *child = get_item(statements, i);
    cast_statement(analyzer, child);
  }
}

void cast_statement(Analyze *analyzer, ASTNode *node) {
  if (node->nodetype == Declaration) {
    return cast_declaration_statement(analyzer, node);
  } else if (node->nodetype == If) {
    return cast_if_statement(analyzer, node);
  } else if (node->nodetype == Return) {
    return cast_return_statement(analyzer, node);
  } else if (node->nodetype == ForLoop) {
    return cast_for_loop(analyzer, node);
  } else if (node->nodetype == WhileLoop) {
    return cast_while_loop(analyzer, node);
  } else if (node->nodetype == Switch) {
    return cast_switch(analyzer, node);
  } else {
    return cast_expression(analyzer, node);
  }
}

void cast_declaration_statement(Analyze *analyzer, ASTNode *node) {
  ASTNode *init = node->as.decl.init;
  if (node->type.dimensions) {
    for (size_t i = 0; i < node->type.dimensions->size; i++) {
      ASTNode *dim = get_item(node->type.dimensions, i);
      cast_expression(analyzer, dim);
    }
  }

  if (init && compare_liminal_types(analyzer->alloc, analyzer->diagnostic,
                                    init->type, node->type) != 0) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type = node->type;
    cast->as.cast.is_explicit = false;
    cast->as.cast.expr = init;
    node->as.decl.init = cast;
  }

  if (node->type.dimensions) {
    for (size_t i = 0; i < node->type.dimensions->size; i++) {
      ASTNode *dim = get_item(node->type.dimensions, i);
      if (dim->type.base != TYPE_INVALID && !is_integer_type(dim->type.base)) {
        ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);

        if (liminal_type_size(dim->type.base) > 32) {
          cast->type.base = TYPE_UINT64;
        } else {
          cast->type.base = TYPE_UINT32;
        }

        cast->as.cast.is_explicit = false;
        cast->as.cast.expr = dim;
        replace_item(node->type.dimensions, i, cast);
      }
    }
  }
}

void cast_if_statement(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.if_stmt.condition;
  ASTNode *block = node->as.if_stmt.block;

  if (cond->type.base != TYPE_BOOLEAN && cond->type.base != TYPE_INVALID) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type.base = TYPE_BOOLEAN;
    cast->as.cast.is_explicit = false;
    cast->as.cast.expr = cond;
    node->as.if_stmt.condition = cast;
  }

  cast_block(analyzer, block);

  if (!node->as.if_stmt.else_part) {
    return;
  }

  ASTNode *else_part = node->as.if_stmt.else_part;
  if (else_part->nodetype == If) {
    return cast_if_statement(analyzer, else_part);
  } else if (else_part->nodetype == Block) {
    return cast_block(analyzer, else_part);
  }
}

void cast_return_statement(Analyze *analyzer, ASTNode *node) {
  if (node->type.base == TYPE_VOID || node->type.base == TYPE_INVALID) {
    return;
  }

  ASTNode *child = node->as.ret.return_val;
  if (compare_liminal_types(analyzer->alloc, analyzer->diagnostic, child->type,
                            analyzer->current_function->type) != 0) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type = analyzer->current_function->type;
    cast->as.cast.expr = child;
    cast->as.cast.is_explicit = false;
    node->as.ret.return_val = cast;
  }
}

void cast_while_loop(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.while_loop.cond;
  ASTNode *block = node->as.while_loop.block;

  if (cond->type.base != TYPE_BOOLEAN && cond->type.base != TYPE_INVALID) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type.base = TYPE_BOOLEAN;
    cast->as.cast.is_explicit = false;
    cast->as.cast.expr = cond;
    node->as.while_loop.cond = cast;
  }

  cast_block(analyzer, block);
}

void cast_for_loop(Analyze *analyzer, ASTNode *node) {
  List *inits = node->as.for_loop.inits;
  ASTNode *cond = node->as.for_loop.cond;
  List *iteration = node->as.for_loop.iteration;
  ASTNode *block = node->as.for_loop.block;

  for (size_t i = 0; i < inits->size; i++) {
    ASTNode *init = get_item(inits, i);
    if (init->nodetype == Declaration) {
      cast_declaration_statement(analyzer, init);
    } else {
      cast_expression(analyzer, init);
    }
  }

  if (cond->type.base != TYPE_BOOLEAN && cond->type.base != TYPE_INVALID) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type.base = TYPE_BOOLEAN;
    cast->as.cast.is_explicit = false;
    cast->as.cast.expr = cond;
    node->as.for_loop.cond = cast;
  }

  for (size_t i = 0; i < iteration->size; i++) {
    ASTNode *iter = get_item(iteration, i);
    cast_expression(analyzer, iter);
  }

  if (block->nodetype == Block) {
    cast_block(analyzer, block);
  }
}

void cast_switch(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.switch_stmt.cond;
  List *cases = node->as.switch_stmt.cases;
  ASTNode *dft = node->as.switch_stmt.dft;

  if (cond->type.base == TYPE_CHARACTER) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type.base = TYPE_UINT32;
    cast->as.cast.is_explicit = false;
    cast->as.cast.expr = cond;
    node->as.switch_stmt.cond = cast;
  }

  if (cond->type.base == TYPE_BOOLEAN) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type.base = TYPE_INT32;
    cast->as.cast.is_explicit = false;
    cast->as.cast.expr = cond;
    node->as.switch_stmt.cond = cast;
  }

  for (size_t i = 0; i < cases->size; i++) {
    ASTNode *cs = get_item(cases, i);
    if (cs->nodetype == Case) {
      cast_case(analyzer, cs);
    }
  }

  if (dft && dft->nodetype == Block) {
    cast_block(analyzer, dft);
  }
}

void cast_case(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.case_stmt.cond;
  ASTNode *block = node->as.case_stmt.block;

  if (cond->type.base == TYPE_CHARACTER) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type.base = TYPE_UINT32;
    cast->as.cast.is_explicit = false;
    cast->as.cast.expr = cond;
    node->as.case_stmt.cond = cast;
  }

  if (cond->type.base == TYPE_BOOLEAN) {
    ASTNode *cast = make_typed_node(analyzer->alloc, Cast, node);
    cast->type.base = TYPE_INT32;
    cast->as.cast.is_explicit = false;
    cast->as.cast.expr = cond;
    node->as.case_stmt.cond = cast;
  }

  if (block->nodetype == Block) {
    cast_block(analyzer, block);
  }
}

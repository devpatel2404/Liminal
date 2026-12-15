#include "./check_statements.h"
#include "../../diagnostics/diagnostic_helper.h"
#include "../../general/checkallocation.h"
#include "../../include/limits.h"
#include "../../parser/parser.h"
#include "../../parser/parser_util.h"
#include "../evaluator.h"
#include "../folder.h"
#include <nl_types.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

void check_block(Analyze *analyzer, List *stmts) {
  if (!stmts) {
    return;
  }

  for (size_t i = 0; i < stmts->size; i++) {
    ASTNode *child = get_item(stmts, i);
    check_statement(analyzer, child);
  }
}

void check_statement(Analyze *analyzer, ASTNode *node) {
  if (!node) {
    return;
  }

  if (node->nodetype == Declaration) {
    return check_declaration_statement(analyzer, node);
  } else if (node->nodetype == If) {
    return check_if_statement(analyzer, node);
  } else if (node->nodetype == Return) {
    return check_return_statement(analyzer, node);
  } else if (node->nodetype == ForLoop) {
    return check_for_loop(analyzer, node);
  } else if (node->nodetype == WhileLoop) {
    return check_while_loop(analyzer, node);
  } else if (node->nodetype == Switch) {
    return check_switch(analyzer, node);
  } else {
    return check_expression(analyzer, node);
  }
}

void check_declaration_statement(Analyze *analyzer, ASTNode *node) {
  if (!has_flag(&node->as.decl.flags, USED_FLAG)) {
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_WARNING,
              "unused variable", node->start, node->as.decl.name->end - 1,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
  }

  if (node->type.dimensions && node->type.dimensions->size > 0) {
    for (size_t i = 0; i < node->type.dimensions->size; i++) {
      ASTNode *dim = get_item(node->type.dimensions, i);
      if (!dim && !has_flag(&node->as.decl.flags, INLINE_INIT_FLAG)) {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "array declaration needs a size or initalizer", node->start,
                  node->end - 1, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
        break;
      }

      if (!dim) {
        continue;
      }

      check_expression(analyzer, dim);
      if (dim->type.base == TYPE_STRING || dim->type.base == TYPE_FP64 ||
          dim->type.base == TYPE_INVALID || dim->type.dimensions != NULL) {
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                  "array size must be specified in integer type", dim->start,
                  dim->end - 1, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
      }

      if (is_node_constant(dim) && is_type_signed(dim->type.base)) {
        ConstantNode cols_val =
            evaluate(analyzer->alloc, analyzer->diagnostic, node);
        int64_t val = get_signed_value(cols_val, dim->type);
        if (val < 0) {
          diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
                    "dimension length needs to be >= 0", dim->start,
                    dim->end - 1, LIMINAL_INVALID_POSITION,
                    LIMINAL_INVALID_POSITION);
        }
      }
    }

    // need something to check ndimension checking
    // recursive function given a type and a size to meet ?
    // if no size just have a sentinel
    // have larger than expected size
    // and implicit casts
    return;
  }

  if (node->as.decl.init && has_flag(&node->as.decl.flags, INLINE_INIT_FLAG)) {
    ASTNode *init = node->as.decl.init;
    check_expression(analyzer, init);
    if (!check_assignment(analyzer, node->type, init->type)) {
      char *msg = make_mismatch_msg(
          analyzer->alloc, make_type_string(analyzer->alloc, init->type),
          make_type_string(analyzer->alloc, node->type));
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR, msg,
                init->start, init->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      return;
    }

    if (node->type.base == TYPE_STRING) {
      return;
    }

    if (is_node_constant(init) && init->type.depth == 0) {
      ConstantNode init_val =
          evaluate(analyzer->alloc, analyzer->diagnostic, init);
      check_value(analyzer, init->type, &init_val, node->type, init->start,
                  init->end);
    } else {
      check_type(analyzer, init->type, node->type, init->start, init->end);
    }
  }
}

void check_if_statement(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.if_stmt.condition;
  ASTNode *if_block = node->as.if_stmt.block;
  ASTNode *optional = node->as.if_stmt.else_part;

  check_expression(analyzer, cond);
  LiminalType liminal_boolean =
      (LiminalType){TYPE_BOOLEAN, 0, NULL, NULL, NULL};
  if (!check_assignment(analyzer, cond->type, liminal_boolean)) {
    char *msg = make_mismatch_msg(
        analyzer->alloc, make_type_string(analyzer->alloc, cond->type),
        make_type_string(analyzer->alloc, liminal_boolean));
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR, msg,
              cond->start, cond->end - 1, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
    cond->type.base = TYPE_INVALID;
  }

  if (if_block) {
    check_block(analyzer, if_block->as.block.statements);
  }

  if (!optional) {
    return;
  }

  if (optional->nodetype == If) {
    check_if_statement(analyzer, optional);
  } else if (optional->nodetype == ElseBlock) {
    check_block(analyzer, optional->as.block.statements);
  }
}

void check_return_statement(Analyze *analyzer, ASTNode *node) {
  ASTNode *ret_node = node->as.ret.return_val;
  LiminalType ret_type =
      (ret_node) ? ret_node->type : (LiminalType){.base = TYPE_VOID};
  LiminalType func_type = analyzer->current_function->type;

  // change for void to expected a value of type x
  if (!check_assignment(analyzer, func_type, ret_type)) {
    char *msg = make_mismatch_msg(analyzer->alloc,
                                  make_type_string(analyzer->alloc, func_type),
                                  make_type_string(analyzer->alloc, ret_type));
    uint32_t start = (ret_node) ? ret_node->start : node->end - 1;
    uint32_t end = (ret_node) ? ret_node->end - 1 : node->end - 1;
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR, msg, start,
              end, LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    node->type.base = TYPE_INVALID;
  } else {
    if (is_node_constant(ret_node)) {
      ConstantNode val =
          evaluate(analyzer->alloc, analyzer->diagnostic, ret_node);
      check_value(analyzer, ret_type, &val, func_type, ret_node->start,
                  ret_node->end);
    } else {
      check_type(analyzer, ret_type, func_type, ret_node->start, ret_node->end);
    }
    node->type = ret_type;
  }
}

void check_while_loop(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.while_loop.cond;
  ASTNode *block = node->as.while_loop.block;

  check_expression(analyzer, cond);
  LiminalType liminal_boolean =
      (LiminalType){TYPE_BOOLEAN, 0, NULL, NULL, NULL};

  if (!check_assignment(analyzer, cond->type, liminal_boolean)) {
    char *msg = make_mismatch_msg(
        analyzer->alloc, make_type_string(analyzer->alloc, cond->type),
        make_type_string(analyzer->alloc, liminal_boolean));
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR, msg,
              cond->start, cond->end - 1, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
    cond->type.base = TYPE_INVALID;
  }

  if (block->nodetype == Block) {
    check_block(analyzer, block->as.block.statements);
  }
}

void check_for_loop(Analyze *analyzer, ASTNode *node) {
  List *inits = node->as.for_loop.inits;
  ASTNode *cond = node->as.for_loop.cond;
  List *iteration = node->as.for_loop.iteration;
  ASTNode *block = node->as.for_loop.block;

  for (size_t i = 0; i < inits->size; i++) {
    ASTNode *init = get_item(inits, i);
    if (init->nodetype == Declaration) {
      check_declaration_statement(analyzer, init);
    } else {
      check_expression(analyzer, init);
    }
  }

  check_expression(analyzer, cond);
  LiminalType liminal_boolean =
      (LiminalType){TYPE_BOOLEAN, 0, NULL, NULL, NULL};
  if (!check_assignment(analyzer, cond->type, liminal_boolean)) {
    char *msg = make_mismatch_msg(
        analyzer->alloc, make_type_string(analyzer->alloc, cond->type),
        make_type_string(analyzer->alloc, liminal_boolean));
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR, msg,
              cond->start, cond->end - 1, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
    cond->type.base = TYPE_INVALID;
  }

  for (size_t i = 0; i < iteration->size; i++) {
    ASTNode *iter = get_item(iteration, i);
    check_expression(analyzer, iter);
  }

  if (block->nodetype == Block) {
    check_block(analyzer, block->as.block.statements);
  }
}

void check_switch(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.switch_stmt.cond;
  List *cases = node->as.switch_stmt.cases;
  ASTNode *dft = node->as.switch_stmt.dft;

  check_expression(analyzer, cond);
  if (!is_integer_type(cond->type.base)) {
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
              "switch condition must be numeric", cond->start, cond->end - 1,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    cond->type.base = TYPE_INVALID;
  }

  for (size_t i = 0; i < cases->size; i++) {
    ASTNode *cs = get_item(cases, i);
    if (cs->nodetype == Case) {
      check_case(analyzer, cs);
    }
  }

  if (dft && dft->nodetype == Block) {
    check_block(analyzer, dft->as.block.statements);
  }
}

void check_case(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.case_stmt.cond;
  ASTNode *block = node->as.case_stmt.block;

  check_expression(analyzer, cond);
  if (!is_integer_type(cond->type.base)) {
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_ERROR,
              "cases condition must be numeric", cond->start, cond->end - 1,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    cond->type.base = TYPE_INVALID;
  }

  if (block->nodetype == Block) {
    check_block(analyzer, block->as.block.statements);
  }
}

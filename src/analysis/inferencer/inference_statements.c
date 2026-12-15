#include "./inference_statements.h"
#include "../../diagnostics/print_output.h"
#include "../../parser/parser_util.h"

void inference_block(Analyze *analyzer, List *stmts) {
  for (size_t i = 0; i < stmts->size; i++) {
    ASTNode *child = get_item(stmts, i);

    inference_statement(analyzer, child);
  }
}

void inference_statement(Analyze *analyzer, ASTNode *node) {
  if (node->nodetype == Declaration) {
    return inference_declaration_statement(analyzer, node);
  } else if (node->nodetype == If) {
    return inference_if_statement(analyzer, node);
  } else if (node->nodetype == Return) {
    return inference_return_statement(analyzer, node);
  } else if (node->nodetype == ForLoop) {
    return inference_for_loop(analyzer, node);
  } else if (node->nodetype == WhileLoop) {
    return inference_while_loop(analyzer, node);
  } else if (node->nodetype == Switch) {
    return inference_switch(analyzer, node);
  } else {
    return inference_expression(analyzer, node);
  }
}

void inference_declaration_statement(Analyze *analyzer, ASTNode *node) {
  if (node->type.dimensions) {
    for (size_t i = 0; i < node->type.dimensions->size; i++) {
      ASTNode *dim = get_item(node->type.dimensions, i);
      inference_expression(analyzer, dim);
    }
  }

  inference_expression(analyzer, node->as.decl.init);
  if (has_flag(&node->as.decl.flags, CONSTANT_VALUE_FLAG)) {
    if (!is_node_constant(node->as.decl.init)) {
      clear_flag(&node->as.decl.flags, CONSTANT_VALUE_FLAG);
    }
  }
}

void inference_if_statement(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.if_stmt.condition;
  ASTNode *if_block = node->as.if_stmt.block;
  ASTNode *else_op = node->as.if_stmt.else_part;

  inference_expression(analyzer, cond);
  inference_block(analyzer, (if_block) ? if_block->as.block.statements : NULL);

  if (else_op && else_op->nodetype == ElseBlock) {
    inference_block(analyzer, else_op->as.block.statements);
  } else if (else_op && else_op->nodetype == If) {
    inference_if_statement(analyzer, else_op);
  }
}

void inference_return_statement(Analyze *analyzer, ASTNode *node) {
  ASTNode *return_val = node->as.ret.return_val;
  if (return_val) {
    inference_expression(analyzer, return_val);
    node->type = return_val->type;
  }
}

void inference_while_loop(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.while_loop.cond;
  ASTNode *block = node->as.while_loop.block;
  inference_expression(analyzer, cond);
  inference_block(analyzer, block->as.block.statements);
}

void inference_for_loop(Analyze *analyzer, ASTNode *node) {
  List *inits = node->as.for_loop.inits;
  ASTNode *cond = node->as.for_loop.cond;
  List *iteration = node->as.for_loop.iteration;
  ASTNode *block = node->as.for_loop.block;

  for (size_t i = 0; i < inits->size; i++) {
    ASTNode *init = get_item(inits, i);
    if (init->nodetype == Declaration) {
      inference_declaration_statement(analyzer, init);
    } else {
      inference_expression(analyzer, init);
    }
  }

  inference_expression(analyzer, cond);

  for (size_t i = 0; i < iteration->size; i++) {
    ASTNode *iter = get_item(iteration, i);
    inference_expression(analyzer, iter);
  }

  if (block->nodetype == Block) {
    inference_block(analyzer, block->as.block.statements);
  }
}

void inference_switch(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.switch_stmt.cond;
  List *cases = node->as.switch_stmt.cases;
  ASTNode *dft = node->as.switch_stmt.dft;

  inference_expression(analyzer, cond);
  for (size_t i = 0; i < cases->size; i++) {
    ASTNode *cs = get_item(cases, i);
    if (cs->nodetype == Case) {
      inference_case(analyzer, cs);
    }
  }

  if (dft && dft->nodetype == Block) {
    inference_block(analyzer, dft->as.block.statements);
  }
}

void inference_case(Analyze *analyzer, ASTNode *node) {
  ASTNode *cond = node->as.case_stmt.cond;
  ASTNode *block = node->as.case_stmt.block;
  inference_expression(analyzer, cond);
  inference_block(analyzer, block->as.block.statements);
}

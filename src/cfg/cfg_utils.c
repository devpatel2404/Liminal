#include "./cfg_utils.h"
#include "../analysis/semantic_utils.h"
#include "../parser/parser_util.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *edge_type_str(Edge *edge) {
  if (!edge) {
    return "(no edge)";
  }

  switch (edge->type) {
  case EDGE_NORMAL:
    return "normal";
  case EDGE_TRUE:
    return "true";
  case EDGE_FALSE:
    return "false";
  case EDGE_CASE:
    return "case";
  case EDGE_DEFAULT:
    return "default";
  }

  return "(idk)";
}

const char *term_type_str(BBlock *blk) {
  if (!blk) {
    return "(no block)";
  }

  switch (blk->type) {
  case TERM_NONE:
    return "fallthrough";
  case TERM_BRANCH:
    return "branch";
  case TERM_JUMP:
    return "jump";
  case TERM_RETURN:
    return "return";
  case TERM_SWITCH:
    return "switch";
  }

  return "(idk)";
}

int64_t find_id(List *list, BID bid) {
  if (!list || !list->data) {
    return -1;
  }

  for (size_t i = 0; i < list->size; i++) {
    BBlock *blk = get_item(list, i);
    if (!blk) {
      continue;
    }

    if (blk->id == bid) {
      return (bid);
    }
  }

  return 0;
}

bool DFS_returns(ArenaAlloc *alloc, BBlock *start, List *visited_list) {
  if (!start) {
    return false;
  }

  if (visited(visited_list, start->id)) {
    return true;
  }

  if (start->terminator && start->terminator->nodetype == Return) {
    return true;
  }

  insert_item(alloc, visited_list, start);

  if (!start->out_edges || start->out_edges->size == 0) {
    return false;
  }

  for (size_t i = 0; i < start->out_edges->size; i++) {
    Edge *out = get_item(start->out_edges, i);

    if (!DFS_returns(alloc, out->dst, visited_list)) {
      return false;
    }
  }

  return true;
}

void postorder(ArenaAlloc *alloc, BBlock *start, List *visited_list,
               List *seen_list) {
  if (!start || visited(visited_list, start->id) ||
      visited(seen_list, start->id)) {
    return;
  }

  insert_item(alloc, seen_list, start);
  if (start->out_edges && start->out_edges->size > 0) {
    for (size_t i = 0; i < start->out_edges->size; i++) {
      Edge *out = get_item(start->out_edges, i);
      postorder(alloc, out->dst, visited_list, seen_list);
    }
  }

  insert_item(alloc, visited_list, start);
  return;
}

bool visited(List *list, BID bid) {
  if (!list) {
    return false;
  }

  for (size_t i = 0; i < list->size; i++) {
    BBlock *blk = get_item(list, i);
    if (!blk) {
      continue;
    }

    if (blk->id == bid) {
      return true;
    }
  }

  return false;
}

BBlock *intersect(BBlock *a, BBlock *b, List *list) {
  if (!list || !b || !a) {
    return NULL;
  }

  while (a && b && a->id != b->id) {
    int64_t a_idx = find_id(list, a->id), b_idx = find_id(list, b->id);
    if (a_idx > b_idx) {
      a = a->idom;
    } else {
      b = b->idom;
    }
  }

  if (!a || !b) {
    return NULL;
  }

  return a;
}

VariableDefinitions *get_variable(List *var_defs, ASTNode *node) {
  if (!var_defs || !var_defs->data) {
    return NULL;
  }

  for (size_t i = 0; i < var_defs->size; i++) {
    VariableDefinitions *def = get_item(var_defs, i);
    if (!def) {
      continue;
    }

    if (def->node == node) {
      return def;
    }
  }

  return NULL;
}

bool contains_variable(List *var_defs, ASTNode *node) {
  if (!var_defs || !var_defs->data) {
    return false;
  }

  for (size_t i = 0; i < var_defs->size; i++) {
    VariableDefinitions *def = get_item(var_defs, i);
    if (!def) {
      continue;
    }

    if (def->node == node) {
      return true;
    }
  }

  return false;
}

bool contains_phi(BBlock *blk, ASTNode *node) {
  if (!blk || !blk->stmts || blk->stmts->size == 0) {
    return false;
  }

  for (size_t i = 0; i < blk->stmts->size; i++) {
    ASTNode *stmt = get_item(blk->stmts, i);
    if (stmt->nodetype != Phi) {
      break;
    }

    if (stmt->as.phi.node == node) {
      return true;
    }
  }

  return false;
}

bool contains_bblock(List *blocks, BBlock *blk) {
  if (!blocks) {
    return false;
  }

  for (size_t i = 0; i < blocks->size; i++) {
    BBlock *l_blk = get_item(blocks, i);
    if (l_blk == NULL) {
      continue;
    }

    if (l_blk->id == blk->id) {
      return true;
    }
  }

  return false;
}

bool is_assignment(ASTNode *node) {
  if (node->nodetype == Declaration) {
    return true;
  }

  if (node->nodetype == Binary && is_assign_op(node->as.binary.op->type)) {
    return true;
  }

  if (node->nodetype == Unary &&
      (node->as.unary.op->type == TOKEN_PLUSPLUS ||
       node->as.unary.op->type == TOKEN_MINUSMINUS)) {
    return true;
  }

  return false;
}

// handle more complex cases
void search_for_defs(ArenaAlloc *alloc, ASTNode *node, List *variables,
                     BBlock *block) {
  if (node && node->nodetype == Declaration) {
    VariableDefinitions *def = arena_malloc(alloc, sizeof(VariableDefinitions));

    def->blocks = create_list(alloc, 5);
    def->phi_blocks = create_list(alloc, 5);
    def->node = node;
    insert_item(alloc, def->blocks, block);
    insert_item(alloc, variables, def);
    search_for_defs(alloc, node->as.decl.init, variables, block);
  } else if (node && node->nodetype == Binary) {
    if (is_assignment(node) &&
        contains_variable(variables, node->as.binary.left->as.ref.dec_node)) {
      VariableDefinitions *def =
          get_variable(variables, node->as.binary.left->as.ref.dec_node);
      if (def && !contains_bblock(def->blocks, block)) {
        insert_item(alloc, def->blocks, block);
      }
    }
    search_for_defs(alloc, node->as.binary.left, variables, block);
    search_for_defs(alloc, node->as.binary.right, variables, block);
  } else if (node && node->nodetype == Unary) {
    if (is_assignment(node) &&
        contains_variable(variables, node->as.unary.operand->as.ref.dec_node)) {
      VariableDefinitions *def =
          get_variable(variables, node->as.unary.operand->as.ref.dec_node);
      if (def && !contains_bblock(def->blocks, block)) {
        insert_item(alloc, def->blocks, block);
      }
    } else {
      search_for_defs(alloc, node->as.unary.operand, variables, block);
    }
  } else if (node && node->nodetype == FunctionCall) {
    List *args = node->as.func_call.arguments;
    if (!args || !args->data) {
      return;
    }

    for (size_t i = 0; i < args->size; i++) {
      ASTNode *arg = get_item(args, i);
      search_for_defs(alloc, arg, variables, block);
    }
  } else if (node && node->nodetype == Return) {
    search_for_defs(alloc, node->as.ret.return_val, variables, block);
  } else {
    return;
  }
}

bool search_for_def(BBlock *block, ASTNode *node) {
  if (!block || !block->stmts) {
    return false;
  }

  for (size_t i = 0; i < block->stmts->size; i++) {
    ASTNode *stmt = get_item(block->stmts, i);
    if (search_for_def_helper(stmt, node)) {
      return true;
    }
  }

  return false;
}

// handle more complex situtations
bool search_for_def_helper(ASTNode *stmt, ASTNode *node) {
  if (stmt && stmt->nodetype == Declaration) {
    if (stmt == node) {
      return true;
    }

    return false;
  } else if (stmt && stmt->nodetype == Binary) {
    if (is_assignment(stmt) && stmt->as.binary.left == node) {
      return true;
    }

    return search_for_def_helper(stmt->as.binary.left, node) ||
           search_for_def_helper(stmt->as.binary.right, node);
  } else if (stmt && stmt->nodetype == Unary) {
    if (is_assignment(stmt) && node == stmt->as.unary.operand) {
      return true;
    } else {
      return search_for_def_helper(node->as.unary.operand, node);
    }
  } else if (stmt && stmt->nodetype == FunctionCall) {
    List *args = node->as.func_call.arguments;
    if (!args || !args->data) {
      return false;
    }

    for (size_t i = 0; i < args->size; i++) {
      ASTNode *arg = get_item(args, i);
      if (search_for_def_helper(arg, node)) {
        return true;
      }
    }

    return false;
  } else if (stmt && stmt->nodetype == Return) {
    return search_for_def_helper(stmt->as.ret.return_val, node);
  } else if (stmt && stmt->nodetype == Cast) {
    return search_for_def_helper(stmt->as.cast.expr, node);
  } else if (stmt && stmt->nodetype == ArrayLiteral) {
    List *elems = stmt->as.arr_lit.elements;
    if (!elems || !elems->data) {
      return false;
    }

    for (size_t i = 0; i < elems->size; i++) {
      ASTNode *elem = get_item(elems, i);
      if (search_for_def_helper(elem, node)) {
        return true;
      }
    }

    return false;
  } else {
    return false;
  }
}

void insert_phi(ArenaAlloc *alloc, BBlock *block, ASTNode *node) {
  if (!block || !block->stmts) {
    return;
  }

  if (block->stmts) {
    for (size_t i = 0; i < block->stmts->size; i++) {
      ASTNode *child = get_item(block->stmts, i);
      if (child->nodetype != Phi) {
        break;
      }

      if (child->as.phi.node == node) {
        return;
      }
    }
  }

  ASTNode *phi = make_typed_node(alloc, Phi, NULL);
  phi->as.phi.node = node;
  phi->as.phi.value = NULL;
  phi->as.phi.merge_vals = create_list(alloc, 4);
  push_item(alloc, block->stmts, phi);
}

SSAValue *add_variable(ArenaAlloc *alloc, List *vars, ASTNode *node) {
  if (!vars || !vars->data) {
    return NULL;
  }

  for (size_t i = 0; i < vars->size; i++) {
    SSAVariables *var = get_item(vars, i);
    if (!var || var->dec != node) {
      continue;
    }

    SSAValue *val = arena_malloc(alloc, sizeof(SSAValue));
    val->dec = node;
    val->version = var->version++;
    val->llvm_value = NULL;
    insert_item(alloc, var->stack, val);
    return val;
  }

  SSAVariables *var = arena_malloc(alloc, sizeof(SSAVariables));
  var->stack = create_list(alloc, 10);
  var->dec = node;
  var->version = 0;
  insert_item(alloc, vars, var);
  SSAValue *val = arena_malloc(alloc, sizeof(SSAValue));
  val->dec = node;
  val->version = var->version++;
  insert_item(alloc, var->stack, val);
  return val;
}

SSAValue *get_ssa_variable(List *vars, ASTNode *node) {
  if (!vars || !vars->data) {
    return NULL;
  }

  for (size_t i = 0; i < vars->size; i++) {
    SSAVariables *var = get_item(vars, i);
    if (!var || var->dec != node) {
      continue;
    }

    SSAValue *val = peek_back(var->stack);
    return val;
  }

  return NULL;
}

// this needs to be better
void rename_variables(ArenaAlloc *alloc, List *vars, ASTNode *node) {
  if (!node) {
    return;
  }

  if (node->nodetype == Declaration) {
    add_variable(alloc, vars, node);
    rename_variables(alloc, vars, node->as.decl.init);
    if (node->type.dimensions) {
      for (size_t i = 0; i < node->type.dimensions->size; i++) {
        ASTNode *dim = get_item(node->type.dimensions, i);
        rename_variables(alloc, vars, dim);
      }
    }
  } else if (node->nodetype == Binary) {
    rename_variables(alloc, vars, node->as.binary.right);
    if (is_assign_op(node->as.binary.op->type)) {
      add_variable(alloc, vars,
                   node->as.binary.left->as.ref.dec_node); // can be better
    }

    rename_variables(alloc, vars, node->as.binary.left);
  } else if (node->nodetype == Unary) {
    rename_variables(alloc, vars,
                     node->as.unary.operand); //  this should be first ?
    if (node->as.unary.op->type == TOKEN_MINUSMINUS ||
        node->as.unary.op->type == TOKEN_PLUSPLUS) {
      add_variable(alloc, vars,
                   node->as.unary.operand->as.ref.dec_node); // same
    }
  } else if (node->nodetype == FunctionCall) {
    List *args = node->as.func_call.arguments;
    if (!args || !args->data) {
      return;
    }

    for (size_t i = 0; i < args->size; i++) {
      ASTNode *arg = get_item(args, i);
      rename_variables(alloc, vars, arg);
    }
  } else if (node->nodetype == Return) {
    rename_variables(alloc, vars, node->as.ret.return_val);
  } else if (node->nodetype == Reference && node->as.ref.val == NULL) {
    SSAValue *val = get_ssa_variable(vars, node->as.ref.dec_node);
    node->as.ref.val = val;
  } else if (node && node->nodetype == Cast) {
    return rename_variables(alloc, vars, node->as.cast.expr);
  } else if (node && node->nodetype == ArrayLiteral) {
    List *elems = node->as.arr_lit.elements;
    if (!elems || !elems->data) {
      return;
    }

    for (size_t i = 0; i < elems->size; i++) {
      ASTNode *elem = get_item(elems, i);
      rename_variables(alloc, vars, elem);
    }
  }
}

void fill_successor_phi(ArenaAlloc *alloc, BID predecessor, BBlock *block,
                        List *vars) {
  if (!block || !block->stmts) {
    return;
  }

  for (size_t i = 0; i < block->stmts->size; i++) {
    ASTNode *node = get_item(block->stmts, i);
    if (node->nodetype != Phi) {
      break;
    }

    PhiValue *val = arena_malloc(alloc, sizeof(PhiValue));
    val->block = predecessor;
    val->val = get_ssa_variable(vars, node->as.phi.node);
    insert_item(alloc, node->as.phi.merge_vals, val);
  }
}

void pop_changes(List *vars, List *changes) {
  if (!vars || !changes) {
    return;
  }

  if (vars->size != changes->size) {
    printf("Var size: %zu | Changes size: %zu\n", vars->size, changes->size);
    exit(1);
  }

  for (size_t i = 0; i < vars->size; i++) {
    SSAVariables *var = get_item(vars, i);
    CheckPoint *point = get_item(changes, i);
    if (!point) {
      continue;
    }

    if (point->var != var->dec) {
      continue;
    }

    while (var->stack && var->stack->size != point->checkpoint) {
      pop_back(var->stack);
    }
  }
}

void print_vars(ArenaAlloc *alloc, List *vars) {
  if (!vars || vars->size == 0) {
    printf("Vars is null or empty\n");
    return;
  }

  for (size_t i = 0; i < vars->size; i++) {
    SSAVariables *var = get_item(vars, i);
    printf("\t");
    print_node_short(alloc, var->dec);
    printf(" Version: %llu\n", var->version);
  }
}

void print_points(ArenaAlloc *alloc, List *points) {
  if (!points || points->size == 0) {
    printf("Checkpoints empty or null\n");
    return;
  }

  for (size_t i = 0; i < points->size; i++) {
    CheckPoint *point = get_item(points, i);
    printf("\tLevel: %llu\n", point->checkpoint);
    printf("\t");
    print_node_short(alloc, point->var);
    printf("\n");
  }
}

void propagate_frontier(ArenaAlloc *alloc, BBlock *curr) {
  if (!curr || !curr->dom_children) {
    return;
  }

  for (size_t i = 0; i < curr->dom_children->size; i++) {
    BBlock *child = get_item(curr->dom_children, i);
    propagate_frontier(alloc, child);
  }

  for (size_t i = 0; i < curr->dom_children->size; i++) {
    BBlock *child = get_item(curr->dom_children, i);

    for (size_t j = 0; j < child->dom_frontier->size; j++) {
      BBlock *grand = get_item(child->dom_frontier, j);
      if (grand->idom != curr && !find_id(curr->dom_frontier, grand->id)) {
        insert_item(alloc, curr->dom_frontier, grand);
      }
    }
  }
}

// have a dispatcher to get the variable correctly

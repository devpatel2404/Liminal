#include "./cfg_analysis.h"
#include "../analysis/semantic_utils.h"
#include "../parser/parser_util.h"
#include "./cfg_utils.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Dom pass is dominator of x is the incoming edge of it then go to every child
// and if all their

void cfg_analysis(ArenaAlloc *alloc, Diagnostic *diagnostic, PCFG *pcfg) {
  first_cfg_pass(alloc, diagnostic, pcfg);
  dominator_pass(alloc, diagnostic, pcfg);

  List *vars = phi_node_pass(alloc, diagnostic, pcfg);
  List *ssa_vars = create_list(alloc, vars->size);
  for (size_t i = 0; i < vars->size; i++) {
    VariableDefinitions *var = get_item(vars, i);
    SSAVariables *ssa_var = arena_malloc(alloc, sizeof(SSAVariables));
    ssa_var->dec = var->node;
    ssa_var->stack = create_list(alloc, 10);
    ssa_var->version = 0;
    insert_item(alloc, ssa_vars, ssa_var);
  }

  ssa_renaming_pass(alloc, diagnostic, pcfg, ssa_vars);
  return;
}

void first_cfg_pass(ArenaAlloc *alloc, Diagnostic *diagnostic, PCFG *pcfg) {
  if (!pcfg) {
    return;
  }

  List *visited_list = create_list(alloc, 10);
  for (size_t i = 1; i < pcfg->cfgs->size; i++) {
    CFG *cfg = get_item(pcfg->cfgs, i);
    if (!cfg->dec || !cfg->bblocks || cfg->dec->type.base == TYPE_VOID) {
      continue;
    }

    if (!DFS_returns(alloc, cfg->entry, visited_list)) {
      diag_emit(alloc, diagnostic, LIMINAL_WARNING,
                "non-void function doesn't return a value on all paths",
                cfg->dec->end - 1, cfg->dec->end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
    }

    clear_list(visited_list);
  }

  for (size_t i = 1; i < pcfg->cfgs->size; i++) {
    CFG *cfg = get_item(pcfg->cfgs, i);
    if (!cfg->bblocks) {
      continue;
    }

    for (size_t j = 0; j < cfg->bblocks->size; j++) {
      BBlock *block = get_item(cfg->bblocks, j);
      if (has_flag(&block->flags, UNREACHABLE_FLAG) && block->stmts) {
        ASTNode *start = get_item(block->stmts, 0);
        diag_emit(alloc, diagnostic, LIMINAL_WARNING, "unreachable code",
                  start->start, start->end, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
      }
    }
  }

  return;
}

void dominator_pass(ArenaAlloc *alloc, Diagnostic *diagnostic, PCFG *pcfg) {
  if (!pcfg || !pcfg->cfgs) {
    return;
  }

  List *visited = create_list(alloc, 10);
  List *seen = create_list(alloc, 10);
  for (size_t i = 1; i < pcfg->cfgs->size; i++) {
    CFG *cfg = get_item(pcfg->cfgs, i);
    if (!cfg || !cfg->entry) {
      continue;
    }

    clear_list(visited);
    clear_list(seen);
    postorder(alloc, cfg->entry, visited, seen);
    reverse_list(visited);
    cfg->entry->idom = cfg->entry;
    while (true) {
      bool changed = false;

      for (size_t j = 1; j < visited->size; j++) {
        BBlock *new_idom = NULL;
        BBlock *curr = get_item(visited, j);

        if (!curr || !curr->in_edges) {
          continue;
        }

        for (size_t k = 0; k < curr->in_edges->size; k++) {
          Edge *edge = get_item(curr->in_edges, k);
          BBlock *blk = edge->src;
          if (!blk->idom) {
            continue;
          }

          if (!new_idom) {
            new_idom = blk;
          } else {
            new_idom = intersect(blk, new_idom, visited);
          }
        }

        if (curr->idom != new_idom) {
          curr->idom = new_idom;
          changed = true;
        }
      }

      if (!changed)
        break;
    }

    for (size_t j = 1; j < visited->size; j++) {
      BBlock *curr = get_item(visited, j);
      if (!curr->idom) {
        // print here
        continue;
      }

      BBlock *dom = curr->idom;
      insert_item(alloc, dom->dom_children, curr);
    }

    for (size_t j = 0; j < visited->size; j++) {
      BBlock *curr = get_item(visited, j);
      if (!curr || !curr->out_edges) {
        continue;
      }

      for (size_t k = 0; k < curr->out_edges->size; k++) {
        Edge *edge = get_item(curr->out_edges, k);
        BBlock *dst = edge->dst;
        if (dst->idom != curr && !find_id(curr->dom_frontier, dst->id)) {
          insert_item(alloc, curr->dom_frontier, dst);
        }
      }
    }

    propagate_frontier(alloc, cfg->entry);
  }

  return;
}

List *phi_node_pass(ArenaAlloc *alloc, Diagnostic *diagnostic, PCFG *pcfg) {
  if (!pcfg || !pcfg->cfgs) {
    return create_list(alloc, 10);
  }

  List *variables = create_list(alloc, 10);
  List *worklist = create_list(alloc, 10);
  for (size_t i = 1; i < pcfg->cfgs->size; i++) {
    CFG *cfg = get_item(pcfg->cfgs, i);
    if (!cfg || !cfg->bblocks) {
      continue;
    }

    for (size_t j = 0; j < cfg->bblocks->size; j++) {
      BBlock *blk = get_item(cfg->bblocks, j);
      if (!blk || !blk->stmts) {
        continue;
      }

      for (size_t k = 0; k < blk->stmts->size; k++) {
        ASTNode *stmt = get_item(blk->stmts, k);
        if (!stmt) {
          continue;
        }

        if (stmt->nodetype == Declaration || stmt->nodetype == Binary ||
            stmt->nodetype == Unary || stmt->nodetype == FunctionCall ||
            stmt->nodetype == Return) {
          search_for_defs(alloc, stmt, variables, blk);
        }
      }
    }

    for (size_t j = 0; j < variables->size; j++) {
      VariableDefinitions *var = get_item(variables, j);
      ASTNode *var_decl = var->node;
      append_list(alloc, worklist, var->blocks);

      while (worklist->size > 0) {
        BBlock *block = pop_front(worklist);
        if (!block->dom_frontier) {
          continue;
        }

        for (size_t k = 0; k < block->dom_frontier->size; k++) {
          BBlock *dom = get_item(block->dom_frontier, k);
          if (!dom) {
            continue;
          }

          if (!contains_bblock(var->phi_blocks, dom)) {
            insert_phi(alloc, dom, var_decl);

            insert_item(alloc, var->phi_blocks, dom);
            insert_item(alloc, worklist, dom);
          }
        }
      }
    }

    clear_list(worklist);
  }

  return variables;
}

void ssa_renaming_pass(ArenaAlloc *alloc, Diagnostic *diagnostic, PCFG *pcfg,
                       List *variables) {
  if (!pcfg || !pcfg->cfgs) {
    return;
  }

  for (size_t i = 1; i < pcfg->cfgs->size; i++) {
    CFG *cfg = get_item(pcfg->cfgs, i);
    if (!cfg || !cfg->bblocks) {
      continue;
    }

    rename_block(alloc, cfg->entry, variables);
  }
}

void rename_block(ArenaAlloc *alloc, BBlock *block, List *variables) {
  if (!block || !variables) {
    return;
  }

  // instead of pushes it tracks the values for each variable and pop_changes
  // goes until these values are the ones
  List *points = create_list(alloc, variables->size);
  for (size_t i = 0; i < variables->size; i++) {
    SSAVariables *var = get_item(variables, i);
    if (!var || !var->stack) {
      continue;
    }

    CheckPoint *point = arena_malloc(alloc, sizeof(CheckPoint));
    point->var = var->dec;
    point->checkpoint = var->stack->size;
    insert_item(alloc, points, point);
  }

  // rename phi nodes as well here
  if (block->stmts) {
    for (size_t i = 0; i < block->stmts->size; i++) {
      ASTNode *stmt = get_item(block->stmts, i);
      if (!stmt || stmt->nodetype != Phi) {
        break;
      }

      SSAValue *val = add_variable(alloc, variables, stmt->as.phi.node);
      stmt->as.phi.value = val;
    }
  }

  if (block->stmts) {
    for (size_t i = 0; i < block->stmts->size; i++) {
      ASTNode *stmt = get_item(block->stmts, i);
      if (stmt && stmt->nodetype == Phi) {
        continue;
      }

      rename_variables(alloc, variables, stmt);
    }
  }

  if (block->terminator) {
    rename_variables(alloc, variables, block->terminator);
  }

  // successors
  if (block->out_edges && block->out_edges->size > 0) {
    for (size_t i = 0; i < block->out_edges->size; i++) {
      Edge *edge = get_item(block->out_edges, i);
      fill_successor_phi(alloc, block->id, edge->dst, variables);
    }
  }

  if (block->dom_children && block->dom_children->size > 0) {
    for (size_t i = 0; i < block->dom_children->size; i++) {
      BBlock *successor = get_item(block->dom_children, i);
      rename_block(alloc, successor, variables);
    }
  }

  pop_changes(variables, points);
}

#include "./cfg_builder.h"
#include "../include/limits.h"
#include "../parser/parser_util.h"
#include <alloca.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

PCFG *build_pcfg(ArenaAlloc *alloc, Diagnostic *diag, ASTNode *prog) {
  CFGB *cfgb = make_cfgb(alloc, diag);
  PCFG *pcfg = arena_malloc(alloc, sizeof(PCFG));
  List *prog_stmts = prog->as.program.decl;
  List *cfgs = create_list(alloc, prog_stmts->size + 1);
  TLBlock *block = arena_malloc(alloc, sizeof(TLBlock));
  List *tl_stmt = create_list(alloc, 10);
  insert_item(alloc, cfgs, block);

  for (size_t i = 0; i < prog_stmts->size; i++) {
    ASTNode *prog_child = get_item(prog_stmts, i);
    if (prog_child->nodetype != Func) {
      if (prog_child->nodetype == TypeCreation ||
          prog_child->nodetype == EnumCreation ||
          prog_child->nodetype == Declaration) {
        insert_item(alloc, tl_stmt, prog_child);
      }

      continue;
    }

    CFG *cfg = build_cfg(cfgb, prog_child);
    insert_item(alloc, cfgs, cfg);
  }

  block->stmts = tl_stmt;
  pcfg->cfgs = cfgs;
  return pcfg;
}

CFG *build_cfg(CFGB *cfgb, ASTNode *func) {
  CFG *cfg = make_new_cfg(cfgb);
  cfg->dec = func;

  if (!func->as.func.func_block) {
    return cfg;
  }

  Blocks *f =
      build_block(cfgb, cfg, func->as.func.func_block->as.block.statements, 0);

  cfg->entry = f->entry;
  return cfg;
}

Blocks *build_block(CFGB *cfgb, CFG *cfg, List *stmts, uint8_t flags) {
  BBlock *curr = make_new_block(cfgb, cfg);
  curr->flags = flags;
  BBlock *entry = curr;
  Blocks *t = arena_malloc(cfgb->alloc, sizeof(Blocks));
  t->entry = entry;
  t->fallthrough = NULL;

  for (size_t i = 0; i < stmts->size; i++) {
    ASTNode *node = get_item(stmts, i);
    if (has_flag(&curr->flags, UNREACHABLE_FLAG)) {
      insert_item(cfgb->alloc, curr->stmts, node);
      continue;
    }

    if (node->nodetype == WhileLoop) {
      BBlock *nw_block = make_new_block(cfgb, cfg);
      nw_block->type = TERM_NONE;
      nw_block->flags = curr->flags;
      curr->type = TERM_BRANCH;
      curr->terminator = node->as.while_loop.cond;
      build_while(cfgb, cfg, node, curr, nw_block, curr->flags);
      curr = nw_block;
    } else if (node->nodetype == ForLoop) {
      for (size_t j = 0; j < node->as.for_loop.inits->size; j++) {
        ASTNode *c = get_item(node->as.for_loop.inits, j);
        insert_item(cfgb->alloc, curr->stmts, c);
      }

      BBlock *nw_block = make_new_block(cfgb, cfg);
      nw_block->type = TERM_NONE;
      nw_block->flags = curr->flags;
      curr->terminator = node->as.for_loop.cond;
      curr->type = TERM_BRANCH;
      build_for(cfgb, cfg, node, curr, nw_block, curr->flags);
      curr = nw_block;
    } else if (node->nodetype == If) {
      curr->terminator = node->as.if_stmt.condition;
      curr->type = TERM_BRANCH;
      BBlock *nw_block = make_new_block(cfgb, cfg);
      nw_block->flags = curr->flags;
      build_if(cfgb, cfg, node, curr, nw_block, curr->flags);
      curr = nw_block;
    } else if (node->nodetype == Switch) {
      curr->terminator = node->as.switch_stmt.cond;
      curr->type = TERM_SWITCH;
      BBlock *nw_block = make_new_block(cfgb, cfg);
      nw_block->flags = curr->flags;
      build_switch(cfgb, cfg, node, curr, nw_block, curr->flags);
      curr = nw_block;
    } else if (node->nodetype == Break) {
      if (cfgb->point_stack->size == 0) {
        diag_emit(cfgb->alloc, cfgb->diag, LIMINAL_ERROR,
                  "break needs to be in a loop or a switch", node->start,
                  node->end - 1, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
        continue;
      }

      curr->terminator = node;
      curr->type = TERM_JUMP;
      LPoint *point = peek_point(cfgb);
      connect_blocks(cfgb, EDGE_NORMAL, cfg, NULL, curr, point->brk);

      if (i < stmts->size - 1) {
        curr = make_new_block(cfgb, cfg);
        set_flag(&curr->flags, UNREACHABLE_FLAG);
      } else {
        break;
      }
    } else if (node->nodetype == Continue) {
      LPoint *point = peek_loop(cfgb);
      if (cfgb->point_stack->size == 0 || !point) {
        diag_emit(cfgb->alloc, cfgb->diag, LIMINAL_ERROR,
                  "continue needs to be in a loop", node->start, node->end - 1,
                  LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
        continue;
      }

      curr->terminator = node;
      curr->type = TERM_JUMP;
      connect_blocks(cfgb, EDGE_NORMAL, cfg, NULL, curr, point->cont);

      if (i < stmts->size - 1) {
        curr = make_new_block(cfgb, cfg);
        set_flag(&curr->flags, UNREACHABLE_FLAG);
      } else {
        break;
      }
    } else if (node->nodetype == Return) {
      curr->type = TERM_RETURN;
      curr->terminator = node;

      if (i < stmts->size - 1) {
        curr = make_new_block(cfgb, cfg);
        set_flag(&curr->flags, UNREACHABLE_FLAG);
      } else {
        break;
      }
    } else {
      insert_item(cfgb->alloc, curr->stmts, node);
    }
  }

  if (!has_flag(&curr->flags, UNREACHABLE_FLAG) && curr->terminator == NULL &&
      curr->type == TERM_NONE) {
    t->fallthrough = curr;
  }

  return t;
}

// turn this into true
void build_while(CFGB *cfgb, CFG *cfg, ASTNode *w_loop, BBlock *entry,
                 BBlock *exit, uint8_t flags) {
  insert_point(cfgb, TYPE_LOOP, entry, exit);

  Blocks *block = build_block(
      cfgb, cfg, w_loop->as.while_loop.block->as.block.statements, flags);
  connect_blocks(cfgb, EDGE_TRUE, cfg, NULL, entry, block->entry);
  connect_blocks(cfgb, EDGE_FALSE, cfg, NULL, entry, exit);

  if (block->fallthrough) {
    BBlock *blk = block->fallthrough;
    connect_blocks(cfgb, EDGE_NORMAL, cfg, NULL, blk, entry);
  }

  pop_point(cfgb);
  return;
}

void build_for(CFGB *cfgb, CFG *cfg, ASTNode *f_loop, BBlock *entry,
               BBlock *exit, uint8_t flags) {
  Blocks *iblk = build_block(cfgb, cfg, f_loop->as.for_loop.iteration, flags);
  insert_point(cfgb, TYPE_LOOP, iblk->entry, exit);

  Blocks *block = build_block(
      cfgb, cfg, f_loop->as.for_loop.block->as.block.statements, flags);
  connect_blocks(cfgb, EDGE_TRUE, cfg, NULL, entry, block->entry);
  connect_blocks(cfgb, EDGE_FALSE, cfg, NULL, entry, exit);
  BBlock *blk = block->fallthrough;
  if (blk) {
    connect_blocks(cfgb, EDGE_NORMAL, cfg, NULL, blk, iblk->entry);
  }

  if (iblk->fallthrough) {
    connect_blocks(cfgb, EDGE_NORMAL, cfg, NULL, iblk->fallthrough, entry);
  }

  pop_point(cfgb);
  return;
}

void build_if(CFGB *cfgb, CFG *cfg, ASTNode *if_stmt, BBlock *entry,
              BBlock *exit, uint8_t flags) {
  ASTNode *ep = if_stmt->as.if_stmt.else_part;
  List *blk = if_stmt->as.if_stmt.block->as.block.statements;
  Blocks *iftrblk = build_block(cfgb, cfg, blk, flags);
  connect_blocks(cfgb, EDGE_TRUE, cfg, NULL, entry, iftrblk->entry);
  if (iftrblk->fallthrough) {
    connect_blocks(cfgb, EDGE_NORMAL, cfg, NULL, iftrblk->fallthrough, exit);
  }

  if (!ep) {
    connect_blocks(cfgb, EDGE_FALSE, cfg, NULL, entry, exit);
  } else if (ep->nodetype == If) {
    BBlock *cblk = make_new_block(cfgb, cfg);
    cblk->flags = flags;
    cblk->terminator = ep->as.if_stmt.condition;
    cblk->type = TERM_BRANCH;
    connect_blocks(cfgb, EDGE_FALSE, cfg, NULL, entry, cblk);
    build_if(cfgb, cfg, ep, cblk, exit, flags);
  } else {
    Blocks *eblk = build_block(cfgb, cfg, ep->as.block.statements, flags);
    connect_blocks(cfgb, EDGE_FALSE, cfg, NULL, entry, eblk->entry);
    if (eblk->fallthrough) {
      connect_blocks(cfgb, EDGE_NORMAL, cfg, NULL, eblk->fallthrough, exit);
    }
  }

  return;
}

void build_switch(CFGB *cfgb, CFG *cfg, ASTNode *switch_stmt, BBlock *entry,
                  BBlock *exit, uint8_t flags) {
  insert_point(cfgb, TYPE_SWITCH, NULL, exit);
  List *cases = switch_stmt->as.switch_stmt.cases;
  BBlock *prev = NULL;
  for (size_t i = 0; i < cases->size; i++) {
    ASTNode *case_stmt = get_item(cases, i);
    List *stmts = case_stmt->as.case_stmt.block->as.block.statements;
    Blocks *csblk = build_block(cfgb, cfg, stmts, flags);
    connect_blocks(cfgb, EDGE_CASE, cfg, case_stmt->as.case_stmt.cond, entry,
                   csblk->entry);
    if (prev) {
      connect_blocks(cfgb, EDGE_NORMAL, cfg, NULL, prev, csblk->entry);
    }

    prev = csblk->fallthrough;
  }

  if (switch_stmt->as.switch_stmt.dft) {
    List *dftstmts = switch_stmt->as.switch_stmt.dft->as.block.statements;
    Blocks *dftblk = build_block(cfgb, cfg, dftstmts, flags);
    connect_blocks(cfgb, EDGE_DEFAULT, cfg, NULL, entry, dftblk->entry);
    if (prev) {
      connect_blocks(cfgb, EDGE_NORMAL, cfg, NULL, prev, dftblk->entry);
    }

    prev = dftblk->fallthrough;
  } else {
    connect_blocks(cfgb, EDGE_DEFAULT, cfg, NULL, entry, exit);
  }

  if (prev) {
    connect_blocks(cfgb, EDGE_NORMAL, cfg, NULL, prev, exit);
  }

  pop_point(cfgb);
  return;
}

CFGID get_new_cid(CFGB *cfgb) {
  if (cfgb->cfg_curr == UINT_32_MAX) {
    printf("Ran out of cfgids idk how but check the code or exapnd the amount "
           "of values.\n");
    return 0;
  }

  return cfgb->cfg_curr++;
}

BID get_new_bid(CFGB *cfgb) {
  if (cfgb->b_curr == UINT_32_MAX) {
    printf("Ran out of bids idk how but check the code or exapnd the amount "
           "of values.\n");
    return 0;
  }

  return cfgb->b_curr++;
}

EID get_new_eid(CFGB *cfgb) {
  if (cfgb->e_curr == UINT_32_MAX) {
    printf("Ran out of eids idk how but check the code or exapnd the amount "
           "of values.\n");
    return 0;
  }

  return cfgb->e_curr++;
}

CFGB *make_cfgb(ArenaAlloc *alloc, Diagnostic *diag) {
  CFGB *cfgb = arena_malloc(alloc, sizeof(CFGB));

  cfgb->alloc = alloc;
  cfgb->diag = diag;
  cfgb->cfg_curr = 1;
  cfgb->b_curr = 1;
  cfgb->e_curr = 1;
  cfgb->point_stack = create_list(alloc, 10);

  return cfgb;
}

CFG *make_new_cfg(CFGB *cfgb) {
  CFG *cfg = arena_malloc(cfgb->alloc, sizeof(CFG));
  cfg->entry = NULL;
  cfg->dec = NULL;
  cfg->id = get_new_cid(cfgb);
  cfg->bblocks = create_list(cfgb->alloc, 10);
  cfg->edges = create_list(cfgb->alloc, 10);
  cfg->flags = 0;

  return cfg;
}

BBlock *make_new_block(CFGB *cfgb, CFG *cfg) {
  BBlock *bblock = arena_malloc(cfgb->alloc, sizeof(BBlock));
  bblock->id = get_new_bid(cfgb);
  bblock->flags = 0;
  bblock->stmts = create_list(cfgb->alloc, 10);
  bblock->in_edges = create_list(cfgb->alloc, 2);
  bblock->out_edges = create_list(cfgb->alloc, 2);
  bblock->dom_children = create_list(cfgb->alloc, 4);
  bblock->dom_frontier = create_list(cfgb->alloc, 4);
  bblock->terminator = NULL;
  bblock->type = TERM_NONE;
  bblock->idom = NULL;
  insert_item(cfgb->alloc, cfg->bblocks, bblock);

  return bblock;
}

void connect_blocks(CFGB *cfgb, EdgeType type, CFG *cfg, ASTNode *val,
                    BBlock *src, BBlock *dst) {
  Edge *edge = arena_malloc(cfgb->alloc, sizeof(Edge));
  edge->id = get_new_eid(cfgb);
  edge->type = type;
  edge->src = src;
  edge->dst = dst;
  edge->case_val = val;
  insert_item(cfgb->alloc, cfg->edges, edge);
  insert_item(cfgb->alloc, src->out_edges, edge);
  insert_item(cfgb->alloc, dst->in_edges, edge);
}

void insert_point(CFGB *cfgb, PointType type, BBlock *cont, BBlock *brk) {
  LPoint *point = arena_malloc(cfgb->alloc, sizeof(LPoint));
  point->type = type;
  point->brk = brk;
  point->cont = cont;
  insert_item(cfgb->alloc, cfgb->point_stack, point);
}

void pop_point(CFGB *cfgb) { pop_back(cfgb->point_stack); }

LPoint *peek_point(CFGB *cfgb) { return peek_back(cfgb->point_stack); }

LPoint *peek_loop(CFGB *cfgb) {
  size_t last = cfgb->point_stack->size;
  while (last > 0) {
    LPoint *pt = get_item(cfgb->point_stack, last - 1);
    if (pt->type == TYPE_LOOP) {
      return pt;
    }

    last--;
  }

  return NULL;
}

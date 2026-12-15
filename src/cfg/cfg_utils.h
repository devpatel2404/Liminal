#include "../include/cfg.h"
#include <stdint.h>
#include <sys/signal.h>

#ifndef CFG_UTILS_H
#define CFG_UTILS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  uint32_t ID;
  uint32_t dominator;
} Dominance;

const char *edge_type_str(Edge *edge);
const char *term_type_str(BBlock *blk);

int64_t find_id(List *list, BID bid);

bool DFS_returns(ArenaAlloc *alloc, BBlock *start, List *visited_list);
void postorder(ArenaAlloc *alloc, BBlock *start, List *visited_list,
               List *seen_list);

bool visited(List *list, BID bid);
BBlock *intersect(BBlock *a, BBlock *b, List *list);

VariableDefinitions *get_variable(List *var_defs, ASTNode *node);
bool contains_variable(List *var_defs, ASTNode *node);

bool contains_phi(BBlock *blk, ASTNode *node);
bool contains_bblock(List *blocks, BBlock *blk);
bool is_assignment(ASTNode *node);
void search_for_defs(ArenaAlloc *alloc, ASTNode *node, List *variables,
                     BBlock *block);
bool search_for_def(BBlock *block, ASTNode *node);
bool search_for_def_helper(ASTNode *stmt, ASTNode *node);

void insert_phi(ArenaAlloc *alloc, BBlock *block, ASTNode *node);

SSAValue *add_variable(ArenaAlloc *alloc, List *vars, ASTNode *node);
SSAValue *get_ssa_variable(List *vars, ASTNode *node);

void rename_variables(ArenaAlloc *alloc, List *vars, ASTNode *node);

void fill_successor_phi(ArenaAlloc *alloc, BID predecessor, BBlock *block,
                        List *vars);
void pop_changes(List *vars, List *changes);

void print_vars(ArenaAlloc *alloc, List *vars);
void print_points(ArenaAlloc *alloc, List *points);

void propagate_frontier(ArenaAlloc *alloc, BBlock *curr);

#ifdef __cplusplus
}
#endif

#endif

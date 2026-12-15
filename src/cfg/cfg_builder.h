#include "../diagnostics/diagnostic.h"
#include "../general/arena_alloc.h"
#include "../general/list.h"
#include "../include/cfg.h"
#include <stdint.h>
#include <sys/signal.h>

#ifndef CFG_BUILDER_H
#define CFG_BUILDER_H

#ifdef __cplusplus
extern "C" {
#endif

// need Stack for nested loop and switch
// need to have something that gets/makes id

typedef struct CFGB {
  ArenaAlloc *alloc;
  Diagnostic *diag;
  List *point_stack;
  CFGID cfg_curr;
  BID b_curr;
  EID e_curr;
} CFGB;

typedef enum {
  TYPE_SWITCH,
  TYPE_LOOP,
} PointType;

typedef struct {
  PointType type;
  BBlock *cont;
  BBlock *brk;
} LPoint;

typedef struct {
  BBlock *entry;
  BBlock *fallthrough;
} Blocks;

// should I be looking for warnings / errors in the middle of making the CFG
PCFG *build_pcfg(ArenaAlloc *alloc, Diagnostic *diag, ASTNode *prog);
CFG *build_cfg(CFGB *cfgb, ASTNode *func);

// Continue
Blocks *build_block(CFGB *cfgb, CFG *cfg, List *stmts, uint8_t init_flags);
void build_while(CFGB *cfgb, CFG *cfg, ASTNode *w_loop, BBlock *entry,
                 BBlock *exit, uint8_t flags);
void build_for(CFGB *cfgb, CFG *cfg, ASTNode *f_loop, BBlock *entry,
               BBlock *exit, uint8_t flags);
void build_if(CFGB *cfgb, CFG *cfg, ASTNode *if_stmt, BBlock *entry,
              BBlock *exit, uint8_t flags);
void build_switch(CFGB *cfgb, CFG *cfg, ASTNode *switch_stmt, BBlock *entry,
                  BBlock *exit, uint8_t flags);

CFGID get_new_cid(CFGB *cfgb);
BID get_new_bid(CFGB *cfgb);
EID get_new_eid(CFGB *cfgb);

CFGB *make_cfgb(ArenaAlloc *alloc, Diagnostic *diag);
CFG *make_new_cfg(CFGB *cfgb);
BBlock *make_new_block(CFGB *cfgb, CFG *cfg);
Edge *make_new_edge(CFGB *cfgb, BBlock *src, CFG *cfg);
void connect_blocks(CFGB *cfgb, EdgeType type, CFG *cfg, ASTNode *val,
                    BBlock *src, BBlock *dst);

void insert_point(CFGB *cfgb, PointType type, BBlock *cont, BBlock *brk);
void pop_point(CFGB *cfgb);

LPoint *peek_point(CFGB *cfgb);
LPoint *peek_loop(CFGB *cfgb);

#ifdef __cplusplus
}
#endif

#endif

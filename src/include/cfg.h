#include "../general/list.h"
#include "./ast.h"
#include <stdbool.h>
#include <stdint.h>

#ifndef CFG_H
#define CFG_H

#ifdef __cplusplus
extern "C" {
#endif

typedef uint32_t CFGID;
typedef uint32_t BID;
typedef uint32_t EID;

typedef struct CFG CFG;
typedef struct Edge Edge;
typedef struct BBlock BBlock;
typedef struct PCFG PCFG;
typedef struct TLBlock TLBlock;

#define UNREACHABLE_FLAG 0x80

typedef enum TermType {
  TERM_NONE,
  TERM_BRANCH,
  TERM_JUMP, // should i have this
  TERM_RETURN,
  TERM_SWITCH,
} TermType;

typedef enum EdgeType {
  EDGE_NORMAL,
  EDGE_TRUE,
  EDGE_FALSE,
  EDGE_CASE,
  EDGE_DEFAULT,
} EdgeType;

struct TLBlock {
  List *stmts;
};

struct Edge {
  EID id;
  EdgeType type;
  BBlock *src;
  BBlock *dst;
  ASTNode *case_val;
};

struct BBlock {
  BID id;
  TermType type;
  ASTNode *terminator;
  List *stmts;
  List *in_edges;
  List *out_edges;
  uint8_t flags;
  BBlock *idom;
  List *dom_children;
  List *dom_frontier;
};

struct CFG {
  CFGID id;
  ASTNode *dec;
  List *bblocks;
  List *edges;
  BBlock *entry;
  uint8_t flags;
};

struct PCFG {
  List *cfgs;
};

typedef struct {
  ASTNode *node;
  List *blocks;
  List *phi_blocks;
} VariableDefinitions;

typedef struct {
  ASTNode *dec;
  List *stack; // contains all live versions -> SSAValue ?
  uint64_t version;
} SSAVariables;

struct SSAValue {
  ASTNode *dec;
  uint64_t version;
  void *llvm_value;
};

typedef struct {
  ASTNode *var;
  uint64_t checkpoint;
} CheckPoint;

typedef struct {
  BID block;
  SSAValue *val;
} PhiValue;

#ifdef __cplusplus
}
#endif

#endif

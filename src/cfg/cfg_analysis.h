#include "../include/cfg.h"

#ifndef CFG_ANALYSIS_H
#define CFG_ANALYSIS_H

#ifdef __cplusplus
extern "C" {
#endif

void cfg_analysis(ArenaAlloc *alloc, Diagnostic *diagnostic, PCFG *pcfg);
void first_cfg_pass(ArenaAlloc *alloc, Diagnostic *diagnostic, PCFG *pcfg);
void dominator_pass(ArenaAlloc *alloc, Diagnostic *diagnostic, PCFG *pcfg);
List *phi_node_pass(ArenaAlloc *alloc, Diagnostic *diagnostic, PCFG *pcfg);
void ssa_renaming_pass(ArenaAlloc *alloc, Diagnostic *diagnostic, PCFG *pcfg,
                       List *variables);
void rename_block(ArenaAlloc *alloc, BBlock *block, List *variables);

#ifdef __cplusplus
}
#endif

#endif // !CFG_ANALYSIS_H

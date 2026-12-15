#include "../general/list.h"
#include "../include/cfg.h"
#include "../lexer/Lexer.h"
#include "../parser/parser.h"
#include <stddef.h>

#ifndef TEST_OUTPUT_H
#define TEST_OUTPUT_H

#ifdef __cplusplus
extern "C" {
#endif

// get the og buffer
// recreate the original line by line and compare them
void test_lexer_output(ArenaAlloc *alloc, char *og_buf, Token **tokens,
                       size_t buf_size, size_t token_size);

void print_token(Token *tok);

void print_lexer_output(List *tokens);

void print_tree(ArenaAlloc *alloc, ASTNode *node, size_t level, size_t child);

void print_node(ASTNode *node);

void print_node_rec(ArenaAlloc *alloc, ASTNode *node, int level);

void print_node_short(ArenaAlloc *alloc, ASTNode *node);

void print_pcfg(ArenaAlloc *alloc, PCFG *pcfg);

void print_edge(Edge *edge);

void print_variables(ArenaAlloc *alloc, List *list);

#ifdef __cplusplus
}
#endif

#endif

#include "./main.h"
#include "./analysis/semantic.h"
#include "./cfg/cfg_analysis.h"
#include "./cfg/cfg_builder.h"
#include "./diagnostics/diagnostic.h"
#include "./diagnostics/print_output.h"
#include "./general/arena_alloc.h"
#include "./lexer/Lexer.h"
#include "./parser/parser.h"
#include "./tester/test_floats.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iso646.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/syslimits.h>

int main(int argc, char **argv) {
  if (argc == 1) {
    printf("Need to type file names to compile.\n");
    return 1;
  }

  for (int i = 1; i < argc; i++) {
    ArenaAlloc *alloc = (ArenaAlloc *)checkedMalloc(sizeof(ArenaAlloc));
    make_arena_alloc(alloc, 10);
    char *buf = (char *)arena_malloc(alloc, sizeof(char *));

    uint32_t buf_size;
    LineList *line = (LineList *)arena_malloc(alloc, sizeof(LineList));
    make_line_list(alloc, line, 100);
    Diagnostic *diagnostic =
        (Diagnostic *)arena_malloc(alloc, sizeof(Diagnostic));
    make_diagnostic(alloc, diagnostic, line, argv[i], 100);
    List *tokens = tokenize(alloc, argv[i], &buf, &buf_size, diagnostic);

    printf("Lexer finished.\n\n");
    // print_lexer_output(tokens);
    // print_line_list(line);

    ASTNode *node = parse(alloc, diagnostic, tokens);
    // print_node_rec(alloc, node, 0);
    printf("Parser finished.\n\n");

    analysis(alloc, node, diagnostic);
    printf("Semantic Analysis finished\n\n");
    // printf("Received after analysis.\n");
    // print_node_rec(alloc, node, 0);
    // printf("\n\n");

    // barrier 1
    if (diagnostic->errors > 0) {
      print_diag_stats(diagnostic);
      print_diag_elements(alloc, diagnostic);
      free_arena_alloc(alloc);
      break;
    }

    PCFG *pcfg = build_pcfg(alloc, diagnostic, node);
    printf("CFG Builder finished.\n\n");
    // print_pcfg(alloc, pcfg);

    cfg_analysis(alloc, diagnostic, pcfg);
    printf("CFG Analysis Done\n\n");
    print_pcfg(alloc, pcfg);
    printf("\n\n\n");

    // barrier 2
    if (diagnostic->errors > 0) {
      print_diag_stats(diagnostic);
      print_diag_elements(alloc, diagnostic);
      free_arena_alloc(alloc);
      break;
    }

    if (diagnostic->elements->size > 0) {
      // print_diag_stats(diagnostic);
      // print_diag_elements(alloc, diagnostic);
    }

    // codegen here

    free_arena_alloc(alloc);
    printf("Finished\n");
  }

  return 0;
}

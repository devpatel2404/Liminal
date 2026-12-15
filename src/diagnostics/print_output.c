#include "./print_output.h"
#include "../analysis/semantic_utils.h"
#include "../cfg/cfg_utils.h"
#include "../parser/parser_util.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistdio.h>

void test_lexer_output(ArenaAlloc *alloc, char *og_buf, Token **tokens,
                       size_t buf_size, size_t token_size) {
  printf("A work in progress.\n");
  return;
}

void print_token(Token *tok) {
  if (!tok) {
    printf("Token is null.\n");
  }

  printf("Token Start: %d, End: %d, Type: %s, Value %s.\n", tok->start,
         tok->end, token_type_to_string(tok->type), tok->value);
}

void print_lexer_output(List *tokens) {
  printf("Lexer Output Tokens:\n");
  for (size_t curr = 0; curr < tokens->size; curr++) {
    Token *t = get_item(tokens, curr);
    printf("Token Start: %d, End: %d, Type: %d, Value %s.\n", t->start, t->end,
           t->type, t->value);
  }
}

void print_node_rec(ArenaAlloc *alloc, ASTNode *node, int level) {
  for (int i = 0; i < level; i++) {
    printf("\t");
  }

  if (!node) {
    printf("Node is NULL\n");
    return;
  }

  const char *node_type = get_ast_type(node);
  const char *name = get_name_from_node(node);
  char *type_str = make_type_string(alloc, node->type);
  if (name == NULL) {
    name = "(no name)";
  }

  printf("Nodetype: %s | name: %s | start: %d | end: %d | addr: %p | type: %s",
         node_type, name, node->start, node->end, (void *)node, type_str);

  if (node->nodetype == Program) {
    size_t prog_size =
        (node->as.program.decl) ? node->as.program.decl->size : 0;
    printf(" | program children %zu\n", prog_size);

    if (node->as.program.decl) {
      for (size_t idx = 0; idx < node->as.program.decl->size; idx++) {
        ASTNode *child = get_item(node->as.program.decl, idx);
        print_node_rec(alloc, child, level + 1);
      }
    }
  } else if (node->nodetype == Func) {
    printf("\n");
    if (!node->as.func.param_list) {
      for (int i = 0; i < level + 1; i++) {
        printf("\t");
      }
      printf("No parameters\n");
    } else {
      for (uint32_t i = 0; i < node->as.func.param_list->size; i++) {
        ASTNode *param = get_item(node->as.func.param_list, i);
        print_node_rec(alloc, param, level + 2);
      }
    }

    if (!node->as.func.func_block) {
      printf("\tFunc block is null\n");
    } else {
      print_node_rec(alloc, node->as.func.func_block, level + 1);
    }
  } else if (node->nodetype == TypeCreation) {
    size_t field = (node->as.tc.fields) ? node->as.tc.fields->size : 0;
    printf(" | fields: %zu\n", field);

    if (field > 0) {
      for (size_t i = 0; i < field; i++) {
        ASTNode *child = get_item(node->as.tc.fields, i);
        print_node_rec(alloc, child, level + 1);
      }
    }
  } else if (node->nodetype == EnumCreation) {
    size_t vals = (node->as.ec.enum_vals) ? node->as.ec.enum_vals->size : 0;
    printf(" | enum elements: %zu\n", vals);

    if (vals > 0) {
      for (size_t i = 0; i < vals; i++) {
        ASTNode *child = get_item(node->as.ec.enum_vals, i);
        print_node_rec(alloc, child, level + 1);
      }
    }
  } else if (node->nodetype == EnumValue) {
    printf(" | enum val: %lld\n", node->as.ev.val);
  } else if (node->nodetype == Block) {
    size_t stmts =
        (node->as.block.statements) ? node->as.block.statements->size : 0;
    printf(" | blocksize: %zu\n", stmts);

    if (node->as.block.statements && node->as.block.statements->size > 0) {
      for (size_t i = 0; i < node->as.block.statements->size; i++) {
        ASTNode *child = get_item(node->as.block.statements, i);
        print_node_rec(alloc, child, level + 1);
      }
    }
  } else if (node->nodetype == Declaration) {
    bool glb = has_flag(&node->as.decl.flags, GLOBAL_FLAG),
         initalized = has_flag(&node->as.decl.flags, INITALIZED_FLAG),
         cons = has_flag(&node->as.decl.flags, CONSTANT_MODIFIER_FLAG),
         inline_i = has_flag(&node->as.decl.flags, INLINE_INIT_FLAG),
         cons_val = has_flag(&node->as.decl.flags, CONSTANT_VALUE_FLAG),
         used = has_flag(&node->as.decl.flags, USED_FLAG);
    printf(" | global: %s | initalized: %s | inline_init: %s | cons: %s | "
           "cons_val: %s | used: %s\n",
           (glb) ? "true" : "false", (initalized) ? "true" : "false",
           (inline_i) ? "true" : "false", (cons) ? "true" : "false",
           (cons_val) ? "true" : "false", (used) ? "true" : "false");

    if (node->type.dimensions) {
      for (size_t i = 0; i < node->type.dimensions->size; i++) {
        ASTNode *dim = get_item(node->type.dimensions, i);
        print_node_rec(alloc, dim, level + 2);
      }
    }

    print_node_rec(alloc, node->as.decl.init, level + 1);
  } else if (node->nodetype == Reference) {
    SSAValue *val = node->as.ref.val;
    if (!val) {
      printf(" | SSValue is null\n");
    } else {
      printf(" | version: %llu | llvm_val: %s\n", val->version,
             (val->llvm_value) ? "(val)" : "(null)");
    }

    for (int i = 0; i < level + 1; i++) {
      printf("\t");
    }

    if (node->as.ref.dec_node) {
      ASTNode *dec = node->as.ref.dec_node;
      printf("Dec name: %s | start: %d | end: %d | %s", get_name_from_node(dec),
             dec->start, dec->end, make_type_string(alloc, dec->type));

      bool glb = has_flag(&node->as.decl.flags, GLOBAL_FLAG),
           initalized = has_flag(&node->as.decl.flags, INITALIZED_FLAG),
           cons = has_flag(&node->as.decl.flags, CONSTANT_MODIFIER_FLAG),
           inline_i = has_flag(&node->as.decl.flags, INLINE_INIT_FLAG),
           cons_val = has_flag(&node->as.decl.flags, CONSTANT_VALUE_FLAG),
           used = has_flag(&node->as.decl.flags, USED_FLAG);
      printf(" | global: %s | initalized: %s | inline_init: %s | cons: %s | "
             "cons_val: %s | used: %s\n",
             (glb) ? "true" : "false", (initalized) ? "true" : "false",
             (inline_i) ? "true" : "false", (cons) ? "true" : "false",
             (cons_val) ? "true" : "false", (used) ? "true" : "false");
    } else {
      printf("Declaration ref is null\n");
    }
  } else if (node->nodetype == If) {
    printf("\n");
    print_node_rec(alloc, node->as.if_stmt.condition, level + 1);
    print_node_rec(alloc, node->as.if_stmt.block, level + 1);
    print_node_rec(alloc, node->as.if_stmt.else_part, level + 1);
  } else if (node->nodetype == ElseBlock) {
    size_t stmts =
        (node->as.block.statements) ? node->as.block.statements->size : 0;
    printf(" | elseblocksize: %zu\n", stmts);

    if (node->as.block.statements && node->as.block.statements->size > 0) {
      for (size_t i = 0; i < node->as.block.statements->size; i++) {
        ASTNode *child = get_item(node->as.block.statements, i);
        print_node_rec(alloc, child, level + 1);
      }
    }
  } else if (node->nodetype == ForLoop) {
    printf("\n");

    if (node->as.for_loop.inits && node->as.for_loop.inits->size > 0) {
      for (size_t i = 0; i < node->as.for_loop.inits->size; i++) {
        ASTNode *init = get_item(node->as.for_loop.inits, i);
        print_node_rec(alloc, init, level + 1);
      }
    } else {
      for (int i = 0; i <= level; i++) {
        printf("\t");
      }
      printf("There is no init for for loop\n");
    }

    print_node_rec(alloc, node->as.for_loop.cond, level + 1);

    if (node->as.for_loop.iteration && node->as.for_loop.iteration->size > 0) {
      for (size_t i = 0; i < node->as.for_loop.iteration->size; i++) {
        ASTNode *iter = get_item(node->as.for_loop.iteration, i);
        print_node_rec(alloc, iter, level + 1);
      }
    } else {
      for (int i = 0; i <= level; i++) {
        printf("\t");
      }
      printf("There is no iteration for for loop\n");
    }

    print_node_rec(alloc, node->as.for_loop.block, level + 1);
  } else if (node->nodetype == WhileLoop) {
    printf("\n");
    print_node_rec(alloc, node->as.while_loop.cond, level + 1);
    print_node_rec(alloc, node->as.while_loop.block, level + 1);
  } else if (node->nodetype == Switch) {
    printf("\n");
    print_node_rec(alloc, node->as.switch_stmt.cond, level + 1);

    if (node->as.switch_stmt.cases && node->as.switch_stmt.cases->size > 0) {

      for (size_t i = 0; i < node->as.switch_stmt.cases->size; i++) {
        ASTNode *cs = get_item(node->as.switch_stmt.cases, i);
        print_node_rec(alloc, cs, level + 1);
      }
    } else {
      for (int i = 0; i <= level; i++) {
        printf("\t");
      }
      printf("There are no cases for switch\n");
    }

    if (node->as.switch_stmt.dft) {
      print_node_rec(alloc, node, level + 1);
    } else {
      for (int i = 0; i <= level; i++) {
        printf("\t");
      }
      printf("There is no default for switch\n");
    }

    print_node_rec(alloc, node->as.while_loop.block, level + 1);
  } else if (node->nodetype == Case) {
    printf("\n");
    print_node_rec(alloc, node->as.case_stmt.cond, level + 1);
    print_node_rec(alloc, node->as.case_stmt.block, level + 1);
  } else if (node->nodetype == Break) {
    printf("\n");
  } else if (node->nodetype == Continue) {
    printf("\n");
  } else if (node->nodetype == Return) {
    printf("\n");
    print_node_rec(alloc, node->as.ret.return_val, level + 1);
  } else if (node->nodetype == Binary) {
    if (node->as.binary.op && node->as.binary.op->value) {
      printf(" | op : %s\n", node->as.binary.op->value);
    } else {
      printf(" | op is null\n");
    }

    print_node_rec(alloc, node->as.binary.left, level + 1);
    print_node_rec(alloc, node->as.binary.right, level + 1);
  } else if (node->nodetype == Unary) {
    printf(" | order: %s ", (node->as.unary.order) ? "op after" : "op first");
    if (node->as.unary.op && node->as.unary.op->value) {
      printf("| op : %s\n", node->as.unary.op->value);
    } else {
      printf("| op is null\n");
    }

    print_node_rec(alloc, node->as.unary.operand, level + 1);
  } else if (node->nodetype == FunctionCall) {
    printf("\n");

    for (int i = 0; i < level + 1; i++) {
      printf("\t");
    }

    if (node->as.func_call.func_ref) {
      ASTNode *dec = node->as.func_call.func_ref;
      size_t params =
          (dec->as.func.param_list) ? dec->as.func.param_list->size : 0;
      printf(
          "Dec name: %s | start: %d | end: %d | param count: %zu | type: %s\n",
          get_name_from_node(dec), dec->start, dec->end, params,
          make_type_string(alloc, dec->type));

      if (node->as.func_call.func_ref) {
        List *args = node->as.func_call.arguments;
        for (uint32_t idx = 0; idx < args->size; idx++) {
          ASTNode *arg = get_item(args, idx);
          print_node_rec(alloc, arg, level + 1);
        }
      }
    } else {
      printf("Function ref is null\n");
    }
  } else if (node->nodetype == Literal) {
    if (node->as.lit.literal && node->as.lit.literal->value) {
      printf(" | val: %s\n", node->as.lit.literal->value);
    } else {
      printf(" | val: (null)\n");
    }
  } else if (node->nodetype == ConstantValue) {
    printf(" | val: %lld\n", node->as.constant.val);
  } else if (node->nodetype == ArrayLiteral) {
    if (node->as.arr_lit.elements) {
      printf(" | size = %zu\n", node->as.arr_lit.elements->size);
      for (size_t idx = 0; idx < node->as.arr_lit.elements->size; idx++) {
        ASTNode *child = get_item(node->as.arr_lit.elements, idx);
        print_node_rec(alloc, child, level + 1);
      }
    } else {
      printf(" | size = %d\n", 0);
    }
  } else if (node->nodetype == Cast) {
    printf(" | cast_type: %s\n",
           (node->as.cast.is_explicit) ? "explicit" : "implicit");
    print_node_rec(alloc, node->as.cast.expr, level + 1);
  } else if (node->nodetype == Error) {
    printf(" | err_type: %s\n",
           (node->as.error.is_phantom) ? "phantom" : "error");
  } else if (node->nodetype == Phi) {
    if (!node->as.phi.value) {
      printf(" No SSAValue\n");
    } else {
      printf(" | version: %llu | llvm_val: %s\n", node->as.phi.value->version,
             (node->as.phi.value->llvm_value) ? "(val)" : "(null)");
    }

    if (node->as.phi.merge_vals && node->as.phi.merge_vals->size > 0) {
      for (size_t i = 0; i < node->as.phi.merge_vals->size; i++) {
        for (int j = 0; j < level + 1; j++) {
          printf("\t");
        }

        PhiValue *val = get_item(node->as.phi.merge_vals, i);
        if (!val || !val->val) {
          printf(" No SSAValue\n");
        } else {
          char *v_name = get_name_from_node(val->val->llvm_value);
          printf("Name %s | ", v_name);
          if (!val) {
            printf("SSAValue is null\n");
          } else {
            printf("BID: %u | version: %llu | llvm_val %s\n", val->block,
                   val->val->version,
                   (val->val->llvm_value) ? "(val)" : "(null)");
          }
        }
      }
    } else {
      for (int i = 0; i < level + 1; i++) {
        printf("\t");
      }
      printf("No merge values\n");
    }
  } else {
    printf("\n");
  }

  return;
}

void print_node_short(ArenaAlloc *alloc, ASTNode *node) {
  if (!node) {
    printf("Node is NULL\n");
    return;
  }

  const char *node_type = get_ast_type(node);
  const char *name = get_name_from_node(node);
  char *type_str = make_type_string(alloc, node->type);
  if (name == NULL) {
    name = "(no name)";
  }

  printf("Nodetype: %s | name: %s | type: %s | start: %u | end: %u", node_type,
         name, type_str, node->start, node->end);

  return;
}

// this is more like printing json
void print_pcfg(ArenaAlloc *alloc, PCFG *pcfg) {
  printf("Printing CFG\n");
  if (!pcfg || !pcfg->cfgs) {
    printf("The program cfg is null.\n");
    return;
  }

  List *cfgs = pcfg->cfgs;
  if (cfgs->size == 0) {
    printf("PCFG is empty.\n");
    return;
  }

  TLBlock *tl = get_item(cfgs, 0);
  if (!tl->stmts || tl->stmts->size == 0) {
    printf("{\n\tTop Level is empty\n}\n");
  } else {
    printf("{\n");
    for (size_t i = 0; i < tl->stmts->size; i++) {
      ASTNode *node = get_item(tl->stmts, i);
      print_node_rec(alloc, node, 1);
    }
    printf("}\n");
  }

  for (size_t i = 1; i < cfgs->size; i++) {
    CFG *cfg = get_item(cfgs, i);

    if (!cfg) {
      printf("{n\tCFG %zu Is NULL\n}", i);
      continue;
    }

    printf("{\n\tCFG %zu func name %s \n", i, get_name_from_node(cfg->dec));

    List *bblocks = cfg->bblocks;
    List *edges = cfg->edges;
    printf("\tBBlocks: {\n");
    if (!bblocks) {
      printf("\t\tCFG has no blocks.\n");
      printf("\t}\n");
    } else {
      for (size_t j = 0; j < bblocks->size; j++) {
        BBlock *blk = get_item(bblocks, j);
        printf("\t\t{\n");
        if (!blk) {
          printf("\t\t\tBlock is NULL\n");
          printf("\t\t}");
          continue;
        }

        BID id = blk->id;
        size_t stmts = (blk->stmts) ? blk->stmts->size : 0;

        // have simple non recursive print here
        printf("\t\t\tBID: %d\n\t\t\tTermType: %s\n\t\t\tStmtCount: %zu\n", id,
               term_type_str(blk), stmts);
        printf("\t\t\tIdom: ");
        if (!blk->idom) {
          printf("No immediate dominator\n");
        } else {
          printf("%u\n", blk->idom->id);
        }

        printf("\t\t\tStmts: {\n");
        if (!blk->stmts || blk->stmts->size == 0) {
          printf("\t\t\t\tThere are no statements\n");
        } else {
          for (size_t k = 0; k < blk->stmts->size; k++) {
            ASTNode *stmt = get_item(blk->stmts, k);
            print_node_rec(alloc, stmt, 4);
          }
        }
        printf("\t\t\t}\n");

        printf("\t\t\tTerminator: {\n");
        if (!blk->terminator) {
          printf("\t\t\t\tTerminator is null\n");
        } else {
          print_node_rec(alloc, blk->terminator, 4);
        }
        printf("\t\t\t}\n");

        printf("\t\t\tDominator Frontier: {\n");
        if (!blk->dom_frontier || blk->dom_frontier->size == 0) {
          printf("\t\t\t\tNo frontier\n");
        } else {
          for (size_t k = 0; k < blk->dom_frontier->size; k++) {
            printf("\t\t\t\t");
            BBlock *dom = get_item(blk->dom_frontier, k);
            if (!dom) {
              printf("No block here\n");
            } else {
              printf("BID: %u\n", dom->id);
            }
          }
        }
        printf("\t\t\t}\n");

        printf("\t\t\tDominator Children: {\n");
        if (!blk->dom_frontier || blk->dom_children->size == 0) {
          printf("\t\t\t\tNo children\n");
        } else {
          for (size_t k = 0; k < blk->dom_children->size; k++) {
            printf("\t\t\t\t");
            BBlock *dom = get_item(blk->dom_children, k);
            if (!dom) {
              printf("No block here\n");
            } else {
              printf("BID: %u\n", dom->id);
            }
          }
        }
        printf("\t\t\t}\n");

        printf("\t\t\tInEdges: {\n");
        if (!blk->in_edges || blk->in_edges->size == 0) {
          printf("\t\t\t\tNo in edges\n");
        } else {
          for (size_t k = 0; k < blk->in_edges->size; k++) {
            printf("\t\t\t\t");
            print_edge(get_item(blk->in_edges, k));
          }
        }
        printf("\t\t\t}\n");

        printf("\t\t\tOutEdges: {\n");
        if (!blk->out_edges || blk->out_edges->size == 0) {
          printf("\t\t\t\tNo out edges\n");
        } else {
          for (size_t k = 0; k < blk->out_edges->size; k++) {
            printf("\t\t\t\t");
            print_edge(get_item(blk->out_edges, k));
          }
        }
        printf("\t\t\t}\n");

        printf("\t\t}\n");
      }
    }
    printf("\t}\n");

    printf("\tEdges: {\n");
    if (!edges || edges->size == 0) {
      printf("\t\tThere are no edges\n");
    } else {
      for (size_t j = 0; j < edges->size; j++) {
        printf("\t\t");
        print_edge(get_item(edges, j));
      }
      printf("\t}\n");
    }
    printf("}\n");
  }
}

void print_edge(Edge *edge) {
  if (!edge) {
    printf("{ This is not an edge check the code }\n");
    return;
  }

  EID eid = edge->id;
  const char *et = edge_type_str(edge);
  BID srcid = (edge->src) ? edge->src->id : LIMINAL_INVALID_POSITION;
  BID dstid = (edge->src) ? edge->dst->id : LIMINAL_INVALID_POSITION;
  printf("{EDID: %d, Type: %s, Source: %d, Destination: %d}\n", eid, et, srcid,
         dstid);
}

void print_variables(ArenaAlloc *alloc, List *list) {
  if (!list) {
    printf("Variables is empty\n");
  }

  for (size_t i = 0; i < list->size; i++) {
    SSAVariables *var = get_item(list, i);
    if (!var) {
      printf("{\n\tVariable is null\n}\n");
      continue;
    }

    printf("{\n\tNext Version: %llu \n", var->version);
    printf("\tDecl: { ");
    print_node_short(alloc, var->dec);
    printf(" }\n");

    if (!var->stack || var->stack->size == 0) {
      printf("\tStack: {\tStack is empty\t}\n");
    } else {
      printf("\tStack: {\n");
      for (size_t j = 0; j < var->stack->size; j++) {
        SSAValue *val = get_item(var->stack, j);
        if (!val) {
          printf("\t\tValue is null\n");
        } else {
          printf("\t\tVersion: %llu | Value: %s", val->version,
                 (val->llvm_value) ? "(val)" : "(null)");
        }
      }
    }

    printf("}\n");
  }
}

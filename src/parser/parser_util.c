#include "./parser_util.h"
#include "../diagnostics/print_output.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int user_type_compare(const void *a, const void *b, void *udata) {
  char *a_str = *(char **)a;
  char *b_str = *(char **)b;

  return strcmp(a_str, b_str);
}

uint64_t user_type_hash(const void *item, uint64_t seed0, uint64_t seed1) {
  char *str = *(char **)item;
  size_t len = (str) ? strlen(str) : 0;
  return hashmap_sip(str, len, seed0, seed1);
}

Token *get_previous(ParserContext *cntxt) {
  if (!cntxt || !cntxt->handler) {
    return NULL;
  }

  token_handler *handler = cntxt->handler;
  if (!handler->tokens || handler->tokens->size == 0 || handler->current == 0) {
    return NULL;
  }

  if (handler->current - 1 >= handler->tokens->size) {
    return get_item(handler->tokens, handler->tokens->size - 1);
  }

  return get_item(handler->tokens, handler->current - 1);
}

Token *get_current(ParserContext *cntxt) {
  token_handler *handler = cntxt->handler;
  if (handler->current > handler->tokens->size) {
    return get_item(handler->tokens, handler->tokens->size - 1);
  }

  return get_item(handler->tokens, handler->current);
}

Token *peek(ParserContext *cntxt) {
  token_handler *handler = cntxt->handler;
  if (handler->current + 1 >= handler->tokens->size) {
    return peek_back(handler->tokens);
  }

  return get_item(handler->tokens, handler->current + 1);
}

bool match(ParserContext *cntxt, TokenType tok_type) {
  return get_current(cntxt)->type == tok_type;
}

bool match_or_end(ParserContext *cntxt, TokenType type) {
  return match(cntxt, type) || match(cntxt, TOKEN_EOF);
}

bool match_peek(ParserContext *cntxt, TokenType tok_type) {
  return peek(cntxt)->type == tok_type;
}

bool consume(ParserContext *cntxt, TokenType tok_type) {
  if (match(cntxt, tok_type)) {
    increment(cntxt);
    return true;
  }
  return false;
}

bool expect(ParserContext *cntxt, TokenType expected, const char *msg) {
  if (!consume(cntxt, expected)) {
    uint32_t pos = get_current(cntxt)->start;
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR, msg, pos, pos,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    return false;
  }

  return true;
}

void increment(ParserContext *cntxt) {
  token_handler *handler = cntxt->handler;
  if (handler->tokens->size == 0 ||
      handler->tokens->size - 1 == handler->current) {
    return;
  }

  handler->current++;
  return;
}

bool empty(ParserContext *cntxt) {
  return cntxt->handler->current >= cntxt->handler->tokens->size;
}

bool forward_progress(ParserContext *cntxt, size_t prev, size_t current) {
  if (prev == current) {
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_WARNING,
              "parser made no progress skipping", get_current(cntxt)->start,
              get_current(cntxt)->end, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
    increment(cntxt);
    return false;
  }

  return true;
}

// add punctation like parenthesis and bracket ?
size_t get_binding_power(Token *token) {
  if (!token) {
    return 0;
  } else if (token->type == TOKEN_EQU || token->type == TOKEN_PLUSEQ ||
             token->type == TOKEN_MINUSEQ || token->type == TOKEN_ASTERISKEQ ||
             token->type == TOKEN_BACKSLASHEQ || token->type == TOKEN_XOREQ ||
             token->type == TOKEN_ANDEQ || token->type == TOKEN_OREQ ||
             token->type == TOKEN_MODULOEQ) {
    return 10;
  } else if (token->type == TOKEN_OROR) {
    return 20;
  } else if (token->type == TOKEN_ANDAND) {
    return 30;
  } else if (token->type == TOKEN_OR) {
    return 40;
  } else if (token->type == TOKEN_XOR) {
    return 50;
  } else if (token->type == TOKEN_AND) {
    return 60;
  } else if (token->type == TOKEN_EQEQ || token->type == TOKEN_EXCLAMEQ) {
    return 70;
  } else if (token->type == TOKEN_GREATER || token->type == TOKEN_GREATEROREQ ||
             token->type == TOKEN_LESS || token->type == TOKEN_LESSOREQ) {
    return 80;
  } else if (token->type == TOKEN_PLUS || token->type == TOKEN_MINUS) {
    return 90;
  } else if (token->type == TOKEN_ASTERISK || token->type == TOKEN_BACKSLASH ||
             token->type == TOKEN_MODULO) {
    return 100;
  } else if (token->type == TOKEN_PLUSPLUS || token->type == TOKEN_MINUSMINUS) {
    return 110;
  } else if (token->type == TOKEN_PERIOD || token->type == TOKEN_LEFT_ARROW) {
    return 120;
  }

  return 0;
}

void recover_parse(ParserContext *cntxt, enum RecoveryContext context) {
  if (!cntxt->handler) {
    return;
  }

  while (get_current(cntxt) &&
         !valid_recovery_token(get_current(cntxt), context)) {
    increment(cntxt);
  }
}

bool valid_recovery_token(Token *token, enum RecoveryContext context) {
  if (!token) {
    return false;
  }

  switch (context) {
  case LIMINAL_PARSER_STATEMENT_CONTEXT:
  case LIMINAL_PARSER_RETURN_CONTEXT:
  case LIMINAL_PARSER_EXPRESSION_CONTEXT:
    return token->type == TOKEN_SEMICOLON || token->type == TOKEN_RBRACE ||
           token->type == TOKEN_EOF;

  case LIMINAL_PARSER_DECLARATION_CONTEXT:
    return token->type == TOKEN_SEMICOLON || token->type == TOKEN_COMMA ||
           token->type == TOKEN_RBRACE || token->type == TOKEN_EOF;

  case LIMINAL_PARSER_BLOCK_CONTEXT:
    return token->type == TOKEN_RBRACE || token->type == TOKEN_EOF;

  case LIMINAL_PARSER_IF_CONTEXT:
    return token->type == TOKEN_LBRACE || token->type == TOKEN_RBRACE ||
           token->type == TOKEN_EOF;

  case LIMINAL_PARSER_FUNCTION_DEFINITION_CONTEXT:
    return token->type == TOKEN_LBRACE || token->type == TOKEN_RBRACE ||
           token->type == TOKEN_EOF;

  case LIMINAL_PARSER_ARRAY_CONTEXT:
    return token->type == TOKEN_RBRACKET || token->type == TOKEN_SEMICOLON ||
           token->type == TOKEN_EOF;

  case LIMINAL_PARSER_FUNCTION_CALL_CONTEXT:
    return token->type == TOKEN_RPAREN || token->type == TOKEN_SEMICOLON ||
           token->type == TOKEN_EOF;
  case LIMINAL_FOR_LOOP_ITERATION_CONTEXT:
    return token->type == TOKEN_RPAREN || token->type == TOKEN_LBRACE;
  default:
    return token->type == TOKEN_EOF;
  }
}

ASTNode *make_error_node(ArenaAlloc *alloc, ParserContext *cntxt,
                         ASTNode *parent) {
  ASTNode *node = arena_malloc(alloc, sizeof(ASTNode));
  node->nodetype = Error;
  node->parent = parent;
  node->type.base = TYPE_UNRESOLVED;
  node->as.error.is_phantom = false;

  Token *tok = get_current(cntxt);
  if (tok) {
    node->start = tok->start;
    node->end = tok->end;
  }
  increment(cntxt);

  return node;
}

ASTNode *make_phantom_node(ArenaAlloc *alloc, ParserContext *cntxt,
                           ASTNode *parent) {
  ASTNode *node = arena_malloc(alloc, sizeof(ASTNode));
  node->nodetype = Error;
  node->parent = parent;
  node->type.base = TYPE_UNRESOLVED;
  node->as.error.is_phantom = true;

  Token *tok = get_current(cntxt);
  if (tok) {
    node->start = tok->start;
    node->end = tok->end;
  }

  return node;
}

bool is_type(TokenType type) {
  switch (type) {
  case TOKEN_TYPE_INT8:
  case TOKEN_TYPE_INT16:
  case TOKEN_TYPE_INT24:
  case TOKEN_TYPE_INT32:
  case TOKEN_TYPE_INT48:
  case TOKEN_TYPE_INT64:
  case TOKEN_TYPE_UINT8:
  case TOKEN_TYPE_UINT16:
  case TOKEN_TYPE_UINT24:
  case TOKEN_TYPE_UINT32:
  case TOKEN_TYPE_UINT48:
  case TOKEN_TYPE_UINT64:
  case TOKEN_TYPE_BOOLEAN:
  case TOKEN_TYPE_STRING:
  case TOKEN_TYPE_CHARACTER:
  case TOKEN_TYPE_FP16:
  case TOKEN_TYPE_FP32:
  case TOKEN_TYPE_FP64:
  case TOKEN_TYPE_VOID:
    return true;
  default:
    return false;
  }
}

bool is_user_type(ParserContext *cntxt, char *str) {
  if (!str) {
    return false;
  }

  char **res = hashmap_get(cntxt->user_types, &str);
  return res;
}

bool is_valid_type(ParserContext *cntxt, Token *t) {
  if (!t) {
    return false;
  }

  return is_type(t->type) || is_user_type(cntxt, t->value);
}

bool is_assign_op(TokenType type) {
  switch (type) {
  case TOKEN_EQU:
  case TOKEN_XOREQ:
  case TOKEN_OREQ:
  case TOKEN_ANDEQ:
  case TOKEN_PLUSEQ:
  case TOKEN_MINUSEQ:
  case TOKEN_MODULOEQ:
  case TOKEN_ASTERISKEQ:
  case TOKEN_BACKSLASHEQ:
  case TOKEN_SHIFTLEFTEQU:
  case TOKEN_SHIFTRIGHTEQU:
    return true;
  default:
    return false;
  }
}

bool is_unary_op(TokenType type) {
  switch (type) {
  case TOKEN_MINUSMINUS:
  case TOKEN_PLUSPLUS:
  case TOKEN_PLUS:
  case TOKEN_MINUS:
  case TOKEN_EXCLAM:
  case TOKEN_BIT_NOT:
    return true;
  default:
    return false;
  }
}

bool is_postfix_op(TokenType type) {
  switch (type) {
  case TOKEN_MINUSMINUS:
  case TOKEN_PLUSPLUS:
    return true;
  default:
    return false;
  }
}

LiminalType make_unresolved_type(void) {
  return (LiminalType){
      .base = TYPE_UNRESOLVED,
      .dimensions = NULL,
      .resolved_type = NULL,
      .depth = 0,
      .name = NULL,
  };
}

// make this better
ASTNode *make_typed_node(ArenaAlloc *alloc, LiminalASTType type,
                         ASTNode *parent) {
  ASTNode *node = arena_malloc(alloc, sizeof(ASTNode));
  node->nodetype = type;
  node->parent = parent;
  node->start = 0;
  node->end = 0;
  node->type = make_unresolved_type();

  return node;
}

ASTNode *one_line_block(ParserContext *cntxt, ASTNode *parent) {
  ASTNode *block = make_typed_node(cntxt->alloc, Block, parent);
  List *stmts = create_list(cntxt->alloc, 1);
  ASTNode *stmt = parse_statement(cntxt, block);
  add_child(cntxt->alloc, stmts, stmt);
  block->as.block.statements = stmts;
  return block;
}

ASTNode *zero_line_block(ArenaAlloc *alloc, ASTNode *parent) {
  ASTNode *block = make_typed_node(alloc, Block, parent);
  block->as.block.statements = create_list(alloc, 0);
  return block;
}

void add_child(ArenaAlloc *alloc, List *parent, ASTNode *child) {
  if (!child || !parent) {
    return;
  }

  List *v = NULL;
  if (child->nodetype == ExprStmt) {
    v = child->as.expr_stmt.expr;
  } else if (child->nodetype == DeclarationList) {
    v = child->as.decls.decls;
  }

  (v) ? append_list(alloc, parent, v) : insert_item(alloc, parent, child);
}

void increment_depth(ParserContext *cntxt) {
  if (!cntxt || !cntxt->handler) {
    return;
  }

  cntxt->handler->depth++;
}

bool reached_max_depth(ParserContext *cntxt) {
  if (!cntxt || !cntxt->handler) {
    return false;
  }

  if (cntxt->handler->depth >= LIMINAL_MAX_PARSE_DEPTH) {
    diag_emit(cntxt->alloc, cntxt->diagnostic, LIMINAL_ERROR,
              "Liminal has a maximum parse depth of 200",
              get_current(cntxt)->start, get_current(cntxt)->start,
              LIMINAL_INVALID_POSITION, LIMINAL_INVALID_POSITION);
    decrement_depth(cntxt);
    return true;
  }

  return false;
}

void decrement_depth(ParserContext *cntxt) {
  if (!cntxt || !cntxt->handler) {
    return;
  }

  if (cntxt->handler->depth == 0) {
    printf("there are extra decrements\n");
    return;
  }

  cntxt->handler->depth--;
}

void set_flag(uint8_t *flags, uint8_t flag) {
  if (!flags) {
    return;
  }

  *flags |= flag;
}

void clear_flag(uint8_t *flags, uint8_t flag) {
  if (!flags) {
    return;
  }

  *flags &= ~flag;
}

bool has_flag(uint8_t *flags, uint8_t flag) {
  if (!flags) {
    return false;
  }

  return (*flags & flag) != 0;
}

#include "../diagnostics/diagnostic.h"
#include "../general/arena_alloc.h"
#include "../general/list.h"
#include "../include/ast.h"
#include "../include/token.h"
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#ifndef PARSER_UTIL_H
#define PARSER_UTIL_H

#ifdef __cplusplus
extern "C" {
#endif

// evntually have a general file that is getting info from the AST in the
// include folder

#define LIMINAL_MAX_PARSE_DEPTH 200

typedef struct {
  ArenaAlloc *alloc;
  Diagnostic *diagnostic;
  token_handler *handler;
  Hashmap *user_types;
} ParserContext;

int user_type_compare(const void *a, const void *b, void *udata);
uint64_t user_type_hash(const void *item, uint64_t seed0, uint64_t seed1);

Token *get_previous(ParserContext *cntxt);
Token *get_current(ParserContext *cntxt);
Token *peek(ParserContext *cntxt);
bool match(ParserContext *cntxt, TokenType tok_type);
bool match_or_end(ParserContext *cntxt, TokenType type);
bool match_peek(ParserContext *cntxt, TokenType tok_type);
bool consume(ParserContext *cntxt, TokenType tok_type);
bool expect(ParserContext *cntxt, TokenType expected, const char *msg);
void increment(ParserContext *cntxt);
bool empty(ParserContext *cntxt);
bool forward_progress(ParserContext *cntxt, size_t prev, size_t current);

size_t get_binding_power(Token *token);

void recover_parse(ParserContext *cntxt, enum RecoveryContext context);
bool valid_recovery_token(Token *token, enum RecoveryContext context);
ASTNode *make_error_node(ArenaAlloc *alloc, ParserContext *cntxt,
                         ASTNode *parent);
ASTNode *make_phantom_node(ArenaAlloc *alloc, ParserContext *cntxt,
                           ASTNode *parent);

bool is_type(TokenType type);
bool is_user_type(ParserContext *cntxt, char *str);
bool is_valid_type(ParserContext *cntxt, Token *t);
bool is_assign_op(TokenType type);
bool is_unary_op(TokenType type);
bool is_postfix_op(TokenType type);

LiminalType make_unresolved_type(void);
ASTNode *make_clean_node(ArenaAlloc *alloc); // think about this
ASTNode *make_typed_node(ArenaAlloc *alloc, LiminalASTType type,
                         ASTNode *parent);
ASTNode *one_line_block(ParserContext *cntxt, ASTNode *parent);
ASTNode *zero_line_block(ArenaAlloc *alloc, ASTNode *parent);
void add_child(ArenaAlloc *alloc, List *parent, ASTNode *child);

void increment_depth(ParserContext *cntxt);
bool reached_max_depth(ParserContext *cntxt);
void decrement_depth(ParserContext *cntxt);

void set_flag(uint8_t *flags, uint8_t flag);
void clear_flag(uint8_t *flags, uint8_t flag);
bool has_flag(uint8_t *flags, uint8_t flag);

#ifdef __cplusplus
}
#endif

#endif

#include "../diagnostics/print_output.h"
#include "../general/stack.h"
#include "../lexer/Lexer.h"
#include "../parser/parser.h"
#include <stdint.h>

#ifndef ANALYZER_UTIL_H
#define ANALYZER_UTIL_H

#ifdef __cplusplus
extern "C" {
#endif

#define IN_LOOP 0x80
#define EVERY_PATH_RETURNS 0x40
#define ANY_BREAK 0x20
#define EVERY_PATH_BREAKS 0x10
#define INFINITE_LOOP 0x08

typedef struct {
  LiminalBaseType type;
  char *name;
} CurrentFunction;

typedef struct {
  Stack *scope_stack;
  ASTNode *current_function;
  ArenaAlloc *alloc;
  Diagnostic *diagnostic;
  Hashmap *user_types;
  uint8_t flags;
} Analyze;

typedef enum SearchScopes {
  SCOPE_ALL,    // through everything
  SCOPE_GLOBAL, // check the first scope if there
  SCOPE_LOCAL,  // check current scope
} SearchScopes;

// change everything with TokenType -> Token
int symbol_compare(const void *a, const void *b, void *udata);
uint64_t symbol_hash(const void *item, uint64_t seed0, uint64_t seed1);
int type_compare(const void *a, const void *b, void *udata);
uint64_t type_hash(const void *item, uint64_t seed0, uint64_t seed1);
int field_compare(const void *a, const void *b, void *udata);
uint64_t field_hash(const void *item, uint64_t seed0, uint64_t seed1);

void enter_scope(Analyze *analyzer);
void exit_scope(Analyze *analyzer);

bool check_assignment(Analyze *analyzer, LiminalType type1, LiminalType type2);
bool check_base(LiminalType type1, LiminalType type2);
bool check_depth(LiminalType type1, LiminalType type2);
bool check_dimensions(Analyze *analyzer, LiminalType type1, LiminalType type2);

bool is_same_type(LiminalType type1, LiminalType type2);

int compare_liminal_types(ArenaAlloc *alloc, Diagnostic *diagnostic,
                          LiminalType type1, LiminalType type2);

// Change this to LiminalType
LiminalType resolve_promotion_type(ArenaAlloc *alloc, Diagnostic *diagnostic,
                                   LiminalType left, LiminalType right);

bool valid_binary(Analyze *analyzer, LiminalType type1, LiminalType type2,
                  TokenType op);
TokenType simplify_operator(TokenType op);

bool is_binary_op(TokenType op_type); // this is lexer ?
bool is_comparison_op(TokenType op_type);
bool is_shift_op(TokenType op_type);

bool is_node_constant(ASTNode *node);
bool is_foldable_constant(ASTNode *node);
bool declare_type(Analyze *analyzer, UserType *type);
UserType *find_type(Analyze *analyzer, UserType *type);
bool declare_field(Hashmap *fields, Field *field);
Field *find_field(Hashmap *fields, Field *field);

void get_start_and_end_name(ASTNode *node, uint32_t *start, uint32_t *end);
bool is_enum(Analyze *analyzer, ASTNode *node);

bool declare_symbol(Analyze *analyzer, ASTNode *node);
ASTNode *lookup_symbol(Analyze *analyzer, ASTNode *node, SearchScopes scope);

bool valid_character(Token *t, uint32_t *val);
bool is_negative(LiminalType type, ConstantNode constant);

bool valid_for_hex(char c);
uint32_t get_hex_val(char c);

ConstantNode cast_constant(ConstantNode val, LiminalType og_type,
                           LiminalType nw_type);
int64_t get_signed_value(ConstantNode c, LiminalType t);
uint64_t get_unsigned_value(ConstantNode c, LiminalType t);
uint64_t sign_extend(uint64_t value, size_t width);
uint64_t magnitude(int64_t value);

void check_value(Analyze *analyzer, LiminalType type, ConstantNode *val,
                 LiminalType nw_type, uint32_t start, uint32_t end);
void check_type(Analyze *analyzer, LiminalType type, LiminalType nw_type,
                uint32_t start, uint32_t end);

#ifdef __cplusplus
}
#endif

#endif

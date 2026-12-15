#include "./semantic_utils.h"
#include "../diagnostics/diagnostic_helper.h"
#include "../general/hashmap.h"
#include "../include/floats.h"
#include "../include/limits.h"
#include "../parser/parser_util.h"
#include "./evaluator.h"
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdnoreturn.h>
#include <string.h>
#include <unistd.h>
#include <unistdio.h>

// these need to be fixed
int symbol_compare(const void *a, const void *b, void *udata) {
  ASTNode *a_node = *(ASTNode **)a;
  ASTNode *b_node = *(ASTNode **)b;
  char *a_name = get_name_from_node(a_node);
  char *b_name = get_name_from_node(b_node);

  return strcmp(a_name, b_name);
}

uint64_t symbol_hash(const void *item, uint64_t seed0, uint64_t seed1) {
  ASTNode *node = *(ASTNode **)item;
  char *name = get_name_from_node(node);
  size_t len = (name) ? strlen(name) : 0;
  return hashmap_sip(name, len, seed0, seed1);
}

int type_compare(const void *a, const void *b, void *udata) {
  UserType *a_type = *(UserType **)a;
  UserType *b_type = *(UserType **)b;
  char *a_name = a_type->name;
  char *b_name = b_type->name;
  return strcmp(a_name, b_name);
}

uint64_t type_hash(const void *item, uint64_t seed0, uint64_t seed1) {
  UserType *type = *(UserType **)item;
  size_t len = (type && type->name) ? strlen(type->name) : 0;
  return hashmap_sip(type->name, len, seed0, seed1);
}

int field_compare(const void *a, const void *b, void *udata) {
  Field *a_field = *(Field **)a;
  Field *b_field = *(Field **)b;
  char *a_name = a_field->name;
  char *b_name = b_field->name;
  return strcmp(a_name, b_name);
}

uint64_t field_hash(const void *item, uint64_t seed0, uint64_t seed1) {
  Field *field = *(Field **)item;
  size_t len = (field && field->name) ? strlen(field->name) : 0;
  return hashmap_sip(field->name, len, seed0, seed1);
}

void enter_scope(Analyze *analyzer) {
  if (!analyzer || !analyzer->scope_stack) {
    return;
  }

  Hashmap *new_scope = hashmap_new(sizeof(ASTNode *), 0, 0, 0, symbol_hash,
                                   symbol_compare, NULL, NULL);
  push_scope(analyzer->alloc, analyzer->scope_stack, new_scope);
}

void exit_scope(Analyze *analyzer) {
  if (!analyzer || !analyzer->scope_stack) {
    return;
  }

  Hashmap *removed = peek_scope(analyzer->scope_stack);
  pop_scope(analyzer->scope_stack);
  if (!removed) {
    return;
  }

  hashmap_free(removed);
}

bool check_assignment(Analyze *analyzer, LiminalType type1, LiminalType type2) {
  if (!check_base(type1, type2)) {

    return false;
  }

  if (!check_depth(type1, type2)) {

    return false;
  }

  if (!check_dimensions(analyzer, type1, type2)) {

    return false;
  }

  return true;
}

bool check_base(LiminalType type1, LiminalType type2) {
  if (type1.base == TYPE_USER && type2.base == TYPE_USER) {
    return (strcmp(type1.resolved_type->name, type2.resolved_type->name) == 0);
  } else if (type1.base == TYPE_USER || type2.base == TYPE_USER) {
    return false;
  }

  if (type1.base == type2.base) {
    return true;
  }

  if (type1.base == TYPE_STRING && type2.base == TYPE_CHARACTER) {
    return true;
  } else if (type1.base == TYPE_STRING) {
    return false;
  } else if (type2.base == TYPE_STRING) {
    return false;
  }

  if (type1.base == TYPE_VOID || type2.base == TYPE_VOID) {
    if (type1.base != TYPE_VOID || type2.base != TYPE_VOID) {
      return false;
    }
  }

  return true;
}

bool check_depth(LiminalType type1, LiminalType type2) {
  return type1.depth == type2.depth;
}

bool check_dimensions(Analyze *analyzer, LiminalType type1, LiminalType type2) {
  size_t dim1_size = (type1.dimensions) ? type1.dimensions->size : 0;
  size_t dim2_size = (type2.dimensions) ? type2.dimensions->size : 0;
  if (dim1_size != dim2_size) {
    return false;
  }

  for (size_t i = 0; i < dim1_size; i++) {
    ASTNode *dim1 = get_item(type1.dimensions, i);
    ASTNode *dim2 = get_item(type2.dimensions, i);

    if (!is_node_constant(dim1) || !is_node_constant(dim2)) {
      continue;
    }

    if (dim1->type.base == TYPE_INVALID || dim2->type.base == TYPE_INVALID) {
      continue;
    }

    ConstantNode val1 = evaluate(analyzer->alloc, analyzer->diagnostic, dim1);
    ConstantNode val2 = evaluate(analyzer->alloc, analyzer->diagnostic, dim2);
    if (val1.val != val2.val) {
      return false;
    }
  }

  return true;
}

bool is_same_type(LiminalType type1, LiminalType type2) {
  if (type1.base != type2.base) {
    return false;
  }

  if (type1.base == TYPE_USER &&
      strcmp(type1.resolved_type->name, type2.resolved_type->name)) {
    return false;
  }

  if (type1.depth != type2.depth) {
    return false;
  }

  size_t dim1_size = (type1.dimensions) ? type1.dimensions->size : 0;
  size_t dim2_size = (type2.dimensions) ? type2.dimensions->size : 0;
  if (dim1_size != dim2_size) {
    return false;
  }

  for (size_t i = 0; i < dim1_size; i++) {
    ASTNode *dim1 = get_item(type1.dimensions, i);
    ASTNode *dim2 = get_item(type2.dimensions, i);

    if (dim1->nodetype == ConstantValue && dim2->nodetype == ConstantValue &&
        dim1->as.constant.val != dim2->as.constant.val) {
      return false;
    }
  }

  return true;
}

int compare_liminal_types(ArenaAlloc *alloc, Diagnostic *diagnostic,
                          LiminalType type1, LiminalType type2) {
  size_t t1_dim = (type1.dimensions) ? type1.dimensions->size : 0;
  size_t t2_dim = (type1.dimensions) ? type2.dimensions->size : 0;

  if (t1_dim > t2_dim) {
    return 1;
  } else if (t2_dim > t1_dim) {
    return -1;
  } else {
    for (size_t i = 0; i < t1_dim; i++) {
      ASTNode *dim1 = get_item(type1.dimensions, i);
      ASTNode *dim2 = get_item(type2.dimensions, i);

      if (!is_node_constant(dim1) || !is_node_constant(dim2)) {
        continue;
      }

      if (dim1->type.base == TYPE_INVALID || dim2->type.base == TYPE_INVALID) {
        continue;
      }

      ConstantNode val1 = evaluate(alloc, diagnostic, dim1);
      ConstantNode val2 = evaluate(alloc, diagnostic, dim2);
      if (val1.val > val2.val) {
        return 1;
      } else if (val1.val < val2.val) {
        return -1;
      }
    }
  }

  if (type1.depth > type2.depth) {
    return 1;
  } else if (type1.depth < type2.depth) {
    return -1;
  }

  if (type1.base == type2.base) {
    return 0;
  }

  if (type1.base == TYPE_STRING) {
    return 1;
  } else if (type2.base == TYPE_STRING) {
    return -1;
  }

  if (type1.base == TYPE_FP64) {
    return 1;
  } else if (type2.base == TYPE_FP64) {
    return -1;
  }

  size_t first_size = liminal_type_size(type1.base);
  size_t second_size = liminal_type_size(type2.base);
  if (first_size > second_size) {
    return 1;
  } else if (first_size < second_size) {
    return -1;
  }

  if (is_type_signed(type1.base) && !is_type_signed(type2.base)) {
    return -1;
  }

  if (!is_type_signed(type1.base) && is_type_signed(type2.base)) {
    return 1;
  }

  return 0;
}

LiminalType resolve_promotion_type(ArenaAlloc *alloc, Diagnostic *diagnostic,
                                   LiminalType left, LiminalType right) {
  if (left.base == right.base) {
    return left;
  }

  if (compare_liminal_types(alloc, diagnostic, left, right) == 1) {
    return left;
  } else {
    return right;
  }
}

// ref/pointer etc
bool valid_binary(Analyze *analyzer, LiminalType type1, LiminalType type2,
                  TokenType op) {
  if (!is_binary_op(op)) {
    return false;
  }

  if (type1.base == TYPE_INVALID || type2.base == TYPE_INVALID) {
    return false;
  }

  if (op == TOKEN_EQU) {
    return check_assignment(analyzer, type1, type2);
  }

  // dimensions check

  if (type1.base == TYPE_STRING || type2.base == TYPE_STRING) {
    return false;
  }

  return true;
}

// is accessor unary
bool valid_unary(LiminalType type, TokenType op) {
  if (!is_unary_op(op)) {
    return false;
  }

  // check dimensions
  if (type.base == TYPE_STRING) {
    return false;
  }

  if ((type.base == TYPE_FP64) && op == TOKEN_BIT_NOT) {
    return false;
  }

  return true;
}

TokenType simplify_operator(TokenType op) {
  switch (op) {
  case TOKEN_XOREQ:
    return TOKEN_XOR;
  case TOKEN_ANDEQ:
    return TOKEN_AND;
  case TOKEN_OREQ:
    return TOKEN_OR;
  case TOKEN_PLUSEQ:
    return TOKEN_PLUS;
  case TOKEN_MINUSEQ:
    return TOKEN_MINUS;
  case TOKEN_MODULOEQ:
    return TOKEN_MODULO;
  case TOKEN_ASTERISKEQ:
    return TOKEN_ASTERISK;
  case TOKEN_BACKSLASHEQ:
    return TOKEN_BACKSLASH;
  case TOKEN_SHIFTRIGHTEQU:
    return TOKEN_SHIFTRIGHT;
  case TOKEN_SHIFTLEFTEQU:
    return TOKEN_SHIFTLEFT;
  default:
    return op;
  }
}

bool is_binary_op(TokenType op_type) {
  switch (op_type) {
  case TOKEN_MINUS:
  case TOKEN_PLUS:
  case TOKEN_ASTERISK:
  case TOKEN_BACKSLASH:
  case TOKEN_MODULO:
  case TOKEN_SHIFTLEFT:
  case TOKEN_SHIFTRIGHT:
  case TOKEN_OR:
  case TOKEN_XOR:
  case TOKEN_AND:
  case TOKEN_GREATER:
  case TOKEN_LESS:
  case TOKEN_GREATEROREQ:
  case TOKEN_LESSOREQ:
  case TOKEN_EXCLAMEQ:
  case TOKEN_EQEQ:
  case TOKEN_OROR:
  case TOKEN_ANDAND:
    return true;
  default:
    return false;
  }
}

bool is_comparison_op(TokenType op_type) {
  switch (op_type) {
  case TOKEN_EQEQ:
  case TOKEN_GREATER:
  case TOKEN_GREATEROREQ:
  case TOKEN_LESS:
  case TOKEN_LESSOREQ:
  case TOKEN_EXCLAMEQ:
    return true;
  default:
    return false;
  }
}

bool is_shift_op(TokenType op_type) {
  switch (op_type) {
  case TOKEN_SHIFTLEFT:
  case TOKEN_SHIFTRIGHT:
  case TOKEN_SHIFTLEFTEQU:
  case TOKEN_SHIFTRIGHTEQU:
    return true;
  default:
    return false;
  }
}

bool declare_type(Analyze *analyzer, UserType *type) {
  if (!type) {
    return false;
  }
  UserType *exists = find_type(analyzer, type);
  if (exists) {
    return false;
  }

  hashmap_set(analyzer->user_types, &type);
  return true;
}

UserType *find_type(Analyze *analyzer, UserType *type) {
  if (type == NULL) {
    return NULL;
  }

  UserType **res = (UserType **)hashmap_get(analyzer->user_types, &type);
  return (res) ? *res : NULL;
}

bool declare_field(Hashmap *fields, Field *field) {
  Field *exists = find_field(fields, field);
  if (exists) {
    return false;
  }

  hashmap_set(fields, &field);
  return true;
}

Field *find_field(Hashmap *fields, Field *field) {
  if (field == NULL) {
    return NULL;
  }

  if (!fields) {
    return NULL;
  }

  Field **res = (Field **)hashmap_get(fields, &field);
  return (res) ? *res : NULL;
}

void get_start_and_end_name(ASTNode *node, uint32_t *start, uint32_t *end) {
  if (node->nodetype == FunctionCall && node->as.func_call.func_name) {
    *start = node->as.func_call.func_name->start;
    *end = node->as.func_call.func_name->end;
  }

  if (node->nodetype == Reference && node->as.ref.name) {
    *start = node->as.ref.name->start;
    *end = node->as.ref.name->end;
  }

  if (node->nodetype == Func && node->as.func.name) {
    *start = node->as.func.name->start;
    *end = node->as.func.name->end;
  }

  if (node->nodetype == Declaration && node->as.decl.name) {
    *start = node->as.decl.name->start;
    *end = node->as.decl.name->end;
  }

  if (node->nodetype == TypeCreation && node->as.tc.type_name) {
    *start = node->as.tc.type_name->start;
    *end = node->as.tc.type_name->end;
  }

  if (node->nodetype == EnumCreation && node->as.ec.enum_name) {
    *start = node->as.ec.enum_name->start;
    *end = node->as.ec.enum_name->end;
  }

  if (node->nodetype == EnumValue && node->as.ev.val_str) {
    *start = node->as.ev.val_str->start;
    *end = node->as.ev.val_str->end;
  }

  *start = LIMINAL_INVALID_POSITION;
  *end = LIMINAL_INVALID_POSITION;
  return;
}

bool is_enum(Analyze *analyzer, ASTNode *node) {
  if (node->nodetype != Reference || !node->as.ref.name) {
    return false;
  }

  UserType *type =
      find_type(analyzer, &(UserType){.name = node->as.ref.name->value});
  if (!type) {
    return false;
  }

  return (type->type == USER_ENUM);
}

bool declare_symbol(Analyze *analyzer, ASTNode *node) {
  assert(analyzer != NULL);
  assert(node != NULL);

  ASTNode *exists = lookup_symbol(analyzer, node, SCOPE_LOCAL);
  if (exists) {
    return false;
  }

  Hashmap *local = peek_scope(analyzer->scope_stack);
  hashmap_set(local, &node);
  return true;
}

ASTNode *lookup_symbol(Analyze *analyzer, ASTNode *node, SearchScopes scope) {
  assert(analyzer != NULL);
  assert(node != NULL);

  if (node->nodetype == Error) {
    return NULL;
  }

  ASTNode **res = NULL;

  if (scope == SCOPE_ALL) {
    res = find_value(analyzer->scope_stack, &node);
  } else if (scope == SCOPE_GLOBAL) {
    res = check_global(analyzer->scope_stack, &node);
  } else {
    res = check_local(analyzer->scope_stack, &node);
  }

  return (res) ? *res : NULL;
}

void print_type(LiminalType type) {
  size_t ptr_depth = type.depth;
  size_t dims = (type.dimensions) ? type.dimensions->size : 0;
  const char *base = liminal_type_to_string(type.base);

  printf("Type base: %s depth: %zu dimensions: %zu ", base, ptr_depth, dims);
}

LiminalType get_curr_func_ret(Analyze *analyzer) {
  if (analyzer->current_function == NULL) {
    LiminalType type = make_unresolved_type();
    type.base = TYPE_INVALID;
    return type;
  }

  return analyzer->current_function->type;
}

bool valid_character(Token *t, uint32_t *val) {
  if (!t) {
    *val = 0;
    return false;
  }

  unsigned char *s = (unsigned char *)t->value;
  uint32_t size = t->end - t->start - 2;
  uint32_t cp;

  if (t->start == t->end || size == 0) {
    *val = 0;
    return false;
  }

  if (s[0] < 0x80) {
    if (size != 1) {
      *val = 0;
      return false;
    }

    cp = s[0];
    *val = cp;
  } else if ((s[0] & 0xE0) == 0xC0) {
    if (size != 2) {
      *val = 0;
      return false;
    }

    cp = (uint32_t)(((s[0] & 0x1F) << 6) | (s[1] & 0x3F));
  } else if ((s[0] & 0xF0) == 0xE0) {
    if (size != 3) {
      *val = 0;
      return false;
    }

    cp = (uint32_t)(((s[0] & 0x0F) << 12) | ((s[1] & 0x3F) << 6) |
                    (s[2] & 0x3F));
  } else {
    if (size != 4) {
      *val = 0;
      return false;
    }

    cp = (uint32_t)(((s[0] & 0x07) << 18) | ((s[1] & 0x3F) << 12) |
                    ((s[2] & 0x3F) << 6) | (s[3] & 0x3F));
  }

  *val = cp;
  return true;
}

bool is_node_constant(ASTNode *node) {
  if (!node) {
    return false;
  }

  if (node->nodetype == Error) {
    return false;
  }

  if (node->nodetype == Binary) {
    return is_node_constant(node->as.binary.left) &&
           is_node_constant(node->as.binary.right);
  }

  if (node->nodetype == Unary) {
    return is_node_constant(node->as.unary.operand);
  }

  if (node->nodetype == Reference) {
    if (node->as.ref.dec_node) {
      bool t = has_flag(&node->as.ref.dec_node->as.decl.flags,
                        CONSTANT_VALUE_FLAG | CONSTANT_MODIFIER_FLAG);
      return has_flag(&node->as.ref.dec_node->as.decl.flags,
                      CONSTANT_VALUE_FLAG | CONSTANT_MODIFIER_FLAG);
    }
    return false;
  }

  if (node->nodetype == Literal || node->nodetype == ArrayLiteral ||
      node->nodetype == ConstantValue) {
    return true;
  }
  return false;
}

bool is_foldable_constant(ASTNode *node) {
  if (!node) {
    return false;
  }

  if (node->nodetype == Error) {
    return false;
  }

  if (node->nodetype == Binary) {
    return is_foldable_constant(node->as.binary.left) &&
           is_foldable_constant(node->as.binary.right);
  }

  if (node->nodetype == Unary) {
    return is_foldable_constant(node->as.unary.operand);
  }

  if (node->nodetype == ConstantValue) {
    return true;
  }

  return false;
}

bool is_negative(LiminalType type, ConstantNode constant) {
  if (type.depth > 0 || (type.dimensions && type.dimensions->size > 0)) {
    return false;
  }

  if (type.base == TYPE_BOOLEAN || type.base == TYPE_STRING ||
      type.base == TYPE_CHARACTER) {
    return false;
  }

  if (type.base == TYPE_FP64) {
    return constant.val & (1ULL << 63);
  }

  if (is_type_signed(type.base)) {
    size_t type_size = liminal_type_size(type.base) * 8;
    int signed_bit = (constant.val >> (type_size - 1)) & 1;
    return signed_bit == 1;
  }

  return false;
}

bool valid_for_hex(char c) {
  switch (c) {
  case '0':
  case '1':
  case '2':
  case '3':
  case '4':
  case '5':
  case '6':
  case '7':
  case '8':
  case '9':
  case 'A':
  case 'B':
  case 'C':
  case 'D':
  case 'E':
  case 'F':
  case 'a':
  case 'b':
  case 'c':
  case 'd':
  case 'e':
  case 'f':
    return true;
  default:
    return false;
  }
}

uint32_t get_hex_val(char c) {
  if (c >= '0' && c <= '9') {
    return (uint32_t)c - '0';
  } else if (c >= 'A' && c <= 'F') {
    return ((uint32_t)c - 'A') + 10;
  } else if (c >= 'a' && c <= 'f') {
    return ((uint32_t)c - 'a') + 10;
  }

  return 0;
}

ConstantNode cast_constant(ConstantNode val, LiminalType og_type,
                           LiminalType nw_type) {
  ConstantNode casted;
  uint64_t val_bits;
  if (nw_type.base == TYPE_BOOLEAN) {
    switch (og_type.base) {
    case TYPE_FP64:
      casted.val = fp64_to_uint(val.val);
      break;
    default:
      casted.val = (val.val != 0);
    }

    return casted;
  }

  if (nw_type.base == TYPE_CHARACTER) {
    switch (og_type.base) {
    case TYPE_FP64:
      casted.val = fp64_to_uint(val.val) & UINT_32_MASK;
      break;
    case TYPE_BOOLEAN:
      casted.val = (val.val == true) ? 1 : 0;
      break;
    default:
      casted.val = val.val & UINT_32_MASK;
    }

    return casted;
  }

  if (nw_type.base == TYPE_FP64) {
    switch (og_type.base) {
    case TYPE_BOOLEAN:
      casted.val = uint_to_fp64(val.val ? 1 : 0);
      break;
    case TYPE_CHARACTER:
      casted.val = uint_to_fp64(val.val);
      break;
    default:
      if (is_type_signed(og_type.base)) {
        casted.val = int_to_fp64((int64_t)val.val);
      } else {
        casted.val = uint_to_fp64(val.val);
      }
    }

    return casted;
  }

  if (!is_type_signed(nw_type.base)) {
    uint8_t type_size = ((uint8_t)liminal_type_size(nw_type.base) * 8);
    uint64_t mask = get_mask_integer(false, type_size);
    switch (og_type.base) {
    case TYPE_FP64:
      casted.val = fp64_to_uint(val.val);
      break;
    case TYPE_BOOLEAN:
      casted.val = (val.val == true) ? 1 : 0;
      break;
    case TYPE_CHARACTER:
      casted.val = val.val & mask;
      break;
    default:
      casted.val = val.val & mask;
    }

    return casted;
  }

  bool og_neg = is_negative(og_type, val);
  uint8_t type_size = (uint8_t)liminal_type_size(nw_type.base) * 8;
  uint8_t nw_size = (uint8_t)liminal_type_size(nw_type.base) * 8;
  uint64_t mask = get_mask_integer(false, type_size);

  switch (og_type.base) {
  case TYPE_FP64:
    casted.val = (uint64_t)fp64_to_sint(val.val);
    break;
  case TYPE_BOOLEAN:
    casted.val = (val.val == true) ? 1 : 0;
    break;
  case TYPE_CHARACTER:
    casted.val = (val.val & mask);
    break;
  default:
    if (is_type_signed(og_type.base)) {
      if (nw_size > type_size && og_neg) {
        uint64_t exten = ~mask;
        casted.val = exten | (val.val & mask);
      } else {
        casted.val = (val.val & mask);
      }
    } else {
      casted.val = (val.val & mask);
    }
  }

  return casted;
}

int64_t get_signed_value(ConstantNode c, LiminalType t) {
  uint64_t bits = c.val;
  uint8_t size = ((uint8_t)liminal_type_size(t.base) * 8);
  uint64_t mask = get_mask_integer(false, size);
  bits &= mask;

  uint64_t val_sign = (bits >> (size - 1)) & 1;
  if (val_sign == 0) {
    return (int64_t)bits;
  }

  uint64_t extend = ~get_mask_integer(false, size);
  return (int64_t)(extend | bits);
}

uint64_t magnitude(int64_t value) {
  if (value < 0)
    return (uint64_t)(-(value + 1)) + 1;

  return (uint64_t)value;
}

void check_value(Analyze *analyzer, LiminalType type, ConstantNode *val,
                 LiminalType nw_type, uint32_t start, uint32_t end) {
  if (type.base == nw_type.base) {
    return;
  }

  if (!val) {
    return;
  }

  if (is_float_type(type) || is_float_type(nw_type)) {
    if (!is_float_type(type) || !is_float_type(nw_type)) {
      ConstantNode casted = cast_constant(*val, type, nw_type);
      char *t = make_type_string(analyzer->alloc, type);
      char *n = make_type_string(analyzer->alloc, nw_type);
      char *msg;

      // have more conditions maybe on the conversion ?
      if (is_float_type(type)) {
        if (is_type_signed(nw_type.base)) {
          int64_t c = get_signed_value(*val, type);
          msg = make_fp64_to_signed_literal(analyzer->alloc, t, n, val->val, c);
        } else {
          msg = make_fp64_to_unsigned_literal(analyzer->alloc, t, n, val->val,
                                              casted.val);
        }
      } else {
        if (is_type_signed(type.base)) {
          int64_t c = get_signed_value(*val, type);
          msg =
              make_signed_to_fp64_literal(analyzer->alloc, t, n, c, casted.val);
        } else {
          msg = make_unsigned_to_fp64_literal(analyzer->alloc, t, n, val->val,
                                              casted.val);
        }
      }

      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_WARNING, msg,
                start, end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
    } else {
      // here different sizes
    }

    return;
  }

  if (is_integer_type(type.base) && is_integer_type(nw_type.base)) {
    bool ns = is_type_signed(nw_type.base), ts = is_type_signed(type.base);
    uint8_t nsz = (uint8_t)liminal_type_size(nw_type.base) * 8;
    if (!ns && ts &&
        (is_negative(type, *val) || magnitude(get_signed_value(*val, type)) >
                                        get_max_integer(false, nsz))) {
      ConstantNode casted = cast_constant(*val, type, nw_type);
      int64_t s = get_signed_value(*val, type);
      char *msg = make_signed_to_unsigned_literal(
          analyzer->alloc, make_type_string(analyzer->alloc, type),
          make_type_string(analyzer->alloc, nw_type), s, casted.val);
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_WARNING, msg,
                start, end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
      val->val = casted.val;
    } else if (!ts && !ns &&
               val->val > get_max_integer(is_type_signed(nw_type.base), nsz)) {
      ConstantNode casted = cast_constant(*val, type, nw_type);
      char *msg = make_uwrap_msg(
          analyzer->alloc, make_type_string(analyzer->alloc, type),
          make_type_string(analyzer->alloc, nw_type), val->val, casted.val);
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_WARNING, msg,
                start, end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
    } else if (ts && ns) {
      ConstantNode casted = cast_constant(*val, type, nw_type);
      int64_t c = get_signed_value(casted, nw_type);
      int64_t o = get_signed_value(*val, type);
      if (c != o) {
        char *msg = make_iwrap_msg(
            analyzer->alloc, make_type_string(analyzer->alloc, type),
            make_type_string(analyzer->alloc, nw_type), c, 0);
        diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_WARNING, msg,
                  start, end - 1, LIMINAL_INVALID_POSITION,
                  LIMINAL_INVALID_POSITION);
      }
    }
  }
}

void check_type(Analyze *analyzer, LiminalType type, LiminalType nw_type,
                uint32_t start, uint32_t end) {
  if (type.base == nw_type.base) {
    return;
  }

  if (is_float_type(nw_type) || is_float_type(type)) {
    if (!is_float_type(nw_type) || !is_float_type(type)) {
      char *msg = make_implicit_conv_msg(
          analyzer->alloc, make_type_string(analyzer->alloc, type),
          make_type_string(analyzer->alloc, nw_type));
      diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_WARNING, msg,
                start, end - 1, LIMINAL_INVALID_POSITION,
                LIMINAL_INVALID_POSITION);
    }

    return;
  }

  bool is = is_type_signed(type.base), ns = is_type_signed(nw_type.base);
  size_t isz = liminal_type_size(type.base),
         nsz = liminal_type_size(nw_type.base);

  if (isz > nsz || isz == nsz || (isz < nsz && is)) {
    char *msg = make_implicit_conv_msg(
        analyzer->alloc, make_type_string(analyzer->alloc, type),
        make_type_string(analyzer->alloc, nw_type));
    diag_emit(analyzer->alloc, analyzer->diagnostic, LIMINAL_WARNING, msg,
              start, end - 1, LIMINAL_INVALID_POSITION,
              LIMINAL_INVALID_POSITION);
  }
}

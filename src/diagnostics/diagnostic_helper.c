#include "./diagnostic_helper.h"
#include <stdint.h>
#include <stdio.h>

char *make_mismatch_msg(ArenaAlloc *arena, char *c_type, char *n_type) {
  char *c = arena_malloc(arena, sizeof(char) * 150);
  snprintf(c, 150, "type mismatch expected type (%s) got type (%s)", c_type,
           n_type);
  return c;
}

char *make_mismatch_msg_p(ArenaAlloc *arena, size_t c_size, char *c_type,
                          size_t n_size, char *n_type) {
  size_t size = c_size + n_size + 45;
  char *c = arena_malloc(arena, sizeof(char) * size);
  snprintf(c, size, "type mismatch expected type (%s) got type (%s)", c_type,
           n_type);
  return c;
}

char *make_base_mismatch_msg_p(ArenaAlloc *arena, size_t c_size, char *c_type,
                               size_t n_size, char *n_type) {
  size_t size = c_size + n_size + 55;
  char *c = arena_malloc(arena, sizeof(char) * size);
  snprintf(c, size,
           "type mismatch: base types need to match expected type (%s) got "
           "type (%s)",
           c_type, n_type);
  return c;
}

char *make_depth_mismatch_msg_p(ArenaAlloc *arena, size_t c_size, char *c_type,
                                size_t n_size, char *n_type) {
  size_t size = c_size + n_size + 65;
  char *c = arena_malloc(arena, sizeof(char) * size);
  snprintf(c, size,
           "type mismatch: pointer depth need to match expected type (%s) got "
           "type (%s)",
           c_type, n_type);
  return c;
}

char *make_dimensions_mismatch_msg_p(ArenaAlloc *arena, size_t c_size,
                                     char *c_type, size_t n_size,
                                     char *n_type) {
  size_t size = c_size + n_size + 45;
  char *c = arena_malloc(arena, sizeof(char) * size);
  snprintf(c, size,
           "type mismatch: dimensions need to match expected type (%s) got "
           "type (%s)",
           c_type, n_type);
  return c;
}

char *make_uwrap_msg(ArenaAlloc *arena, char *og_type, char *nw_type,
                     uint64_t pre_wrap, uint64_t after) {
  char *c = arena_malloc(arena, sizeof(char) * 100);
  snprintf(c, 100,
           "implicitly converting type %s to type %s changes %llu to %llu",
           og_type, nw_type, pre_wrap, after);
  return c;
}

char *make_iwrap_msg(ArenaAlloc *arena, char *og_type, char *nw_type,
                     int64_t pre_wrap, int64_t after) {
  char *c = arena_malloc(arena, sizeof(char) * 100);
  snprintf(c, 100,
           "implicitly converting type %s to type %s changes %lld to %lld",
           og_type, nw_type, pre_wrap, after);
  return c;
}

char *make_implicit_conv_msg(ArenaAlloc *arena, char *og_type, char *nw_type) {
  char *c = arena_malloc(arena, sizeof(char) * 150);
  snprintf(c, 150, "implicitly converting type %s to type %s", og_type,
           nw_type);
  return c;
}

char *make_num_arg_not_match(ArenaAlloc *arena, uint64_t func_dec,
                             uint64_t func_call) {
  char *c = arena_malloc(arena, sizeof(char) * 100);
  snprintf(c, 100, "expected %llu arguments got %llu arguments", func_dec,
           func_call);
  return c;
}

char *make_unsigned_to_signed_literal(ArenaAlloc *arena, char *og_type,
                                      char *nw_type, uint64_t val,
                                      int64_t casted) {
  char *c = arena_malloc(arena, sizeof(char) * 200);
  snprintf(c, 150,
           "implicitly converting type %s to type %s changes %llu to %lld",
           og_type, nw_type, val, casted);
  return c;
}

char *make_signed_to_unsigned_literal(ArenaAlloc *arena, char *og_type,
                                      char *nw_type, int64_t val,
                                      uint64_t casted) {
  char *c = arena_malloc(arena, sizeof(char) * 200);
  snprintf(c, 150,
           "implicitly converting type %s to type %s, converts %lld to %llu",
           og_type, nw_type, val, casted);
  return c;
}

char *make_unsigned_to_fp64_literal(ArenaAlloc *arena, char *og_type,
                                    char *nw_type, uint64_t val, fp64 casted) {
  double cval;
  memcpy(&cval, &casted, sizeof(casted));
  char *c = arena_malloc(arena, sizeof(char) * 200);
  snprintf(c, 150,
           "implicitly converting type %s to type %s, converts %llu to %lf",
           og_type, nw_type, val, cval);
  return c;
}

char *make_signed_to_fp64_literal(ArenaAlloc *arena, char *og_type,
                                  char *nw_type, int64_t val, fp64 casted) {
  double cval;
  memcpy(&cval, &casted, sizeof(casted));
  char *c = arena_malloc(arena, sizeof(char) * 200);
  snprintf(c, 150,
           "implicitly converting type %s to type %s, converts %lld to %lf",
           og_type, nw_type, val, cval);
  return c;
}

char *make_fp64_to_unsigned_literal(ArenaAlloc *arena, char *og_type,
                                    char *nw_type, fp64 val, uint64_t casted) {
  double v;
  memcpy(&v, &val, sizeof(casted));
  char *c = arena_malloc(arena, sizeof(char) * 200);
  snprintf(c, 150,
           "implicitly converting type %s to type %s, converts %lf to %llu",
           og_type, nw_type, v, casted);
  return c;
}

char *make_fp64_to_signed_literal(ArenaAlloc *arena, char *og_type,
                                  char *nw_type, fp64 val, int64_t casted) {
  double v;
  memcpy(&v, &val, sizeof(casted));
  char *c = arena_malloc(arena, sizeof(char) * 200);
  snprintf(c, 150,
           "implicitly converting type %s to type %s, converts %lf to %lld",
           og_type, nw_type, v, casted);
  return c;
}

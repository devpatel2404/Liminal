#include "../general/arena_alloc.h"
#include "../include/floats.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifndef DIAGNOSTIC_HELPER_H
#define DIAGNOSTIC_HELPER_H

#ifdef __cplusplus
extern "C" {
#endif

// pointer depth and parser depth errors
// implicit conversion from type x to y changes value from a to b
//

char *make_mismatch_msg(ArenaAlloc *arena, char *c_type, char *n_type);

char *make_mismatch_msg_p(ArenaAlloc *arena, size_t c_size, char *c_type,
                          size_t n_size, char *n_type);

char *make_base_mismatch_msg_p(ArenaAlloc *arena, size_t c_size, char *c_type,
                               size_t n_size, char *n_type);

char *make_depth_mismatch_msg_p(ArenaAlloc *arena, size_t c_size, char *c_type,
                                size_t n_size, char *n_type);

char *make_dimensions_mismatch_msg_p(ArenaAlloc *arena, size_t c_size,
                                     char *c_type, size_t n_size, char *n_type);

char *make_uwrap_msg(ArenaAlloc *arena, char *og_type, char *nw_type,
                     uint64_t pre_wrap, uint64_t after);

char *make_iwrap_msg(ArenaAlloc *arena, char *og_type, char *nw_type,
                     int64_t pre_wrap, int64_t after);

char *make_implicit_conv_msg(ArenaAlloc *arena, char *og_type, char *nw_type);

char *make_num_arg_not_match(ArenaAlloc *arena, uint64_t func_dec,
                             uint64_t func_call);

char *make_unsigned_to_signed_literal(ArenaAlloc *arena, char *og_type,
                                      char *nw_type, uint64_t val,
                                      int64_t casted);

char *make_signed_to_unsigned_literal(ArenaAlloc *arena, char *og_type,
                                      char *nw_type, int64_t val,
                                      uint64_t casted);

char *make_unsigned_to_fp64_literal(ArenaAlloc *arena, char *og_type,
                                    char *nw_type, uint64_t val, fp64 casted);

char *make_signed_to_fp64_literal(ArenaAlloc *arena, char *og_type,
                                  char *nw_type, int64_t val, fp64 casted);

char *make_fp64_to_unsigned_literal(ArenaAlloc *arena, char *og_type,
                                    char *nw_type, fp64 val, uint64_t casted);

char *make_fp64_to_signed_literal(ArenaAlloc *arena, char *og_type,
                                  char *nw_type, fp64 val, int64_t casted);

#ifdef __cplusplus
}
#endif

#endif

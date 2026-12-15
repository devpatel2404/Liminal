#include "../../general/stack.h"
#include "../../lexer/Lexer.h"
#include "../../parser/parser.h"
#include <stdint.h>

#ifndef LIMINAL_FP64_H
#define LIMINAL_FP64_H

#ifdef __cplusplus
extern "C" {
#endif

#define SIGN_MASK 0x8000000000000000ULL
#define EXP_MASK 0x7FF0000000000000ULL
#define FRAC_MASK 0x000FFFFFFFFFFFFFULL
#define DATA_MASK 0x7FFFFFFFFFFFFFFFULL

#define DOUBLE_POS_ZERO 0x0000000000000000ULL
#define DOUBLE_NEG_ZERO 0x8000000000000000ULL
// change data mask

typedef uint64_t fp64;
typedef __uint128_t uint128_t;

bool is_zero_fp64(fp64 val);
bool is_inf_fp64(fp64 val);
bool is_nan_fp64(fp64 val);
bool float_negative_fp64(fp64 d);

fp64 flip_sign_fp64(fp64 val);
uint64_t shift_right_keep(uint64_t mant, int shift);
uint64_t shift_right_keep_s(uint64_t mant, int shift, bool *sticky);
uint128_t shift_right_keep128(uint128_t mant, int shift);
uint128_t shift_right_keep128_s(uint128_t mant, int shift, bool *sticky);

bool float_eq_fp64(fp64 left, fp64 right);
bool float_ne_fp64(fp64 left, fp64 right);
bool float_lt_fp64(fp64 left, fp64 right);
bool float_le_fp64(fp64 left, fp64 right);
bool float_gt_fp64(fp64 left, fp64 right);
bool float_ge_fp64(fp64 left, fp64 right);

int64_t fp64_to_sint(fp64 val);
uint64_t fp64_to_uint(fp64 val);
fp64 uint_to_fp64(uint64_t val);
fp64 int_to_fp64(int64_t val);

fp64 str_to_fp64(char *val);

fp64 decimal_str_to_fp64(char *str, fp64 len);
fp64 scientific_str_to_fp64(char *str, fp64 len);

fp64 add_fp64(fp64 left, fp64 right);
fp64 sub_fp64(fp64 left, fp64 right);
fp64 mult_fp64(fp64 left, fp64 right);
fp64 div_fp64(fp64 left, fp64 right);

void print_uint128_hex(uint128_t n);

#ifdef __cplusplus
}
#endif

#endif

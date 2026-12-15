#include "../../general/stack.h"
#include "../../lexer/Lexer.h"
#include "../../parser/parser.h"
#include <stdint.h>

#ifndef LIMINAL_FP32_H
#define LIMINAL_FP32_H

#ifdef __cplusplus
extern "C" {
#endif

// Adjust

#define SIGN_MASK 0x8000000000000000ULL
#define EXP_MASK 0x7FF0000000000000ULL
#define FRAC_MASK 0x000FFFFFFFFFFFFFULL
#define DATA_MASK 0x7FFFFFFFFFFFFFFFULL

#define DOUBLE_POS_ZERO 0x0000000000000000ULL
#define DOUBLE_NEG_ZERO 0x8000000000000000ULL
// change data mask

typedef uint16_t fp32;

bool is_zero_fp32(fp32 val);
bool is_inf_fp3(fp32 val);
bool is_nan_fp3(fp32 val);
bool float_negative_fp3(fp32 d);

fp32 flip_sign_fp3(fp32 val);

bool float_eq_fp3(fp32 left, fp32 right);
bool float_ne_fp3(fp32 left, fp32 right);
bool float_lt_fp3(fp32 left, fp32 right);
bool float_le_fp3(fp32 left, fp32 right);
bool float_gt_fp3(fp32 left, fp32 right);
bool float_ge_fp3(fp32 left, fp32 right);

int64_t fp32_to_sint(fp32 val);
uint64_t fp32_to_uint(fp32 val);
fp32 uint_to_fp32(uint64_t val);
fp32 int_to_fp32(int64_t val);

fp32 str_to_fp32(char *val);

fp32 decimal_str_to_fp32(char *str, fp32 len);
fp32 scientific_str_to_fp32(char *str, fp32 len);

fp32 add_fp32(fp32 left, fp32 right);
fp32 sub_fp32(fp32 left, fp32 right);
fp32 mult_fp32(fp32 left, fp32 right);
fp32 div_fp32(fp32 left, fp32 right);

#ifdef __cplusplus
}
#endif

#endif

#include "../../general/stack.h"
#include "../../lexer/Lexer.h"
#include "../../parser/parser.h"
#include <stdint.h>

#ifndef LIMINAL_FP16_H
#define LIMINAL_FP16_H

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

typedef uint16_t fp16;

bool is_zero_fp16(fp16 val);
bool is_inf_fp16(fp16 val);
bool is_nan_fp16(fp16 val);
bool float_negative_fp16(fp16 d);

fp16 flip_sign(fp16 val);

bool float_eq_fp16(fp16 left, fp16 right);
bool float_ne_fp16(fp16 left, fp16 right);
bool float_lt_fp16(fp16 left, fp16 right);
bool float_le_fp16(fp16 left, fp16 right);
bool float_gt_fp16(fp16 left, fp16 right);
bool float_ge_fp16(fp16 left, fp16 right);

int64_t fp16_to_sint(fp16 val);
uint64_t fp16_to_uint(fp16 val);

// change this ?
fp16 uint_to_fp16(uint16_t val);
fp16 int_to_fp16(int16_t val);

fp16 str_to_fp16(char *val);

fp16 decimal_str_to_fp16(char *str, fp16 len);
fp16 scientific_str_to_fp16(char *str, fp16 len);

fp16 add_fp16(fp16 left, fp16 right);
fp16 sub_fp16(fp16 left, fp16 right);
fp16 mult_fp16(fp16 left, fp16 right);
fp16 div_fp16(fp16 left, fp16 right);

#ifdef __cplusplus
}
#endif

#endif

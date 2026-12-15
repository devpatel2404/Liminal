#include "../general/stack.h"
#include "../lexer/Lexer.h"
#include "../parser/parser.h"
#include <float.h>
#include <stdint.h>

#ifndef LIMINAL_LIMITS_H
#define LIMINAL_LIMITS_H

#ifdef __cplusplus
extern "C" {
#endif

// maybe change from hardcoded
#define INT_8_MAX 127
#define INT_8_MIN -128
#define UINT_8_MAX 255

#define INT_16_MAX 32767
#define INT_16_MIN -32768
#define UINT_16_MAX 65535

#define INT_24_MAX 8388607
#define INT_24_MIN -8388608
#define UINT_24_MAX 16777215

#define INT_32_MAX 2147483647
#define INT_32_MIN -2147483648
#define UINT_32_MAX 4294967295

#define INT_48_MAX 140737488355327
#define INT_48_MIN -140737488355328
#define UINT_48_MAX 281474976710655

#define INT_64_MAX 9223372036854775807ULL
#define INT_64_MIN (-INT64_MAX - 1)
#define UINT_64_MAX 18446744073709551615ULL

// fix these limits
#define DOUBLE_POS_MAX 0x7FEFFFFFFFFFFFFFULL
#define DOUBLE_POS_MIN 0x0010000000000000ULL
#define DOUBLE_POS_MIN_SUB 0x0000000000000001ULL

#define DOUBLE_NEG_MAX 0xFFEFFFFFFFFFFFFFULL
#define DOUBLE_NEG_MIN 0x8010000000000000ULL
#define DOUBLE_NEG_MIN_SUB 0x8000000000000001ULL

#define DOUBLE_POS_INF 0x7FF0000000000000ULL
#define DOUBLE_NEG_INF 0xFFF0000000000000ULL
#define DOUBLE_NAN 0x7FF8000000000000ULL

#define CHAR_MAX UINT_32_MAX

// masks
#define UINT_8_MASK 0xFF
#define UINT_16_MASK 0xFFFF
#define UINT_24_MASK 0xFFFFFF
#define UINT_32_MASK 0xFFFFFFFFUL
#define UINT_48_MASK 0xFFFFFFFFFFFFULL
#define UINT_64_MASK 0xFFFFFFFFFFFFFFFFULL

#define INT_8_MASK 0x7F
#define INT_16_MASK 0x7FFF
#define INT_24_MASK 0x7FFFFF
#define INT_32_MASK 0x7FFFFFFFUL
#define INT_48_MASK 0x7FFFFFFFFFFFULL
#define INT_64_MASK 0x7FFFFFFFFFFFFFFFULL

uint64_t get_max_integer(bool signedness, uint8_t size);
int64_t get_min_integer(bool signedness, uint8_t size);
uint64_t get_mask_integer(bool signedness, uint8_t size);

#ifdef __cplusplus
}
#endif

#endif

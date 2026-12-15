#include "../include/floats.h"
#include <stdint.h>
#include <stdio.h>

#ifndef FLOAT_TESTER_H
#define FLOAT_TESTER_H

#ifdef __cplusplus
extern "C" {
#endif

void test_float_string_to_float(void);

void test_float_to_int_conversion(void);

void test_int_to_float_conversion(void);

void test_float_addition(void);

void test_float_substraction(void);

void test_float_multiplication(void);

void test_float_division(void);

void print_fp_res(fp64 ans[], fp64 corr[], uint64_t tests);

void print_fp_int_res(int64_t ans[], int64_t corr[], uint64_t tests);

#ifdef __cplusplus
}
#endif

#endif

#include "./test_floats.h"
#include <stdint.h>

/*
print double value
  union {
    double d;
    uint64_t u;
  } x;

  x.d = 1024125.0;
  printf("%016llX\n", (unsigned long long)x.u);
*/

void test_float_string_to_float(void) {
  fp64 ans[] = {
      0x3FF0000000000000, 0x4000000000000000, 0x4010000000000000,
      0x4020000000000000, 0x4030000000000000, 0x3FE0000000000000,
      0x3FD0000000000000, 0x3FC0000000000000, 0x3FB0000000000000,
      0x3FF8000000000000, 0x3FF4000000000000, 0x3FFC000000000000,
      0x4004000000000000, 0x400C000000000000, 0x3FE8000000000000,
      0x3FE4000000000000, 0x3FEC000000000000, 0x3FD8000000000000,
      0x4015000000000000, 0x401A000000000000, 0x4025800000000000,
      0x402E400000000000, 0x4059200000000000, 0x406FF80000000000,
      0x4090008000000000, 0x400A000000000000, 0x401C800000000000,
      0x4028C00000000000, 0x403F800000000000, 0x4050100000000000,
      0x0000000000000000, 0x4040000000000000, 0x4050000000000000,
      0x4060000000000000, 0x4070000000000000, 0x4090000000000000,
      0x4130000000000000, 0x3FA0000000000000, 0x3F90000000000000,
      0x3F80000000000000, 0x3FB8000000000000, 0x3FC8000000000000,
      0x3FB999999999999A, 0x3FC999999999999A, 0x3FD3333333333333,
      0x3FE3333333333333, 0x400921FB54442D18, 0x4005BF0A8B145769,
  };

  fp64 test[] = {
      str_to_fp64("1.0"),
      str_to_fp64("2.0"),
      str_to_fp64("4.0"),
      str_to_fp64("8.0"),
      str_to_fp64("16.0"),
      str_to_fp64("0.5"),
      str_to_fp64("0.25"),
      str_to_fp64("0.125"),
      str_to_fp64("0.0625"),
      str_to_fp64("1.5"),
      str_to_fp64("1.25"),
      str_to_fp64("1.75"),
      str_to_fp64("2.5"),
      str_to_fp64("3.5"),
      str_to_fp64("0.75"),
      str_to_fp64("0.625"),
      str_to_fp64("0.875"),
      str_to_fp64("0.375"),
      str_to_fp64("5.25"),
      str_to_fp64("6.5"),
      str_to_fp64("10.75"),
      str_to_fp64("15.125"),
      str_to_fp64("100.5"),
      str_to_fp64("255.75"),
      str_to_fp64("1024.125"),
      str_to_fp64("3.25"),
      str_to_fp64("7.125"),
      str_to_fp64("12.375"),
      str_to_fp64("31.5"),
      str_to_fp64("64.25"),
      str_to_fp64("0.0"),
      str_to_fp64("32.0"),
      str_to_fp64("64.0"),
      str_to_fp64("128.0"),
      str_to_fp64("256.0"),
      str_to_fp64("1024.0"),
      str_to_fp64("1048576.0"),
      str_to_fp64("0.03125"),
      str_to_fp64("0.015625"),
      str_to_fp64("0.0078125"),
      str_to_fp64("0.09375"),
      str_to_fp64("0.1875"),
      str_to_fp64("0.1"),
      str_to_fp64("0.2"),
      str_to_fp64("0.3"),
      str_to_fp64("0.6"),
      str_to_fp64("3.141592653589793"),
      str_to_fp64("2.718281828459045"),
  };

  printf("Testing string conversion\n");
  print_fp_res(test, ans, sizeof(test) / sizeof(uint64_t));
}

void test_float_to_int_conversion(void) {
  int64_t ans[] = {1, 2,  4,  8,  16, 0,  0,  0,   0,   1,    1,       1,    2,
                   3, 0,  0,  0,  0,  5,  6,  10,  15,  100,  255,     1024, 3,
                   7, 12, 31, 64, 0,  32, 64, 128, 256, 1024, 1048576, 0,    0,
                   0, 0,  0,  0,  0,  0,  0,  -8,  -2,  -1,   3,       2};

  int64_t test[] = {
      fp64_to_sint(str_to_fp64("1.0")),
      fp64_to_sint(str_to_fp64("2.0")),
      fp64_to_sint(str_to_fp64("4.0")),
      fp64_to_sint(str_to_fp64("8.0")),
      fp64_to_sint(str_to_fp64("16.0")),
      fp64_to_sint(str_to_fp64("0.5")),
      fp64_to_sint(str_to_fp64("0.25")),
      fp64_to_sint(str_to_fp64("0.125")),
      fp64_to_sint(str_to_fp64("0.0625")),
      fp64_to_sint(str_to_fp64("1.5")),
      fp64_to_sint(str_to_fp64("1.25")),
      fp64_to_sint(str_to_fp64("1.75")),
      fp64_to_sint(str_to_fp64("2.5")),
      fp64_to_sint(str_to_fp64("3.5")),
      fp64_to_sint(str_to_fp64("0.75")),
      fp64_to_sint(str_to_fp64("0.625")),
      fp64_to_sint(str_to_fp64("0.875")),
      fp64_to_sint(str_to_fp64("0.375")),
      fp64_to_sint(str_to_fp64("5.25")),
      fp64_to_sint(str_to_fp64("6.5")),
      fp64_to_sint(str_to_fp64("10.75")),
      fp64_to_sint(str_to_fp64("15.125")),
      fp64_to_sint(str_to_fp64("100.5")),
      fp64_to_sint(str_to_fp64("255.75")),
      fp64_to_sint(str_to_fp64("1024.125")),
      fp64_to_sint(str_to_fp64("3.25")),
      fp64_to_sint(str_to_fp64("7.125")),
      fp64_to_sint(str_to_fp64("12.375")),
      fp64_to_sint(str_to_fp64("31.5")),
      fp64_to_sint(str_to_fp64("64.25")),
      fp64_to_sint(str_to_fp64("0.0")),
      fp64_to_sint(str_to_fp64("32.0")),
      fp64_to_sint(str_to_fp64("64.0")),
      fp64_to_sint(str_to_fp64("128.0")),
      fp64_to_sint(str_to_fp64("256.0")),
      fp64_to_sint(str_to_fp64("1024.0")),
      fp64_to_sint(str_to_fp64("1048576.0")),
      fp64_to_sint(str_to_fp64("0.03125")),
      fp64_to_sint(str_to_fp64("0.015625")),
      fp64_to_sint(str_to_fp64("0.0078125")),
      fp64_to_sint(str_to_fp64("0.09375")),
      fp64_to_sint(str_to_fp64("0.1875")),
      fp64_to_sint(str_to_fp64("0.1")),
      fp64_to_sint(str_to_fp64("0.2")),
      fp64_to_sint(str_to_fp64("0.3")),
      fp64_to_sint(str_to_fp64("0.6")),
      fp64_to_sint(str_to_fp64("-8.0")),
      fp64_to_sint(str_to_fp64("-2.0")),
      fp64_to_sint(str_to_fp64("-1.0")),
      fp64_to_sint(str_to_fp64("3.141592653589793")),
      fp64_to_sint(str_to_fp64("2.718281828459045")),
  };

  printf("Testing float to int conversion\n");
  print_fp_int_res(test, ans, sizeof(test) / sizeof(uint64_t));
}

void test_int_to_float_conversion(void) {
  fp64 ans[] = {
      0x3FF0000000000000, 0x4000000000000000, 0x4010000000000000,
      0x4020000000000000, 0x4030000000000000, 0x4008000000000000,
      0x4052C00000000000, 0x4083880000000000, 0x408B580000000000,
      0x4077700000000000, 0x4080680000000000, 0x4050400000000000,
      0x4090CC0000000000, 0x40CD8A8000000000, 0x408F680000000000,
      0x40D8F9C000000000, 0x412F40FA00000000, 0x4074500000000000,
      0x40BBD50000000000, 0x40C82B8000000000, 0x4073B00000000000,
      0x40B9190000000000, 0x0000000000000000, 0x4040000000000000,
      0x4050000000000000, 0x4060000000000000, 0x4070000000000000,
      0x4090000000000000, 0x4130000000000000, 0x4018000000000000,
  };

  fp64 test[] = {
      int_to_fp64(1),     int_to_fp64(2),       int_to_fp64(4),
      int_to_fp64(8),     int_to_fp64(16),      int_to_fp64(3),
      int_to_fp64(75),    int_to_fp64(625),     int_to_fp64(875),
      int_to_fp64(375),   int_to_fp64(525),     int_to_fp64(65),
      int_to_fp64(1075),  int_to_fp64(15125),   int_to_fp64(1005),
      int_to_fp64(25575), int_to_fp64(1024125), int_to_fp64(325),
      int_to_fp64(7125),  int_to_fp64(12375),   int_to_fp64(315),
      int_to_fp64(6425),  int_to_fp64(0),       int_to_fp64(32),
      int_to_fp64(64),    int_to_fp64(128),     int_to_fp64(256),
      int_to_fp64(1024),  int_to_fp64(1048576), int_to_fp64(6),
  };

  printf("Testing int to float conversion\n");
  print_fp_res(test, ans, sizeof(test) / sizeof(uint64_t));
}

void test_float_addition(void) {
  fp64 ans[] = {
      0x4000000000000000, 0x4014000000000000, 0x402E000000000000,
      0x4040000000000000, 0x405F400000000000, 0x3FF8000000000000,
      0x4022000000000000, 0x4090040000000000, 0x4415AF1D78B58C40,
      0x3FF0000000000000, 0x4008000000000000, 0x400C000000000000,
      0x400FFFFFFFFFFFFF, 0x0000000000000000, 0x0000000000000000,
      0x3FF0000000000000, 0x0000000000000000, 0x0000000000000000,
      0xC014000000000000, 0x3FF0000000000000, 0xBFF0000000000000,
      0xC008000000000000, 0x4008000000000000, 0x3FF0000000000000,
      0x3FF0000000000001, 0x3FF0000000000002, 0x4330000000000001,
      0x4340000000000000, 0x7FF0000000000000, 0x7FF0000000000000,
      0xFFF0000000000000, 0x7FF0000000000000,
  };

  fp64 test[] = {
      add_fp64(int_to_fp64(1), int_to_fp64(1)),
      add_fp64(int_to_fp64(2), int_to_fp64(3)),
      add_fp64(int_to_fp64(10), int_to_fp64(5)),
      add_fp64(int_to_fp64(16), int_to_fp64(16)),
      add_fp64(int_to_fp64(100), int_to_fp64(25)),
      add_fp64(int_to_fp64(1), str_to_fp64("0.5")),
      add_fp64(int_to_fp64(8), int_to_fp64(1)),
      add_fp64(int_to_fp64(1024), int_to_fp64(1)),
      add_fp64(0x4415AF1D78B58C40, int_to_fp64(1)),
      add_fp64(int_to_fp64(1), 0x3BC79CA10C924223),
      add_fp64(0x3FF8000000000000, 0x3FF8000000000000),
      add_fp64(0x3FFC000000000000, 0x3FFC000000000000),
      add_fp64(0x3FFFFFFFFFFFFFFF, 0x3FFFFFFFFFFFFFFF),
      add_fp64(int_to_fp64(1), int_to_fp64(-1)),
      add_fp64(int_to_fp64(-1), int_to_fp64(1)),
      add_fp64(int_to_fp64(1000), int_to_fp64(-999)),
      add_fp64(0x4415AF1D78B58C40, 0xC415AF1D78B58C40),
      add_fp64(0x3FF8000000000000, 0xBFF8000000000000),
      add_fp64(int_to_fp64(-2), int_to_fp64(-3)),
      add_fp64(int_to_fp64(-2), int_to_fp64(3)),
      add_fp64(int_to_fp64(2), int_to_fp64(-3)),
      add_fp64(int_to_fp64(-5), int_to_fp64(2)),
      add_fp64(int_to_fp64(5), int_to_fp64(-2)),
      add_fp64(0x3FF0000000000000, 0x3CA0000000000000),
      add_fp64(0x3FF0000000000000, 0x3CB0000000000000),
      add_fp64(0x3FF0000000000000, 0x3CB8000000000000),
      add_fp64(0x4330000000000000, 0x3FF0000000000000),
      add_fp64(0x4340000000000000, 0x3FF0000000000000),
      add_fp64(0x7FEFFFFFFFFFFFFF, 0x7FEFFFFFFFFFFFFF),
      add_fp64(0x7FF0000000000000, 0x3FF0000000000000),
      add_fp64(0xFFF0000000000000, 0x3FF0000000000000),
      add_fp64(0x7FF0000000000000, 0x7FF0000000000000),
  };

  printf("Testing float addition\n");
  print_fp_res(test, ans, sizeof(test) / sizeof(uint64_t));
}

void test_float_substraction(void) {
  fp64 ans[] = {
      0x3FF0000000000000, 0x3FF0000000000000, 0x3FF0000000000000,
      0x3FF0000000000000, 0x3FF0000000000000, 0x0000000000000000,
      0x0000000000000000, 0x7FF8000000000000,
  };

  fp64 test[] = {
      sub_fp64(int_to_fp64(2), int_to_fp64(1)),
      sub_fp64(int_to_fp64(3), int_to_fp64(2)),
      sub_fp64(int_to_fp64(8), int_to_fp64(7)),
      sub_fp64(int_to_fp64(17), int_to_fp64(16)),
      sub_fp64(int_to_fp64(1025), int_to_fp64(1024)),
      sub_fp64(int_to_fp64(1), int_to_fp64(1)),
      sub_fp64(int_to_fp64(-1), int_to_fp64(-1)),
      sub_fp64(0x7FF0000000000000, 0x7FF0000000000000),
  };

  printf("Testing float subtraction\n");
  print_fp_res(test, ans, sizeof(test) / sizeof(uint64_t));
}

void test_float_multiplication(void) {
  fp64 ans[] = {
      int_to_fp64(1),     int_to_fp64(6),     int_to_fp64(50),
      int_to_fp64(256),   int_to_fp64(2500),  int_to_fp64(2),
      int_to_fp64(-10),   0x4014000000000000, 0x0000000000000000,
      0x3FF0000000000000, 0x7FF0000000000000, 0x7FF0000000000000,
      0xFFF0000000000000, 0x7FF8000000000000, 0x7FF8000000000000,
  };

  fp64 test[] = {
      mult_fp64(int_to_fp64(1), int_to_fp64(1)),
      mult_fp64(int_to_fp64(2), int_to_fp64(3)),
      mult_fp64(int_to_fp64(10), int_to_fp64(5)),
      mult_fp64(int_to_fp64(16), int_to_fp64(16)),
      mult_fp64(int_to_fp64(100), int_to_fp64(25)),
      mult_fp64(int_to_fp64(4), 0x3FE0000000000000),
      mult_fp64(int_to_fp64(-2), int_to_fp64(5)),
      mult_fp64(int_to_fp64(-2), 0xC004000000000000),
      mult_fp64(int_to_fp64(123), DOUBLE_POS_ZERO),
      mult_fp64(int_to_fp64(1024), 0x3F50000000000000),
      mult_fp64(0x7FEFFFFFFFFFFFFF, int_to_fp64(2)),
      mult_fp64(0x7FF0000000000000, int_to_fp64(2)),
      mult_fp64(0xFFF0000000000000, int_to_fp64(2)),
      mult_fp64(0x7FF0000000000000, DOUBLE_POS_ZERO),
      mult_fp64(0x7FF8000000000000, int_to_fp64(1)),
  };

  printf("Testing float multiplication\n");
  print_fp_res(test, ans, sizeof(test) / sizeof(uint64_t));
}

void test_float_division(void) {
  fp64 ans[] = {
      0x3FF0000000000000, 0x3FE5555555555555, 0x4000000000000000,
      0x3FF0000000000000, 0x4010000000000000, 0x4000000000000000,
      0xC000000000000000, 0x4000000000000000, 0x0000000000000000,
      0x7FF0000000000000, 0xFFF0000000000000, 0x7FF8000000000000,
      0x7FF8000000000000, 0x7FF0000000000000, 0x0000000000000000,
      0x7FF8000000000000,
  };

  fp64 test[] = {
      div_fp64(int_to_fp64(1), int_to_fp64(1)),
      div_fp64(int_to_fp64(2), int_to_fp64(3)),
      div_fp64(int_to_fp64(10), int_to_fp64(5)),
      div_fp64(int_to_fp64(16), int_to_fp64(16)),
      div_fp64(int_to_fp64(100), int_to_fp64(25)),
      div_fp64(int_to_fp64(4), int_to_fp64(2)),
      div_fp64(int_to_fp64(-2), int_to_fp64(1)),
      div_fp64(int_to_fp64(-8), int_to_fp64(-4)),
      div_fp64(DOUBLE_POS_ZERO, int_to_fp64(5)),
      div_fp64(int_to_fp64(5), DOUBLE_POS_ZERO),
      div_fp64(int_to_fp64(-5), DOUBLE_POS_ZERO),
      div_fp64(DOUBLE_POS_ZERO, DOUBLE_POS_ZERO),
      div_fp64(0x7FF0000000000000, 0x7FF0000000000000),
      div_fp64(0x7FF0000000000000, int_to_fp64(2)),
      div_fp64(int_to_fp64(2), 0x7FF0000000000000),
      div_fp64(0x7FF8000000000000, int_to_fp64(1)),
  };

  printf("Testing float division\n");
  print_fp_res(test, ans, sizeof(test) / sizeof(uint64_t));
}

void print_fp_res(fp64 ans[], fp64 corr[], uint64_t tests) {
  uint64_t passed = 0;
  uint64_t failed = 0;

  for (uint64_t i = 0; i < tests; i++) {
    if (ans[i] == corr[i]) {
      printf("Test case %lld passed.\n", i + 1);
      passed++;
      continue;
    }

    printf("Test case %lld failed.\n", i + 1);
    fp64 c = corr[i], wrong = ans[i];
    printf("\tCorr: ");
    for (int j = 63; j >= 0; j--) {
      printf("%lld", (c & (1ULL << j)) >> j);
      if (j == 63 || j == 52) {
        printf(" ");
      }
    }
    printf("\n");

    printf("\tTest: ");
    for (int j = 63; j >= 0; j--) {
      printf("%lld", (wrong & (1ULL << j)) >> j);
      if (j == 63 || j == 52) {
        printf(" ");
      }
    }
    printf("\n");

    printf("\tPlaces:");
    for (int j = 63; j >= 0; j--) {
      if ((c & (1ULL << j)) != (wrong & (1ULL << j))) {
        printf(" %d", j);
      }
    }
    printf(" are incorrect.\n");
    failed++;
  }

  double rate = ((double)passed) / (double)(failed + passed);
  printf("Test case pass rate %f.\n", rate);
}

void print_fp_int_res(int64_t ans[], int64_t corr[], uint64_t tests) {
  uint64_t passed = 0;
  uint64_t failed = 0;

  for (uint64_t i = 0; i < tests; i++) {
    if (ans[i] == corr[i]) {
      printf("Test case %lld passed.\n", i + 1);
      passed++;
      continue;
    }

    printf("Test case %lld failed. ", i + 1);
    int64_t c = corr[i], wrong = ans[i];
    printf("Ans: %lld, Corr: %lld\n", wrong, c);
    failed++;
  }

  double rate = ((double)passed) / (double)(failed + passed);
  printf("Test case pass rate %f.\n", rate);
}

#include "./fp64.h"
#include "../limits.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool is_zero_fp64(fp64 val) {
  uint64_t data = val & DATA_MASK;
  return data == 0;
}

bool is_inf_fp64(fp64 val) {
  uint64_t exp = (val & EXP_MASK) >> 52;
  uint64_t frac = val & FRAC_MASK;

  return (exp == 0x7FF && frac == 0);
}

bool is_nan_fp64(fp64 val) {
  uint64_t exp = (val & EXP_MASK) >> 52;
  uint64_t frac = val & FRAC_MASK;

  return (exp == 0x7FF && frac != 0);
}

bool float_negative_fp64(fp64 d) { return (d >> 63) == 1; }

fp64 flip_sign_fp64(fp64 val) { return (1ULL << 63) ^ val; }

uint64_t shift_right_keep(uint64_t mant, int shift) {
  if (shift >= 64) {
    return mant ? 1 : 0;
  }

  uint64_t lost = mant & ((1ULL << shift) - 1);
  mant >>= shift;
  if (lost)
    mant |= 1;

  return mant;
}

uint64_t shift_right_keep_s(uint64_t mant, int shift, bool *sticky) {
  if (shift >= 64) {
    if (mant) {
      *sticky = true;
    }
    return 0;
  }

  uint64_t lost = mant & ((1ULL << shift) - 1);
  mant >>= shift;
  if (lost) {
    *sticky = true;
  }

  return mant;
}

uint128_t shift_right_keep128(uint128_t mant, int shift) {
  if (shift >= 125) {
    return mant ? 1 : 0;
  }

  uint128_t lost = mant & (((uint128_t)1ULL << shift) - 1);
  mant >>= shift;
  if (lost)
    mant |= 1;

  return mant;
}

uint128_t shift_right_keep128_s(uint128_t mant, int shift, bool *sticky) {
  if (shift >= 125) {
    if (mant) {
      *sticky = true;
    }
    return 0;
  }

  uint128_t lost = mant & (((uint128_t)1ULL << shift) - 1);
  mant >>= shift;
  if (lost) {
    *sticky = true;
  }

  return mant;
}

bool float_eq_fp64(fp64 left, fp64 right) {
  if (is_nan_fp64(left) || is_nan_fp64(right)) {
    return false;
  }

  if (is_zero_fp64(left) && is_zero_fp64(right)) {
    return true;
  }

  return left == right;
}

bool float_ne_fp64(fp64 left, uint64_t right) {
  return !float_eq_fp64(left, right);
}

bool float_lt_fp64(fp64 left, fp64 right) {
  if (is_nan_fp64(left) || is_nan_fp64(right)) {
    return false;
  }

  bool l_sign = left & SIGN_MASK;
  bool r_sign = right & SIGN_MASK;
  if (l_sign != r_sign) {
    return l_sign;
  }

  if (left == right) {
    return false;
  }

  if (l_sign) {
    return left < right;
  } else {
    return left > right;
  }
}

bool float_le_fp64(fp64 left, fp64 right) {
  return (float_lt_fp64(left, right) || float_eq_fp64(left, right));
}

bool float_gt_fp64(fp64 left, fp64 right) {
  if (is_nan_fp64(left) || is_nan_fp64(right)) {
    return false;
  }

  return (!float_lt_fp64(left, right));
}

bool float_ge_fp64(fp64 left, fp64 right) {
  if (is_nan_fp64(left) || is_nan_fp64(right)) {
    return false;
  }

  return (!float_lt_fp64(left, right) || float_eq_fp64(left, right));
}

int64_t fp64_to_sint(fp64 val) {
  int64_t exp = ((val & EXP_MASK) >> 52) - 1023;
  if (exp < -1) {
    return 0;
  }

  if (exp > 62) {
    return INT_64_MAX;
  }

  bool pos = (val & SIGN_MASK) == 0;
  uint64_t frac = (val & FRAC_MASK);
  frac |= (1ULL << 52);
  int64_t res = 52 - exp;

  if (res > 0) {
    frac >>= res;
  } else if (res < 0) {
    frac <<= (-res);
  }

  return (pos) ? (int64_t)frac : (int64_t)-frac;
}

uint64_t fp64_to_uint(fp64 val) {
  int64_t exp = ((val & EXP_MASK) >> 52) - 1023;
  if (exp < -1) {
    return 0;
  }

  if (exp > 63) {
    return UINT_64_MAX;
  }

  bool pos = ((val & SIGN_MASK) >> 63) == 0;
  uint64_t frac = (val & FRAC_MASK);
  frac |= (1ULL << 52);
  int64_t res = 53 - exp;

  if (res > 0) {
    frac >>= res;
  } else if (res < 0) {
    frac <<= (-res);
  }

  return frac;
}

fp64 uint_to_fp64(uint64_t val) {
  if (val == 0) {
    return DOUBLE_POS_ZERO;
  }

  uint64_t mag = val;
  uint64_t exp = 64 + 1023;
  while (mag > 0 && ((1ULL << 63) & mag) == 0) {
    exp--;
    mag <<= 1;
  }
  mag <<= 1;
  exp--;

  uint64_t guard = (mag & 0x800);
  uint64_t round = (mag & 0x400);
  uint64_t sticky = (mag & 0x3ff);
  mag >>= 12;
  if (guard && (round || sticky || mag & 1)) {
    mag += 1;

    if (mag & (1ULL << 52)) {
      mag = 0;
      exp++;
    }
  }

  return (0ULL << 63) | (exp << 52) | (mag & FRAC_MASK);
}

fp64 int_to_fp64(int64_t val) {
  if (val == 0) {
    return DOUBLE_POS_ZERO;
  }

  uint64_t s = (val < 0) ? SIGN_MASK : 0;
  uint64_t mag = ((val < 0) ? (-(uint64_t)val) : (uint64_t)val);
  uint64_t exp = 64 + 1023;
  while (mag > 0 && ((1ULL << 63) & mag) == 0) {
    exp--;
    mag <<= 1;
  }
  mag <<= 1;
  exp--;

  uint64_t guard = (mag & 0x800);
  uint64_t round = (mag & 0x400);
  uint64_t sticky = (mag & 0x3ff);
  mag >>= 12;
  if (guard && (round || sticky || mag & 1)) {
    mag += 1;

    if (mag & (1ULL << 52)) {
      mag = 0;
      exp++;
    }
  }

  return s | (exp << 52) | (mag & FRAC_MASK);
}

// evantually turn this purely into O(n) no O(2n)
fp64 str_to_fp64(char *val) {
  if (!val) {
    return DOUBLE_NAN;
  }

  bool contains_e = false;
  uint64_t len = strlen(val);
  for (uint i = 0; i < len; i++) {
    if (*(val + i) == 'e' || *(val + i) == 'E') {
      contains_e = true;
      break;
    }
  }

  if (contains_e) {
    return scientific_str_to_fp64(val, len);
  }
  return decimal_str_to_fp64(val, len);
}

fp64 decimal_str_to_fp64(char *str, uint64_t len) {
  if (len == 0) {
    return DOUBLE_NAN;
  }

  uint64_t s = (str[0] == '-') ? SIGN_MASK : 0x0;
  uint64_t integer = 0;
  uint64_t frac = 0;
  uint64_t barrier = 1;
  bool found_dec = false;

  for (uint64_t i = 0; i < len; i++) {
    if (str[i] == '-') {
      if (i == 0) {
        continue;
      }
      // error here not well formed deciaml str
    }

    if (str[i] == '.') {
      if (!found_dec) {
        found_dec = true;
        continue;
      }
      // error here not well formed deciaml str
    }

    // overflow what to do ????
    // keep the most digits possible then round ?? or just add to exp ???
    if (!found_dec) {
      integer = integer * 10 + (uint64_t)(str[i] - '0');
    } else {
      frac = frac * 10 + (uint64_t)(str[i] - '0');
      barrier *= 10;
      // stop any wrapping
    }
  }

  if (integer == 0 && frac == 0) {
    return 0;
  }

  uint64_t mantissa = 0;
  int64_t bit_pos = 63;
  uint64_t temp = integer;
  while (temp > 0 && bit_pos >= 0) {
    uint64_t rem = temp % 2;
    temp /= 2;
    mantissa >>= 1;
    mantissa |= (rem << 63);
    bit_pos--;
  }

  uint64_t decimal_place = (uint64_t)bit_pos;

  while (frac != 0 && bit_pos >= 0) {
    frac *= 2;

    if (frac >= barrier) {
      mantissa |= (1ULL << bit_pos);
      frac -= barrier;
    }

    bit_pos--;
  }

  while (mantissa > 0 && (mantissa & (1ULL << 63)) == 0) {
    mantissa <<= 1;
    decimal_place++;
  }

  decimal_place++;
  mantissa <<= 1;

  uint64_t guard = (mantissa & 0x800);
  uint64_t round = (mantissa & 0x400);
  uint64_t sticky = (mantissa & 0x3ff);

  mantissa >>= 12;

  uint64_t exp = 1023ULL + (64 - decimal_place - 1);

  if (guard && (round || sticky || mantissa & 1)) {
    mantissa += 1;

    if (mantissa & (1ULL << 52)) {
      mantissa = 0;
      exp++;
    }
  }

  return s | (exp << 52) | mantissa;
}

// need to work on this
fp64 scientific_str_to_fp64(char *str, uint64_t len) {
  uint64_t frac = 0;
  int64_t exp = 0;

  if (exp > 308) {
    return DOUBLE_POS_INF;
  }

  if (exp < -324) {
    return DOUBLE_POS_MIN_SUB;
  }
}

fp64 add_fp64(fp64 left, fp64 right) {
  if (is_nan_fp64(left) || is_nan_fp64(right)) {
    return DOUBLE_NAN;
  }

  if (is_zero_fp64(left) && is_zero_fp64(right)) {
    if (float_negative_fp64(left) && float_negative_fp64(right)) {
      return DOUBLE_NEG_ZERO;
    }
    return DOUBLE_POS_ZERO;
  } else if (is_zero_fp64(right)) {
    return left;
  } else if (is_zero_fp64(left)) {
    return right;
  }

  if (is_inf_fp64(left) && is_inf_fp64(right)) {
    bool ls = float_negative_fp64(left), rs = float_negative_fp64(right);
    if (ls != rs) {
      return DOUBLE_NAN;
    }

    return left;
  } else if (is_inf_fp64(left)) {
    return left;
  } else if (is_inf_fp64(right)) {
    return right;
  }

  uint8_t ls = (left & SIGN_MASK) >> 63;
  uint8_t rs = (right & SIGN_MASK) >> 63;
  if (ls != rs) {
    if (ls) {
      return sub_fp64(left, flip_sign_fp64(right));
    } else {
      return sub_fp64(right, flip_sign_fp64(left));
    }
  }

  uint32_t lexp = (left & EXP_MASK) >> 52;
  uint32_t rexp = (right & EXP_MASK) >> 52;
  int32_t diff = ((int32_t)lexp - (int32_t)rexp);

  uint64_t lmant = left & FRAC_MASK;
  uint64_t rmant = right & FRAC_MASK;

  if (lexp != 0) {
    lmant |= (1ULL << 52);
  }

  if (rexp != 0) {
    rmant |= (1ULL << 52);
  }

  lmant <<= 10;
  rmant <<= 10;

  if (diff > 0) {
    rmant = shift_right_keep(rmant, diff);
  } else if (diff < 0) {
    lmant = shift_right_keep(lmant, -diff);
  }

  uint64_t exp = (lexp > rexp) ? lexp : rexp;

  lmant += rmant;

  if (lmant & (1ULL << 63)) {
    lmant >>= 1;
    exp++;
  }

  bool sticky;
  if (exp <= 0) {
    int shift = 1 - (int)exp;
    lmant = shift_right_keep_s(lmant, shift, &sticky);
    exp = 0;
  } else {
    sticky = (lmant & 0x0FF);
  }

  uint64_t guard = (lmant & 0x200);
  uint64_t round = (lmant & 0x100);

  lmant >>= 10;

  if (guard && (round || sticky || lmant & 1)) {
    lmant += 1;
  }

  if (lmant & (1ULL << 53)) {
    lmant >>= 1;
    exp++;
  }

  if (exp >= 2047) {
    return (ls) ? DOUBLE_NEG_INF : DOUBLE_POS_INF;
  }

  return (left & SIGN_MASK) | (exp << 52) | (lmant & FRAC_MASK);
}

fp64 sub_fp64(fp64 left, fp64 right) {
  if (is_nan_fp64(left) || is_nan_fp64(right)) {
    return DOUBLE_NAN;
  }

  if (is_zero_fp64(left) && is_zero_fp64(right)) {
    if (float_negative_fp64(left) && !float_negative_fp64(right)) {
      return DOUBLE_NEG_ZERO;
    }
    return DOUBLE_POS_ZERO;
  } else if (is_zero_fp64(right)) {
    return left;
  } else if (is_zero_fp64(left)) {
    return flip_sign_fp64(right);
  }

  if (is_inf_fp64(left) && is_inf_fp64(right)) {
    if (float_negative_fp64(left) == float_negative_fp64(right)) {
      return DOUBLE_NAN;
    }

    return left;
  } else if (is_inf_fp64(left)) {
    return left;
  } else if (is_inf_fp64(right)) {
    return flip_sign_fp64(right);
  }

  uint8_t ls = (left & SIGN_MASK) >> 63;
  uint8_t rs = (right & SIGN_MASK) >> 63;
  if (!ls && rs) {
    right = flip_sign_fp64(right);
    return add_fp64(left, right);
  } else if (ls && !rs) {
    right = flip_sign_fp64(right);
    return add_fp64(left, right);
  }

  uint32_t lexp = (left & EXP_MASK) >> 52;
  uint32_t rexp = (right & EXP_MASK) >> 52;
  int32_t diff = ((int32_t)lexp - (int32_t)rexp);
  uint64_t lmant = left & FRAC_MASK;
  uint64_t rmant = right & FRAC_MASK;
  uint64_t sign = 0;
  if (lexp != 0) {
    lmant |= (1ULL << 52);
  }

  if (rexp != 0) {
    rmant |= (1ULL << 52);
  }

  lmant <<= 10;
  rmant <<= 10;
  if (diff > 0) {
    rmant = shift_right_keep(rmant, diff);
  } else if (diff < 0) {
    lmant = shift_right_keep(lmant, -diff);
  }

  if (lmant == rmant) {
    return DOUBLE_POS_ZERO;
  }

  if (lmant >= rmant) {
    sign = ls;
  } else if (rmant > lmant) {
    sign = !ls;
    uint64_t temp = lmant;
    lmant = rmant;
    rmant = temp;
  }

  int64_t exp = (lexp > rexp) ? lexp : rexp;
  lmant -= rmant;
  if (!(1ULL << 62 & lmant)) {
    while (lmant > 0 && (lmant & (1ULL << 62)) == 0 && exp > 0) {
      lmant <<= 1;
      exp--;
    }
  }

  bool sticky;
  if (exp <= 0) {
    int shift = 1 - (int)exp;
    lmant = shift_right_keep_s(lmant, shift, &sticky);
    exp = 0;
  } else {
    sticky = (lmant & 0xFF);
  }

  uint64_t guard = (lmant & 0x200);
  uint64_t round = (lmant & 0x100);
  lmant >>= 10;
  if (guard && (round || sticky || lmant & 1)) {
    lmant += 1;
  }

  if (lmant & (1ULL << 53)) {
    lmant >>= 1;
    exp++;
  }

  if (exp >= 2047) {
    return (sign) ? DOUBLE_NEG_INF : DOUBLE_POS_INF;
  }

  return (sign << 63) | ((uint64_t)exp << 52) | (lmant & FRAC_MASK);
}

fp64 mult_fp64(fp64 left, fp64 right) {
  static int32_t val = 0;
  val++;
  if (is_nan_fp64(left) || is_nan_fp64(right)) {
    return DOUBLE_NAN;
  }

  if (is_inf_fp64(left) || is_inf_fp64(right)) {
    if (is_zero_fp64(left) || is_zero_fp64(right)) {
      return DOUBLE_NAN;
    }

    uint64_t sign = (left ^ right) & SIGN_MASK;
    return (sign) ? DOUBLE_NEG_INF : DOUBLE_POS_INF;
  }

  if (is_zero_fp64(left) || is_zero_fp64(right)) {
    uint64_t sign = (left ^ right) & SIGN_MASK;
    return (sign) ? DOUBLE_NEG_ZERO : DOUBLE_POS_ZERO;
  }

  uint64_t sign = (left ^ right) & SIGN_MASK;
  int32_t lexp = (left & EXP_MASK) >> 52;
  int32_t rexp = (right & EXP_MASK) >> 52;
  int32_t lexp_real = (lexp) ? lexp - 1023 : -1022;
  int32_t rexp_real = (rexp) ? rexp - 1023 : -1022;
  int64_t exp = 1023 + (lexp_real + rexp_real);

  uint128_t product;
  uint64_t lmant = left & FRAC_MASK;
  uint64_t rmant = right & FRAC_MASK;
  if (lexp != 0) {
    lmant |= (1ULL << 52);
  }

  if (rexp != 0) {
    rmant |= (1ULL << 52);
  }

  lmant <<= 10;
  rmant <<= 10;
  product = (uint128_t)lmant * rmant;

  if (product & ((uint128_t)1 << 125)) {
    product >>= 1;
    exp++;
  } else if (!(((uint128_t)1 << 124) & product)) {
    while (product > 0 && (product & ((uint128_t)1ULL << 124)) == 0) {
      product <<= 1;
      exp--;
    }
  }

  bool sticky;
  if (exp <= 0) {
    int shift = 1 - (int)exp;
    exp = 0;
    product = shift_right_keep128_s(product, shift, &sticky);
  } else {
    sticky = (product & (((uint128_t)1ULL << 70) - 1)) != 0;
  }

  uint64_t guard = (product >> 71) & 1;
  uint64_t round = (product >> 70) & 1;
  product >>= 72;
  if (guard && (round || sticky || product & 1)) {
    product += 1;
  }

  if (product & (1ULL << 53)) {
    product >>= 1;
    exp++;
  }

  if (exp >= 2047) {
    return (sign) ? DOUBLE_NEG_INF : DOUBLE_POS_INF;
  }

  return sign | ((uint64_t)exp << 52) | ((uint64_t)product & FRAC_MASK);
}

// need to work on this
fp64 div_fp64(fp64 left, fp64 right) {
  if (is_nan_fp64(left) || is_nan_fp64(right)) {
    return DOUBLE_NAN;
  }

  uint64_t sign = (left ^ right) & SIGN_MASK;
  if (is_inf_fp64(left) && is_inf_fp64(right)) {
    return DOUBLE_NAN;
  } else if (is_inf_fp64(left)) {
    return (sign) ? DOUBLE_NEG_INF : DOUBLE_POS_INF;
  } else if (is_inf_fp64(right)) {
    return (sign) ? DOUBLE_NEG_ZERO : DOUBLE_POS_ZERO;
  }

  if (is_zero_fp64(right)) {
    if (is_zero_fp64(left)) {
      return DOUBLE_NAN;
    } else {
      return (sign) ? DOUBLE_NEG_INF : DOUBLE_POS_INF;
    }
  } else if (is_zero_fp64(left)) {
    return (sign) ? DOUBLE_NEG_ZERO : DOUBLE_POS_ZERO;
  }

  int32_t lexp = (left & EXP_MASK) >> 52;
  int32_t rexp = (right & EXP_MASK) >> 52;
  int32_t lexp_real = (lexp) ? lexp : 1;
  int32_t rexp_real = (rexp) ? rexp : 1;
  int64_t exp = (lexp_real - rexp_real) + 1023;

  uint64_t lmant = left & FRAC_MASK;
  uint64_t rmant = right & FRAC_MASK;
  if (lexp != 0) {
    lmant |= (1ULL << 52);
  }

  if (rexp != 0) {
    rmant |= (1ULL << 52);
  }

  uint128_t d = ((uint128_t)lmant << 54);
  uint64_t q = (uint64_t)(d / rmant), r = d % rmant;
  if ((q & (1ULL << 54)) == 0) {
    q <<= 1;
    exp--;
  }

  bool sticky = (r != 0);
  if (exp <= 0) {
    int shift = 1 - (int)exp;
    exp = 0;
    q = shift_right_keep_s(q, shift, &sticky);
  }

  uint64_t guard = (q & 2);
  uint64_t round = (q & 1);
  q >>= 2;
  if (guard && (round || sticky || q & 1)) {
    q++;
  }

  if (q & (1ULL << 53)) {
    q >>= 1;
    exp++;
  }

  if (exp >= 2047) {
    return (sign) ? DOUBLE_NEG_INF : DOUBLE_POS_INF;
  }

  return sign | ((uint64_t)exp << 52) | (q & FRAC_MASK);
}

void print_uint128_hex(uint128_t n) {
  printf("0x%016lx%016lx\n", (unsigned long)(n >> 64), (unsigned long)n);
}

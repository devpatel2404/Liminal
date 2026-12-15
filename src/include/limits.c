#include "./limits.h"
#include <stdint.h>

uint64_t get_max_integer(bool signedness, uint8_t size) {
  switch (size) {
  case 8:
    return (signedness) ? INT_8_MAX : UINT_8_MAX;
  case 16:
    return (signedness) ? INT_16_MAX : UINT_16_MAX;
  case 24:
    return (signedness) ? INT_24_MAX : UINT_24_MAX;
  case 32:
    return (signedness) ? INT_32_MAX : UINT_32_MAX;
  case 48:
    return (signedness) ? INT_48_MAX : UINT_48_MAX;
  case 64:
    return ((signedness) ? INT_64_MAX : (uint64_t)UINT_64_MAX);
  }

  return 0;
}

int64_t get_min_integer(bool signedness, uint8_t size) {
  if (!signedness) {
    return 0;
  }

  switch (size) {
  case 8:
    return INT_8_MIN;
  case 16:
    return INT_16_MIN;
  case 24:
    return INT_24_MIN;
  case 32:
    return INT_32_MIN;
  case 48:
    return INT_48_MIN;
  case 64:
    return (int64_t)INT_64_MIN;
  }

  return INT_64_MAX;
}

uint64_t get_mask_integer(bool signedness, uint8_t size) {
  switch (size) {
  case 8:
    return (signedness) ? INT_8_MASK : UINT_8_MASK;
  case 16:
    return (signedness) ? INT_16_MASK : UINT_16_MASK;
  case 24:
    return (signedness) ? INT_24_MASK : UINT_24_MASK;
  case 32:
    return (signedness) ? INT_32_MASK : UINT_32_MASK;
  case 48:
    return (signedness) ? INT_48_MASK : UINT_48_MASK;
  case 64:
    return ((signedness) ? INT_64_MASK : (uint64_t)UINT_64_MASK);
  }

  return 0;
}

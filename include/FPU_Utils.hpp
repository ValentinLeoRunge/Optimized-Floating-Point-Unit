#ifndef FPU_UTILS_HPP
#define FPU_UTILS_HPP

#include <cstdint>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

namespace fpu_utils {
uint32_t getPositiveInf(uint8_t sizeExponent, uint8_t sizeMantissa) {
  // IEEE 754 +inf: sign 0, exp all 1, mant all 0
  uint32_t exponent = (1 << sizeExponent) - 1;
  uint32_t mantissa = 0;
  uint32_t sign = 0;
  return (sign << (sizeExponent + sizeMantissa)) | (exponent << sizeMantissa) |
         mantissa;
}

uint32_t getNegativeInf(uint8_t sizeExponent, uint8_t sizeMantissa) {
  // IEEE 754 -inf: sign 1, exp all 1, mant all 0
  uint32_t exponent = (1 << sizeExponent) - 1;
  uint32_t mantissa = 0;
  uint32_t sign = 1;
  return (sign << (sizeExponent + sizeMantissa)) | (exponent << sizeMantissa) |
         mantissa;
}

double getMax(uint8_t sizeExponent, uint8_t sizeMantissa) {
  uint32_t exponent = (1 << sizeExponent) - 2;
  uint32_t mantissa = (1 << sizeMantissa) - 1;
  uint32_t sign = 0;
  uint32_t tempRes = (sign << (sizeExponent + sizeMantissa)) |
                     (exponent << sizeMantissa) | mantissa;

  float res;
  std::memcpy(&res, &tempRes, sizeof(float));
  return static_cast<double>(res);
}

double getMin(uint8_t sizeExponent, uint8_t sizeMantissa) {
  uint32_t exponent = 0;
  uint32_t mantissa = 1;
  uint32_t sign = 0;
  uint32_t tempRes = (sign << (sizeExponent + sizeMantissa)) |
                     (exponent << sizeMantissa) | mantissa;

  float res;
  std::memcpy(&res, &tempRes, sizeof(float));
  return static_cast<double>(res);
}

bool isZero(uint32_t number) { return number << 1 == 0; }

bool isNan(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  if ((number << 1) >> (sizeMantissa + 1) != (1 << sizeExponent) - 1) {
    return false;
  }
  return number << ((sizeExponent) + 1) != 0;
}

bool isInf(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  return (number == getPositiveInf(sizeExponent, sizeMantissa)) ||
         number == getNegativeInf(sizeExponent, sizeMantissa);
}

uint32_t getNan() { return 0x7F800001; }
} // namespace fpu_utils

#endif

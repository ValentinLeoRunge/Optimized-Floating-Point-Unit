#ifndef FPU_UTILS_HPP
#define FPU_UTILS_HPP

#include <cmath>
#include <cstdint>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

namespace fpu_utils {
// filter out sign bit
const uint SIGN_MASK = 0x80000000;

// get max value
double getMax(uint8_t sizeExponent, uint8_t sizeMantissa) {
  int bias = (1 << (sizeExponent - 1)) - 1;
  int maxExponent = (1 << sizeExponent) - 2;
  int effectiveExponent = maxExponent - bias;
  double maxMantissa = 2.0 - std::pow(2.0, -sizeMantissa);
  return std::ldexp(maxMantissa, effectiveExponent);
}

// get min value, subnormal
double getMin(uint8_t sizeExponent, uint8_t sizeMantissa) {
  int bias = (1 << (sizeExponent - 1)) - 1;
  return std::ldexp(1.0, -(bias + sizeMantissa - 1));
}

// check if number is +/-0
bool isZero(uint32_t number) { return number << 1 == 0; }

// get NAN
uint32_t getNan(uint8_t size_exponent, uint8_t size_mantissa) {
  uint32_t exponent = ((1U << size_exponent) - 1) << size_mantissa;
  uint32_t mantissa = 1U << (size_mantissa - 1);
  uint32_t sign = 0;
  return sign | exponent | mantissa;
}

// check if a number is NAN
bool isNan(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  uint32_t exponent_mask = ((1U << sizeExponent) - 1) << sizeMantissa;
  if ((number & exponent_mask) != exponent_mask) {
    return false;
  }

  uint32_t mantissa_mask = (1U << sizeMantissa) - 1;
  if ((number & mantissa_mask) == 0) {
    return false;
  }

  return true;
}

// get +INF
uint32_t getPosInf(uint8_t sizeExponent, uint8_t sizeMantissa) {
  // IEEE 754 +inf: sign 0, exp all 1, mant all 0
  uint32_t exponent = (1 << sizeExponent) - 1;
  uint32_t sign = 0;
  uint32_t mantissa = 0;
  return ((sign << 31) | (exponent << (31 - sizeExponent)) | mantissa);
}

// get -INF
uint32_t getNegInf(uint8_t sizeExponent, uint8_t sizeMantissa) {
  // IEEE 754 -inf: sign 1, exp all 1, mant all 0
  uint32_t exponent = (1 << sizeExponent) - 1;
  uint32_t sign = 1;
  uint32_t mantissa = 0;
  return ((sign << 31) | (exponent << (31 - sizeExponent)) | mantissa);
}

// check if a number is +INF
bool isPosInf(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  return number == getPosInf(sizeExponent, sizeMantissa);
}

// check if a number is -INF
bool isNegInf(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  return number == getNegInf(sizeExponent, sizeMantissa);
}

// check if a number is +/-INF
bool isInf(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  return (isPosInf(number, sizeExponent, sizeMantissa)) ||
         isNegInf(number, sizeExponent, sizeMantissa);
}

} // namespace fpu_utils

#endif

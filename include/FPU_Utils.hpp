#ifndef FPU_UTILS_HPP
#define FPU_UTILS_HPP

#include "sysc/datatypes/bit/sc_bit_ids.h"
#include <cstdint>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

namespace fpu_utils {

// get max value
double getMax(uint8_t sizeExponent, uint8_t sizeMantissa) {
  int exponent = (1 << sizeExponent) - 2;
  int bias = ((1 << (sizeExponent - 1)) - 1);

  int effectiveExponent = exponent - bias;

  double mantissa = 2.0 - std::pow(2.0, -sizeMantissa);
  return std::ldexp(mantissa, effectiveExponent);
}

// get min value, subnormal
double getMin(uint8_t sizeExponent, uint8_t sizeMantissa) {
  return std::ldexp(1.0, -(1 << (sizeExponent - 1)) - sizeMantissa + 1);
}

// check if number is +/-0
bool isZero(uint32_t number) { return number << 1 == 0; }

// get +NAN
uint32_t getPosNan(uint8_t size_exponent, uint8_t size_mantissa) {
  uint32_t exponent = ((1U << size_exponent) - 1) << size_mantissa;
  uint32_t mantissa = 1U << (size_mantissa - 1);
  uint32_t sign = 0;
  return sign | exponent | mantissa;
}

// get -NAN
uint32_t getNegNan(uint8_t size_exponent, uint8_t size_mantissa) {
  return 0xFFFFFFFF;
}

// check if a number is +NAN
bool isPosNan(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  if ((number & (1U << 31)) != 0) {
    return false;
  }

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

// check if a number is -NAN
bool isNegNan(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  if ((number & (1U << 31)) == 0) {
    return false;
  }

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

// check if a number is +/- NAN
bool isNan(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  return (isPosNan(number, sizeExponent, sizeMantissa) ||
          isNegNan(number, sizeExponent, sizeMantissa));
}

// get +INF
uint32_t getPosInf(uint8_t sizeExponent, uint8_t sizeMantissa) {
  // IEEE 754 +inf: sign 0, exp all 1, mant all 0
  uint32_t exponent = (1 << sizeExponent) - 1;
  uint32_t mantissa = 0;
  uint32_t sign = 0;
  return (sign << (sizeExponent + sizeMantissa)) | (exponent << sizeMantissa) |
         mantissa;
}

// get -INF
uint32_t getNegInf(uint8_t sizeExponent, uint8_t sizeMantissa) {
  // IEEE 754 -inf: sign 1, exp all 1, mant all 0
  uint32_t exponent = (1 << sizeExponent) - 1;
  uint32_t mantissa = 0;
  uint32_t sign = 1;
  return (sign << (sizeExponent + sizeMantissa)) | (exponent << sizeMantissa) |
         mantissa;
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

// MinMax specific helpers
const uint FLOAT_SIGN_MASK = 0x80000000;

// Helper function to map floats into lexicographically comparable numbers
uint32_t mapping_helper(uint32_t n) {
  // positive IEEE 754 floats are correctly sorted by default
  // negative floats however are in reversed order and "bigger", as their msb
  // is 1 due to sign bit

  // this method maps the values of the floats so that they can be
  // lexicographically compared.
  return (n & FLOAT_SIGN_MASK) ? ~n : (n ^ FLOAT_SIGN_MASK);
}

} // namespace fpu_utils

#endif

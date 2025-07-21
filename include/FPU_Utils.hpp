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
  int exponent = (1 << sizeExponent) - 2;
  int bias = ((1 << (sizeExponent - 1)) - 1);

  int effectiveExponent = exponent - bias;

  // generate biggest mantissa: 0b1.111...1
  double mantissa = 2.0 - std::pow(2.0, -sizeMantissa);
  return std::ldexp(mantissa, effectiveExponent);
}

// There are two types of possible Min values, normalized and subnormal. As the
// subnormal Min is the we decided to opt for this.
double getMin(uint8_t sizeExponent, uint8_t sizeMantissa) {
  return std::ldexp(1.0, -(1 << (sizeExponent - 1)) - sizeMantissa + 1);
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

bool isPosInf(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  return number == getPositiveInf(sizeExponent, sizeMantissa);
}

bool isNegInf(uint32_t number, uint8_t sizeExponent, uint8_t sizeMantissa) {
  return number == getNegativeInf(sizeExponent, sizeMantissa);
}

// Helper function for mapping of float into lexicographically comparable
// numbers
const uint FLOAT_SIGN_MASK = 0x80000000;

uint32_t mapping_helper(uint32_t n) {
  // positive IEEE 754 floats are correctly sorted by default
  // negative floats however are in reversed order and "bigger", as their msb
  // is 1 due to sign bit

  // this method maps the values of the floats so that they can be
  // lexicographically compared.
  return (n & FLOAT_SIGN_MASK) ? ~n : (n ^ FLOAT_SIGN_MASK);
}

uint32_t getNan() { return 0x7F800001; }
} // namespace fpu_utils

#endif

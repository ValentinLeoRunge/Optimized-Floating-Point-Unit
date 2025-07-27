#ifndef FPU_MUL_SUBMODULE_HPP
#define FPU_MUL_SUBMODULE_HPP

#include "FPU_Utils.hpp"
#include <cstdint>
#include <stdint.h>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

// helper functions
using fpu_utils::getNan;
using fpu_utils::getNegInf;
using fpu_utils::getPosInf;
using fpu_utils::isInf;
using fpu_utils::isNan;
using fpu_utils::isZero;

SC_MODULE(FPU_MUL_SUBMODULE) {

  // inputs
  sc_in<bool> enable;
  sc_in<uint32_t> r1, r2;

  // outputs
  sc_out<uint32_t> ro;
  sc_out<bool> zero, sign, overflow, underflow, inexact, nan;

  // IEEE 754 format paramters
  uint8_t size_exponent, size_mantissa, round_mode;

  sc_event done_event;

  SC_HAS_PROCESS(FPU_MUL_SUBMODULE);

  FPU_MUL_SUBMODULE(sc_module_name name, uint8_t size_exponent,
                    uint8_t size_mantissa, uint8_t round_mode)
      : sc_module(name), size_exponent(size_exponent),
        size_mantissa(size_mantissa), round_mode(round_mode) {
    SC_METHOD(update);
    sensitive << enable << r1 << r2;
    dont_initialize();
  }

  void update() {
    if (!enable.read()) {
      return;
    }

    // DEBUG PRINT
    printf("Mul module has been activated.\n");

    uint32_t a = r1.read();
    uint32_t b = r2.read();

    zero.write(false);
    sign.write(false);
    overflow.write(false);
    underflow.write(false);
    inexact.write(false);
    nan.write(false);

    // handle special multiplication cases:
    // 1) INF * 0 = NAN
    // 2) x * NAN = NAN

    // any infinity multiplied by zero is NAN
    if ((isInf(a, size_exponent, size_mantissa) && isZero(b)) ||
        (isInf(b, size_exponent, size_mantissa) && isZero(a))) {
      printf("Special case INF * 0 = NAN in Mul submodule.\n");
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // any multiplication with nan, except for 0 * nan, is nan
    else if ((isNan(a, size_exponent, size_mantissa) && !isZero(b)) ||
             (isNan(b, size_exponent, size_mantissa) && !isZero(a))) {
      printf("Special case NAN * x = NAN, where x != 0, in Mul submodule.\n");
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // constants
    uint32_t bias = (1 << (size_exponent - 1)) - 1;
    uint32_t mantissa_mask = (1 << size_mantissa) - 1;
    uint32_t exponent_mask = (1 << size_exponent) - 1;

    // extract components
    bool a_sign = a >> 31;
    bool b_sign = b >> 31;
    uint32_t a_biased_exponent = (a >> (31 - size_exponent)) & exponent_mask;
    uint32_t b_biased_exponent = (b >> (31 - size_exponent)) & exponent_mask;
    uint32_t a_mantissa = a & mantissa_mask;
    uint32_t b_mantissa = b & mantissa_mask;

    // STEP 1: calculate biased result exponent and determine sign
    int64_t ro_biased_exponent =
        // (int64_t)(a_biased_exponent +
        // (int64_t)(a_biased_exponent == 0 ? 1 : 0) +
        // b_biased_exponent +
        // (int64_t)(b_biased_exponent == 0 ? 1 : 0) - bias);
        (int64_t)(a_biased_exponent + b_biased_exponent) - bias;
    if (a_biased_exponent == 0) {
      ro_biased_exponent++;
    }
    if (b_biased_exponent == 0) {
      ro_biased_exponent++;
    }

    printf("Biased result exponent is %ld.\n", ro_biased_exponent);
    int64_t shift_exponent = ro_biased_exponent;
    printf("Shift exponent is %ld.\n", shift_exponent);

    // STEP 2: make mantissas explicit
    uint32_t a_mantissa_explicit = (a_biased_exponent == 0)
                                       ? a_mantissa
                                       : ((1ULL << size_mantissa) | a_mantissa);
    uint32_t b_mantissa_explicit = (b_biased_exponent == 0)
                                       ? b_mantissa
                                       : ((1ULL << size_mantissa) | b_mantissa);

    bool round_bit = false;
    bool sticky_bit = false;

    uint8_t ro_sign = a_sign ^ b_sign;
    sign.write(ro_sign);

    printf("A mant: 0x%08X, B mant: 0x%08X.\n", a_mantissa_explicit,
           b_mantissa_explicit);

    // STEP 3: calculate raw mantissa
    uint64_t ro_mantissa_raw =
        (uint64_t)a_mantissa_explicit * (uint64_t)b_mantissa_explicit;
    printf("Raw result mantissa after calculation is 0x%08lX.\n",
           ro_mantissa_raw);

    // STEP 4: shift raw mantissa and adjust exponent
    uint8_t overflow_bit_pos = 2 * size_mantissa + 1;
    uint8_t implicit_bit_pos = 2 * size_mantissa;
    if (ro_mantissa_raw & (1ULL << overflow_bit_pos)) {
      printf("Leading 1 in overflow position, shifting raw mantissa right by "
             "1.\n");
      if (ro_mantissa_raw & 1) {
        printf("Shift lead to loss in precision.\n");
        inexact.write(true);
        round_bit = true;
      }
      ro_mantissa_raw >>= 1;
      ro_biased_exponent++;
    } else {
      while (((ro_mantissa_raw & (1ULL << implicit_bit_pos)) == 0) &&
             ro_biased_exponent > 1) {
        printf("Shifting raw result mantissa left and decreasing result "
               "exponent.\n");
        ro_mantissa_raw <<= 1;
        ro_biased_exponent--;
      }
    }

    // if exponent is 0, but implicit bit pos is 1
    if (ro_biased_exponent == 0 &&
        (ro_mantissa_raw & (1ULL << implicit_bit_pos))) {
      printf("Subnormal mantissas overflowed to normal value.\n");
      ro_biased_exponent = 1;
    }

    // if exponent is 1 and leading 1 isn't in implicit bit pos
    if (ro_biased_exponent == 1 &&
        (ro_mantissa_raw & (1ULL << implicit_bit_pos)) == 0) {
      printf("Switching to subnormal.\n");
      ro_biased_exponent = 0;
    }

    printf("Final result exponent is %ld.\n", ro_biased_exponent);

    // subnormal catch
    if (ro_biased_exponent <= 0) {
      printf("Subnormal result or zero detected.\n");
      if (ro_mantissa_raw == 0) {
        // check for zero
        zero.write(true);
        if (ro_sign) {
          ro.write(0x80000000);
        } else {
          ro.write(0);
        }
        done_event.notify();
        return;
      }
      uint32_t shift = (uint32_t)(1 - shift_exponent);

      printf("Shift is %u.\n", shift);

      if (shift >= overflow_bit_pos + 1) {
        printf("Result too small for subnormal representation.\n");
        if (ro_mantissa_raw != 0) {
          inexact.write(true);
          underflow.write(true);
        }
        if (ro_sign) {
          ro.write(0x80000000);
        } else {
          ro.write(0);
        }
        done_event.notify();
        return;
      }

      printf("Adjusting raw mantissa for gradual underflow.\n");
      uint64_t shift_mask = (1U << shift) - 1;
      sticky_bit = (ro_mantissa_raw & shift_mask) != 0;
      round_bit = (ro_mantissa_raw >> (shift - 1)) & 1;

      ro_mantissa_raw >>= shift;
      printf("Raw mantissa is now 0x%08lX.\n", ro_mantissa_raw);
    }

    // STEP 5: extract result mantissa and adjust rounding bits
    uint32_t ro_mantissa = (ro_mantissa_raw >> size_mantissa) & mantissa_mask;
    if (ro_biased_exponent >= 0) {
      if (size_mantissa > 1) {
        sticky_bit =
            ((ro_mantissa_raw & ((1U << (size_mantissa - 1)) - 1)) != 0) ||
            round_bit;
      }
      round_bit = ro_mantissa_raw & (1U << (size_mantissa - 1));
    } else {
      ro_biased_exponent = 0;
    }

    printf("Result mantissa is 0x%08X.\n", ro_mantissa);

    // set inexact flag if any bits were shifted out of the raw result
    // mantissa
    if (round_bit || sticky_bit) {
      printf("Extracting result mantissa lead to loss in precision.\n");
      inexact.write(true);
    }

    // STEP 6: round
    bool lsb = (ro_mantissa & 1) != 0;
    bool increment = false;
    switch (round_mode) {
    case 0:
      // round to nearest, ties to even
      if (round_bit) {
        if (sticky_bit) {
          printf("Rounding to nearest.\n");
          increment = true;
        } else if (lsb) {
          printf("Tying to even.\n");
          increment = true;
        }
      }
      break;
    case 1:
      // round to nearest, ties away from zero
      if (round_bit) {
        printf("Tying away from zero.\n");
        increment = true;
      }
      break;
    case 2:
      printf("Rounding towards zero.\n");
      // round toward zero
      // truncate -> do nothing
      break;
    case 3:
      // round toward +INF
      if (!ro_sign && (round_bit || sticky_bit)) {
        printf("Rounding towards INF.\n");
        increment = true;
      }
      break;
    case 4:
      // round toward -INF
      if (ro_sign && (round_bit || sticky_bit)) {
        printf("Rounding towards -INF.\n");
        increment = true;
      }
      break;
    default:
      break;
    }

    if (increment) {
      ro_mantissa++;
      if (ro_mantissa > mantissa_mask) {
        printf("Result mantissa overflowed as result of rounding.\n");
        ro_mantissa &= mantissa_mask;
        ro_biased_exponent++;
      }
    }

    // STEP 7: check for overflow
    if (ro_biased_exponent >= exponent_mask) {
      printf("An overflow occured.\n");
      overflow.write(true);
      if (ro_sign) {
        ro.write(getNegInf(size_exponent, size_mantissa));
        sign.write(true);
      } else {
        ro.write(getPosInf(size_exponent, size_mantissa));
      }
      done_event.notify();
      return;
    }

    // STEP 8: check for underflows
    if (ro_biased_exponent == 0) {
    }

    // STEP 9: compose result
    uint32_t ro_result =
        (ro_sign << 31) |
        ((ro_biased_exponent & exponent_mask) << (31 - size_exponent)) |
        (ro_mantissa & mantissa_mask);
    sign.write(ro_sign);
    ro.write(ro_result);
    done_event.notify();
  }
};

#endif

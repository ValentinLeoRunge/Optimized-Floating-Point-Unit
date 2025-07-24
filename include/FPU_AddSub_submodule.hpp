#ifndef FPU_ADDSUB_SUBMODULE_HPP
#define FPU_ADDSUB_SUBMODULE_HPP

#include "FPU_Utils.hpp"
#include <cstdint>
#include <cstdio>
#include <stdint.h>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

// helper functions
using fpu_utils::getNan;
using fpu_utils::getNegInf;
using fpu_utils::getPosInf;
using fpu_utils::isNan;
using fpu_utils::isNegInf;
using fpu_utils::isPosInf;
using fpu_utils::isZero;
using fpu_utils::SIGN_MASK;

SC_MODULE(FPU_ADDSUB_SUBMODULE) {

  // inputs
  sc_in<bool> enable;
  sc_in<uint32_t> r1, r2;
  sc_in<sc_bv<4>> op;

  // outputs
  sc_out<uint32_t> ro;
  sc_out<bool> zero, sign, overflow, underflow, inexact, nan;

  // IEEE 754 format paramters
  uint8_t size_exponent, size_mantissa, round_mode;

  sc_event done_event;

  SC_HAS_PROCESS(FPU_ADDSUB_SUBMODULE);

  FPU_ADDSUB_SUBMODULE(sc_module_name name, uint8_t size_exponent,
                       uint8_t size_mantissa, uint8_t round_mode)
      : sc_module(name), size_exponent(size_exponent),
        size_mantissa(size_mantissa), round_mode(round_mode) {
    SC_METHOD(update);
    sensitive << enable << r1 << r2 << op;
    dont_initialize();
  }

  void update() {
    if (!enable.read()) {
      return;
    }

    // DEBUG PRINT
    printf("AddSub module has been activated: ");

    sc_bv<4> opcode = op.read();
    // 8: add, 9: sub

    if (opcode == "1000") {
      printf("Addition.\n");
    } else {
      printf("Subtraction.\n");
    }

    uint32_t a = r1.read();
    uint32_t b = r2.read();

    zero.write(false);
    sign.write(false);
    overflow.write(false);
    underflow.write(false);
    inexact.write(false);
    nan.write(false);

    // constants
    uint32_t bias = (1 << (size_exponent - 1)) - 1;
    uint32_t mantissa_mask = (1 << size_mantissa) - 1;
    uint32_t exponent_mask = (1 << size_exponent) - 1;

    // extract components
    bool a_sign = a & SIGN_MASK;
    bool b_sign = b & SIGN_MASK;

    uint32_t a_exponent = (a >> (31 - size_exponent)) & exponent_mask;
    uint32_t b_exponent = (b >> (31 - size_exponent)) & exponent_mask;
    uint32_t a_mantissa = a & mantissa_mask;
    uint32_t b_mantissa = b & mantissa_mask;

    // change sign of second operand for subtraction
    if (opcode == "1001") {
      printf("Changed 0x%08X sign from %u to %u.\n", b, b_sign, b_sign ^ 1);
      b_sign ^= 1;
      b = b ^ (b_sign << 31);
      printf("B is now: 0x%08X.\n", b);
    }

    // handle special addition cases:
    // INF + (-INF) = NAN
    // any other operation with INF is INF
    // any other operation with -INF is -INF
    // NAN + x = NAN

    // positive infinity plus negative infinity is NAN
    if ((isPosInf(a, size_exponent, size_mantissa) &&
         isNegInf(b, size_exponent, size_mantissa)) ||
        (isPosInf(b, size_exponent, size_mantissa) &&
         isNegInf(a, size_exponent, size_mantissa))) {
      printf("Special case INF + -INF in AddSub submodule.\n");
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // positive infinity plus/minus anything else is positive infinity
    else if (isPosInf(a, size_exponent, size_mantissa) ||
             isPosInf(b, size_exponent, size_mantissa)) {
      printf("Special case INF +/- x = INF, where x != -/+INF, in AddSub "
             "submodule.\n");
      ro.write(getPosInf(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // negative infinity plus/minus anything else is negative infinity
    else if (isNegInf(a, size_exponent, size_mantissa) ||
             isNegInf(b, size_exponent, size_mantissa)) {
      printf("Special case -INF +/- x = -INF, where x != +/-INF, in AddSub "
             "submodule.\n");
      ro.write(getNegInf(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // any calculation with NAN is NAN
    else if (isNan(a, size_exponent, size_mantissa) ||
             isNan(b, size_exponent, size_mantissa)) {
      printf("Special case NAN + x = NAN in AddSub submodule.\n");
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // STEP 1: make mantissas explicit
    // add leading 1 to mantissa, except for subnormals
    uint32_t a_mantissa_explicit =
        (a_exponent == 0) ? a_mantissa : ((1ULL << size_mantissa) | a_mantissa);
    uint32_t b_mantissa_explicit =
        (b_exponent == 0) ? b_mantissa : ((1ULL << size_mantissa) | b_mantissa);

    bool guard_bit = 0;
    bool round_bit = 0;
    uint32_t sticky_bits = 0;

    // STEP 2: equalize exponents, and shift explicit mantissas
    // only happens when we have at least one normal value
    uint32_t ro_exponent = a_exponent;
    if (a_exponent < b_exponent) {
      uint32_t shift = b_exponent - a_exponent;
      if ((a_mantissa_explicit & ((1U << shift) - 1)) != 0) {
        printf("Uneqal exponents lead to loss in precision through shift.\n");
        // It is possible that entire subnormals are shifted out here
        inexact.write(true);
      }
      guard_bit = (a_mantissa_explicit & (1U << (shift - 1)));
      round_bit =
          (shift >= 2) ? (a_mantissa_explicit & (1U << (shift - 2))) : 0;
      sticky_bits =
          (shift >= 3) ? (a_mantissa_explicit & ((1U << (shift - 2)) - 1)) : 0;
      a_mantissa_explicit >>= shift;
      ro_exponent = b_exponent;
    } else if (b_exponent < a_exponent) {
      uint32_t shift = a_exponent - b_exponent;
      if ((b_mantissa_explicit & ((1U << shift) - 1)) != 0) {
        printf("Uneqal exponents lead to loss in precision through shift.\n");
        // It is possible that entire subnormals are shifted out here
        inexact.write(true);
      }
      guard_bit = (b_mantissa_explicit & (1U << (shift - 1)));
      round_bit =
          (shift >= 2) ? (b_mantissa_explicit & (1U << (shift - 2))) : 0;
      sticky_bits =
          (shift >= 3) ? (b_mantissa_explicit & ((1U << (shift - 2)) - 1)) : 0;
      b_mantissa_explicit >>= shift;
      ro_exponent = a_exponent;
    }

    // STEP 3: calculate raw mantissa
    uint32_t ro_mantissa_raw;
    uint32_t ro_sign;
    if (a_sign == b_sign) {
      ro_mantissa_raw = a_mantissa_explicit + b_mantissa_explicit;
      ro_sign = a_sign;
    } else {
      if (a_mantissa_explicit >= b_mantissa_explicit) {
        ro_mantissa_raw = a_mantissa_explicit - b_mantissa_explicit;
        ro_sign = a_sign;
      } else {
        ro_mantissa_raw = b_mantissa_explicit - a_mantissa_explicit;
        ro_sign = b_sign;
      }
    }

    printf("Raw result mantissa: 0x%08X.\n", ro_mantissa_raw);

    // STEP 4: shift raw mantissa and adjust exponent if needed
    int leading_bit_pos = size_mantissa + 1;
    if (ro_mantissa_raw & (1ULL << leading_bit_pos)) {

      // leading 1 two before '.' (11. or 10.)
      // two unshifted, normal mantissas
      if (ro_mantissa_raw & 1) {
        printf("Large explicit ro mantissa lead to loss in precision through "
               "shift.\n");
        inexact.write(true);
        if ((sticky_bits == 0) && round_bit) {
          sticky_bits = 1;
        }
        round_bit = guard_bit;
        guard_bit = 1;
      }
      ro_mantissa_raw >>= 1;
      ro_exponent++;
    }
    // else {

    // leading 1 one before '.' (01.)
    // unshifted normal and shifted normal or unshifted subnormal
    // leading 1 after '.' (00.)
    // two unshifted subnormals
    // either way nothing to be done to get ro_mantissa_raw in explicit format

    // if (ro_exponent > 0) {
    // only shift for non subnormal exclusive calculations
    // ro_mantissa
    // }
    // while (((ro_mantissa_raw & (1ULL << (leading_bit_pos - 1))) == 0) &&
    // ro_exponent > 0) {
    // ro_mantissa_raw <<= 1;
    // ro_exponent--;
    // }
    // }

    // STEP 5: extract normalized mantissa
    uint32_t ro_mantissa_normalized = ro_mantissa_raw & mantissa_mask;

    printf("Normalized result mantissa: 0x%08X.\n", ro_mantissa_normalized);

    // zero check
    // if ((ro_mantissa_normalized == 0) && (ro_exponent == 0)) {
    // printf("Result before rounding is zero.\n");
    // zero.write(true);
    // ro.write(0);
    // done_event.notify();
    // return;
    // }

    // round, will never apply to subnormal + subnormal calculations
    bool lsb = (ro_mantissa_normalized & 1) != 0;
    bool increment = false;

    switch (round_mode) {
    case 0:
      // round to nearest, ties to even
      if (guard_bit) {
        if (round_bit || sticky_bits) {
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
      if (guard_bit) {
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
      if (!ro_sign && (guard_bit || round_bit || sticky_bits)) {
        printf("Rounding towards INF.\n");
        increment = true;
      }
      break;
    case 4:
      // round toward -INF
      if (ro_sign && (guard_bit || round_bit || sticky_bits)) {
        printf("Rounding towards -INF.\n");
        increment = true;
      }
      break;
    default:
      break;
    }

    if (increment) {
      ro_mantissa_normalized++;
      if (ro_mantissa_normalized > mantissa_mask) {
        printf("Normalized mantissa overflows as result of rounding.\n");
        ro_mantissa_normalized &= mantissa_mask;
        ro_exponent++;
      }
    }

    // check for overflow
    if (ro_exponent >= exponent_mask) {
      overflow.write(true);
      inexact.write(true);
      if (ro_sign) {
        ro.write(getNegInf(size_exponent, size_mantissa));
      } else {
        ro.write(getPosInf(size_exponent, size_mantissa));
      }
      done_event.notify();
      return;
    }

    // check for underflows/subnormals
    if (ro_exponent == 0) {
      if (ro_mantissa_raw == 0) {
        zero.write(true);
        ro.write(0);
        done_event.notify();
        return;
      }
      printf("Exponent not within normalized range.\n");
      int32_t shift = 1 - ro_exponent;
      if (shift > 32) {
      }
      underflow.write(true);
      inexact.write(true);
      ro.write(0);
      done_event.notify();
      return;
    }

    // compose result
    uint32_t ro_result =
        (ro_sign << 31) |
        ((ro_exponent & exponent_mask) << (31 - size_exponent)) |
        (ro_mantissa_normalized & mantissa_mask);
    sign.write(ro_sign);
    ro.write(ro_result);

    // DEBUG PRINT: Result of internal calculation
    printf("Result calculation in AddSub submodule:\n");
    printf("> Input a: 0x%08X, Input b: 0x%08X\n", a, b);
    printf("> Sign: %u, Exponent: %u, Mantissa: 0x%08X\n", ro_sign, ro_exponent,
           ro_mantissa_normalized);
    printf("> Result as bit pattern: 0x%08X\n", ro_result);

    done_event.notify();
  }
};

#endif

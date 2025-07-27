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
    bool a_sign = a >> 31;
    bool b_sign = b >> 31;
    uint32_t a_exponent = (a >> (31 - size_exponent)) & exponent_mask;
    uint32_t b_exponent = (b >> (31 - size_exponent)) & exponent_mask;
    uint32_t a_mantissa = a & mantissa_mask;
    uint32_t b_mantissa = b & mantissa_mask;

    // handle special addition cases:
    // INF + (-INF) = NAN
    // any other operation with INF is INF
    // any other operation with -INF is -INF
    // NAN + x = NAN

    // change sign of second operand for subtraction
    if (opcode == "1001") {
      printf("Changed operand 0x%08X sign from %u to %u.\n", b, b_sign,
             b_sign ^ 1);
      b_sign ^= 1;
      b ^= (b_sign << 31);
    }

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
      sign.write(true);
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
    uint32_t a_mantissa_explicit =
        (a_exponent == 0) ? a_mantissa : ((1U << size_mantissa) | a_mantissa);
    uint32_t b_mantissa_explicit =
        (b_exponent == 0) ? b_mantissa : ((1U << size_mantissa) | b_mantissa);

    bool round_bit = false;
    bool sticky_bit = false;

    bool is_subnormal_a = (a_exponent == 0) && (a_mantissa != 0);
    bool is_subnormal_b = (b_exponent == 0) && (b_mantissa != 0);
    uint32_t a_effective_exponent = is_subnormal_a ? 1 : a_exponent;
    uint32_t b_effective_exponent = is_subnormal_b ? 1 : b_exponent;
    printf("Effective Exponent a: %u\n", a_effective_exponent);
    printf("Effective Exponent b: %u\n", b_effective_exponent);

    // STEP 2: align exponents, and shift explicit mantissas
    uint32_t ro_exponent = a_exponent;
    uint32_t shift = 0;
    if (a_effective_exponent < b_effective_exponent) {
      shift = b_effective_exponent - a_effective_exponent;
      printf("Shifting explicit mantissa a right by %u.\n", shift);
      if ((a_mantissa_explicit & ((1U << shift) - 1)) != 0) {
        printf("Unequal exponents lead to loss in mantissa precision through "
               "shift.\n");
        // It is possible that entire mantissas are shifted out here
        inexact.write(true);
      }
      // store rouding bits
      if (shift <= size_mantissa + 1) {
        round_bit = (a_mantissa_explicit & (1U << (shift - 1)));
      }
      if (shift >= 2) {
        sticky_bit = (a_mantissa_explicit & ((1U << (shift - 1)) - 1)) != 0;
      }
      a_mantissa_explicit >>= shift;
      ro_exponent = b_effective_exponent;
    } else if (b_effective_exponent < a_effective_exponent) {
      shift = a_effective_exponent - b_effective_exponent;
      printf("Shifting explicit mantissa b right by %u.\n", shift);
      if ((b_mantissa_explicit & ((1U << shift) - 1)) != 0) {
        printf("Unequal exponents lead to loss in mantissa precision through "
               "shift.\n");
        inexact.write(true);
      }
      if (shift <= size_mantissa + 1) {
        round_bit = (b_mantissa_explicit & (1U << (shift - 1)));
      }
      if (shift >= 2) {
        sticky_bit = (b_mantissa_explicit & ((1U << (shift - 1)) - 1)) != 0;
      }
      b_mantissa_explicit >>= shift;
      ro_exponent = a_effective_exponent;
    }

    printf("Equalized result exponent is %u.\n", ro_exponent);

    // STEP 3: calculate raw mantissa and determine sign
    uint32_t ro_mantissa_raw;
    uint32_t ro_sign;
    if (a_sign == b_sign) {
      printf("Adding explicit mantissas.\n");
      ro_mantissa_raw = a_mantissa_explicit + b_mantissa_explicit;
      ro_sign = a_sign;
    } else {
      if (a_mantissa_explicit >= b_mantissa_explicit) {
        printf("Subtracting explicit mantissa b from explicit mantissa a.\n");
        ro_mantissa_raw = a_mantissa_explicit - b_mantissa_explicit;
        ro_sign = a_sign;
      } else {
        printf("Subtracting explicit mantissa a from explicit mantissa b.\n");
        ro_mantissa_raw = b_mantissa_explicit - a_mantissa_explicit;
        ro_sign = b_sign;
      }
    }

    sign.write(ro_sign);

    printf("Raw result mantissa after calculation is 0x%08X.\n",
           ro_mantissa_raw);

    // STEP 4: shift raw mantissa and adjust exponent
    uint8_t overflow_bit_pos = size_mantissa + 1;
    uint8_t implicit_bit_pos = size_mantissa;
    if (ro_mantissa_raw & (1U << overflow_bit_pos)) {
      printf("Leading 1 in overflow position, shifting raw mantissa right by "
             "1.\n");
      if (ro_mantissa_raw & 1) {
        printf("Shift lead to loss in precision.\n");
        inexact.write(true);
        round_bit = true;
      } else {
        round_bit = false;
      }
      sticky_bit |= round_bit;
      ro_mantissa_raw >>= 1;
      ro_exponent++;
    } else {
      while (((ro_mantissa_raw & (1U << implicit_bit_pos)) == 0) &&
             ro_exponent > 1) {
        printf("Shifting raw result mantissa left and decreasing result "
               "exponent.\n");
        ro_mantissa_raw <<= 1;
        ro_exponent--;
      }
    }

    // if exponent is 0, but implicit bit pos is 1
    if (ro_exponent == 0 && (ro_mantissa_raw & (1U << implicit_bit_pos))) {
      printf("Subnormal mantissas overflowed to normal value.\n");
      ro_exponent = 1;
    }

    // if exponent is 1 and leading 1 isn't in implicit bit pos
    if (ro_exponent == 1 && (ro_mantissa_raw & (1U << implicit_bit_pos)) == 0) {
      printf("Switching to subnormal.\n");
      ro_exponent = 0;
    }

    // STEP 5: extract normalized mantissa
    uint32_t ro_mantissa_normalized = ro_mantissa_raw & mantissa_mask;
    printf("Normalized result mantissa: 0x%08X.\n", ro_mantissa_normalized);

    // STEP 6: round
    bool lsb = (ro_mantissa_normalized & 1) != 0;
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
      ro_mantissa_normalized++;
      if (ro_mantissa_normalized > mantissa_mask) {
        printf("Normalized mantissa overflowed as result of rounding.\n");
        ro_mantissa_normalized &= mantissa_mask;
        ro_exponent++;
      }
    }

    // STEP 7: check for overflow
    if (ro_exponent >= exponent_mask) {
      printf("An overflow occured.\n");
      inexact.write(true);
      overflow.write(true);
      if (ro_sign) {
        ro.write(getNegInf(size_exponent, size_mantissa));
      } else {
        ro.write(getPosInf(size_exponent, size_mantissa));
      }
      done_event.notify();
      return;
    }

    // STEP 8: check for underflows
    if (ro_exponent == 0) {
      printf("Exponent not within normalized range.\n");
      if (inexact.read()) {
        // I believe for AddSub, this can never be reached
        underflow.write(true);
      }
      if (ro_mantissa_raw == 0) {
        // check for zero
        zero.write(true);
        ro.write(0);
        done_event.notify();
        return;
      }
    }

    // STEP 9: compose result
    uint32_t ro_result =
        (ro_sign << 31) |
        ((ro_exponent & exponent_mask) << (31 - size_exponent)) |
        (ro_mantissa_normalized & mantissa_mask);
    sign.write(ro_sign);
    ro.write(ro_result);
    done_event.notify();
  }
};

#endif

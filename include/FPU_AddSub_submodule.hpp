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
using fpu_utils::getNegInf;
using fpu_utils::getNegNan;
using fpu_utils::getPosInf;
using fpu_utils::getPosNan;
using fpu_utils::isNegInf;
using fpu_utils::isNegNan;
using fpu_utils::isPosInf;
using fpu_utils::isPosNan;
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
    printf("AddSub module has been activated.\n");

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
    bool a_sign = (a >> 31) & 1;
    bool b_sign = (b >> 31) & 1;
    uint32_t a_exponent = (a >> size_mantissa) & exponent_mask;
    uint32_t b_exponent = (b >> size_mantissa) & exponent_mask;
    uint32_t a_mantissa = a & mantissa_mask;
    uint32_t b_mantissa = b & mantissa_mask;

    sc_bv<4> opcode = op.read();
    // 8: add, 9: sub

    // change sign of second operand for subtraction
    if (opcode == "1001") {
      b_sign ^= 1;
    }

    // handle special addition cases:
    // INF + (-INF) = NAN
    // NAN + x = NAN

    // positive infinity plus negative infinity is NAN
    if ((isPosInf(a, size_exponent, size_mantissa) &&
         isNegInf(b, size_exponent, size_mantissa)) ||
        (isPosInf(b, size_exponent, size_mantissa) &&
         isNegInf(a, size_exponent, size_mantissa))) {
      printf("Special case INF + -INF in AddSub submodule.\n");
      nan.write(true);
      ro.write(getPosNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // any calculation with +NAN is +NAN
    else if (isPosNan(a, size_exponent, size_mantissa) ||
             isPosNan(b, size_exponent, size_mantissa)) {
      printf("Special case +NAN + x in AddSub submodule.\n");
      nan.write(true);
      ro.write(getPosNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // any calculation with -NAN is -NAN
    else if (isNegNan(a, size_exponent, size_mantissa) ||
             isNegNan(b, size_exponent, size_mantissa)) {
      printf("Special case -NAN + x in AddSub submodule.\n");
      nan.write(true);
      ro.write(getNegNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // add leading 1 to mantissa, except for subnormals
    uint64_t a_mantissa_explicit =
        (a_exponent == 0) ? a_mantissa : ((1ULL << size_mantissa) | a_mantissa);
    uint64_t b_mantissa_explicit =
        (b_exponent == 0) ? b_mantissa : ((1ULL << size_mantissa) | b_mantissa);

    // determine sign
    uint8_t ro_sign = a_sign ^ b_sign;

    // equalize exponents and adjust mantissas
    uint32_t ro_exponent = a_exponent;
    if (a_exponent < b_exponent) {
      a_mantissa >>= (b_exponent - a_exponent);
      a_exponent = b_exponent;
      ro_exponent = a_exponent;
      inexact.write(true);
    } else if (b_exponent < a_exponent) {
      b_mantissa >>= (a_exponent - b_exponent);
      b_exponent = a_exponent;
      ro_exponent = a_exponent;
      inexact.write(true);
    }

    // calculate raw mantissa
    uint64_t ro_mantissa;
    if (a_sign == b_sign) {
      ro_mantissa = a_mantissa + b_mantissa;
      ro_sign = a_sign;
    } else {
      if (a_mantissa > b_mantissa) {
        ro_mantissa = a_mantissa - b_mantissa;
        ro_sign = a_sign;
      } else {
        ro_mantissa = b_mantissa - a_mantissa;
        ro_sign = b_sign;
      }
    }

    // normalize mantissa and adjust exponent
    int leading_bit_pos = size_mantissa + 1;
    if (ro_mantissa & (1ULL << leading_bit_pos)) {
      // leading 1 two before '.'
      if (ro_mantissa & 1) {
        inexact.write(true);
      }
      ro_mantissa >>= 1;
      ro_exponent++;
    } else if (ro_mantissa & (1ULL << (leading_bit_pos - 1))) {
      // leading 1 one before '.' -> nothing to be done
    } else {
      // leading 1 after '.'
      while (((ro_mantissa & (1ULL << (leading_bit_pos - 1))) == 0) &&
             ro_exponent > 0) {
        ro_mantissa <<= 1;
        ro_exponent--;
      }
    }

    // extract normalized mantissa
    uint64_t mantissa_mask_64 = ((1ULL << size_mantissa) - 1);
    uint32_t ro_mantissa_normalized =
        (ro_mantissa >> (size_mantissa)) & mantissa_mask_64;

    // extract rounding bits
    bool round_bit = (ro_mantissa >> (size_mantissa - 1)) & 1;
    bool sticky_bit = (ro_mantissa & ((1ULL << (size_mantissa - 1)) - 1)) != 0;

    // round
    bool increment = false;
    switch (round_mode) {
    case 0:
      // round to nearest, ties to even
      if (round_bit && (sticky_bit || (ro_mantissa_normalized & 1))) {
        increment = true;
      }
      break;
    case 1:
      // round to nearest, ties away from zero
      if (round_bit) {
        increment = true;
      }
      break;
    case 2:
      // round toward zero
      // truncate -> do nothing
      break;
    case 3:
      // round toward +INF
      if (!ro_sign && (round_bit || sticky_bit)) {
        increment = true;
      }
      break;
    case 4:
      // round toward -INF
      if (ro_sign && (round_bit || sticky_bit)) {
        increment = true;
      }
      break;
    default:
      break;
    }

    if (increment) {
      ro_mantissa_normalized++;
      if (ro_mantissa_normalized > mantissa_mask) {
        ro_mantissa_normalized &= mantissa_mask;
        ro_exponent++;
      }
    }

    // check for overflow
    if (ro_exponent >= (int64_t)exponent_mask) {
      overflow.write(true);
      if (ro_sign) {
        ro.write(getNegInf(size_exponent, size_mantissa));
      } else {
        ro.write(getPosInf(size_exponent, size_mantissa));
      }
      done_event.notify();
      return;
    }

    // check for underflows/subnormals
    if (ro_exponent <= 0) {
      printf("Exponent not within normalized range.\n");
      underflow.write(true);
      ro.write(0);
      done_event.notify();
      return;
    }

    // compose result
    uint32_t ro_result = (ro_sign << 31) |
                         ((ro_exponent & exponent_mask) << size_mantissa) |
                         (ro_mantissa_normalized & mantissa_mask);
    sign.write(ro_sign);
    ro.write(ro_result);

    // DEBUG PRINT: Result of internal calculation
    printf("Result calculation in AddSub submodule:\n");
    printf("> Input a: 0x%08X, Input b: 0x%08X\n", a, b);
    printf("> Sign: %u, Exponent: %u, Mantissa: 0x%08X\n", ro_sign, ro_exponent,
           ro_mantissa);
    printf("> Result as bit pattern: 0x%08X\n", ro_result);

    done_event.notify();
  }
};

#endif

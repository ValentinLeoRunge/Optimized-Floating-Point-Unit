#ifndef FPU_MUL_SUBMODULE_HPP
#define FPU_MUL_SUBMODULE_HPP

#include "FPU_Utils.hpp"
#include "sysc/datatypes/fx/scfx_ieee.h"
#include <cstdint>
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

SC_MODULE(FPU_MUL_SUBMODULE) {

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

  SC_HAS_PROCESS(FPU_MUL_SUBMODULE);

  FPU_MUL_SUBMODULE(sc_module_name name, uint8_t size_exponent,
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
    // 2) x * 0 = 0
    // 3) x * NAN = NAN

    // positive infinity multiplied by zero is +NAN
    if ((isPosInf(a, size_exponent, size_mantissa) && isZero(b)) ||
        (isPosInf(b, size_exponent, size_mantissa) && isZero(a))) {
      printf("Special case +INF * 0 in Mul submodule.\n");
      nan.write(true);
      ro.write(getPosNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // negative infinity multiplied by zero is -NAN
    else if ((isNegInf(a, size_exponent, size_mantissa) && isZero(b)) ||
             (isNegInf(b, size_exponent, size_mantissa) && isZero(a))) {
      printf("Special case -INF * 0 in Mul submodule.\n");
      nan.write(true);
      ro.write(getNegNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // any multiplication with 0 is 0
    else if (isZero(a) || isZero(b)) {
      printf("Special case x * 0 in Mul submodule.\n");
      zero.write(true);
      ro.write(0);
      done_event.notify();
      return;
    }

    // any multiplication with +nan is +nan
    else if (isPosNan(a, size_exponent, size_mantissa) ||
             isPosNan(b, size_exponent, size_mantissa)) {
      printf("Special case +NAN * x, where x != 0, in Mul submodule.\n");
      nan.write(true);
      ro.write(getPosNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // any multiplication with -nan is -nan
    else if (isNegNan(a, size_exponent, size_mantissa) ||
             isNegNan(b, size_exponent, size_mantissa)) {
      printf("Special case -NAN * x, where x != 0, in Mul submodule.\n");
      nan.write(true);
      ro.write(getNegNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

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

    // add leading 1 to mantissa, except for subnormals
    uint64_t a_mantissa_explicit =
        (a_exponent == 0) ? a_mantissa : ((1ULL << size_mantissa) | a_mantissa);
    uint64_t b_mantissa_explicit =
        (b_exponent == 0) ? b_mantissa : ((1ULL << size_mantissa) | b_mantissa);

    // determine sign
    uint8_t ro_sign = a_sign ^ b_sign;

    // calculate exponent sum
    int64_t ro_exponent =
        (int64_t)a_exponent + (int64_t)b_exponent - (int64_t)bias;

    // calculate mantissa product
    // product is up to 2*(size_mantissa + 1) bits wide
    uint64_t ro_mantissa = a_mantissa_explicit * b_mantissa_explicit;

    // normalize mantissa and adjust exponent
    int leading_bit_pos = 2 * size_mantissa + 1;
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

    // set inexact flag if anything was truncated during normalization
    if (round_bit || sticky_bit) {
      inexact.write(true);
    }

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

    // check for subnormals
    if (ro_exponent <= 0) {
      int64_t shift = 1 - ro_exponent;
      bool is_subnormal = ((uint64_t)ro_mantissa_normalized >> shift) != 0;

      bool sub_round_bit = (ro_mantissa_normalized >> (shift - 1) & 1);
      bool sub_sticky_bit =
          (ro_mantissa_normalized & ((1ULL << (shift - 1)) - 1)) != 0;

      if (!is_subnormal || sub_round_bit || sub_sticky_bit) {
        // rounded subnormals also underflow
        underflow.write(true);
      }

      if (shift >= 64) {
        // number too small to be a subnormal
        printf("Complete underflow to zero.\n");
        ro.write(0);
        zero.write(true);
        done_event.notify();
        return;
      }

      uint64_t subnormal_mantissa = ((uint64_t)ro_mantissa_normalized) >> shift;

      // set inexact flag if anything was truncated during shift
      if (sub_round_bit || sub_sticky_bit) {
        inexact.write(true);
      }

      // round subnormals
      bool sub_increment = false;
      switch (round_mode) {
      case 0:
        // round to nearest, ties to even
        if (sub_round_bit && (sub_sticky_bit || (subnormal_mantissa & 1))) {
          sub_increment = true;
        }
        break;
      case 1:
        // round to nearest, ties away from zero
        if (sub_round_bit) {
          sub_increment = true;
        }
        break;
      case 2:
        // round toward zero
        // truncate -> do nothing
        break;
      case 3:
        // round toward +INF
        if (!ro_sign && (sub_round_bit || sub_sticky_bit)) {
          sub_increment = true;
        }
        break;
      case 4:
        // round toward -INF
        if (ro_sign && (sub_round_bit || sub_sticky_bit)) {
          sub_increment = true;
        }
        break;
      default:
        break;
      }

      if (sub_increment) {
        subnormal_mantissa++;
        if (subnormal_mantissa > mantissa_mask) {
          // subnormal round up beyond subnormal range
          ro.write(0);
          zero.write(true);
          done_event.notify();
          return;
        }
      }

      // compose subnormal result
      uint32_t ro_result = (ro_sign << 31) | (0 << size_mantissa) |
                           (subnormal_mantissa & mantissa_mask);
      ro.write(ro_result);
      sign.write(ro_sign);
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
    printf("Result calculation in Mul submodule:\n");
    printf("> Input a: 0x%08X, Input b: 0x%08X\n", a, b);
    printf("> Sign: %u, Exponent: %u, Mantissa: 0x%08X\n", ro_sign, ro_exponent,
           ro_mantissa_normalized);
    printf("> Result as bit pattern: 0x%08X\n", ro_result);

    done_event.notify();
  }
};

#endif

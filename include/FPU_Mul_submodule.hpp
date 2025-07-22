#ifndef FPU_MUL_SUBMODULE_HPP
#define FPU_MUL_SUBMODULE_HPP

#include "FPU_Utils.hpp"
#include <cstdint>
#include <stdint.h>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

// helper functions
using fpu_utils::getNegNan;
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
    else if (isPosNan(a, size_exponent, size_mantissa) ||
             isPosNan(b, size_exponent, size_mantissa)) {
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

    // add leading 1 to mantissa
    uint64_t a_mantissa_explicit = (1 << size_mantissa) | a_mantissa;
    uint64_t b_mantissa_explicit = (1 << size_mantissa) | b_mantissa;

    // determine sign
    uint8_t ro_sign = a_sign ^ b_sign;

    // calculate exponent
    uint32_t ro_exponent = a_exponent + b_exponent - bias;

    // calculate mantissa
    uint64_t ro_mantissa = a_mantissa_explicit * b_mantissa_explicit;

    // normalize mantissa and adjust exponent
    if (ro_mantissa & (1 << (2 * size_mantissa))) {
      ro_mantissa >>= 1;
      ro_exponent++;
    }

    // extract normalized mantissa
    uint32_t ro_mantissa_normalized =
        (ro_mantissa >> size_mantissa) & mantissa_mask;

    // compose in IEEE 754 format
    uint32_t ro_result = (ro_sign << 31) |
                         ((ro_exponent & exponent_mask) << size_mantissa) |
                         (ro_mantissa_normalized & mantissa_mask);

    // round
    bool lastBit = (ro_mantissa << (size_mantissa - 1)) >> 31;

    if (round_mode == 0 && lastBit) {
      // round to nearest, ties to even
      bool beforeLastBit = (ro_mantissa << (size_mantissa - 2)) >> 31;
      if (beforeLastBit) {
        ro_mantissa++;
      } else {
        ro_mantissa--;
      }
    } else if (round_mode == 1 && lastBit) {
      // round to nearest, ties away from zero
      ro_mantissa++;
    } else if (round_mode == 2) {
      // round toward zero
      // do nothing
    } else if (round_mode == 3 && lastBit) {
      // round toward +inf
      if (ro_sign == 0) {
        ro_mantissa++;
      } else {
        // do nothing
      }
    } else if (round_mode == 4 && lastBit) {
      // round toward -inf
      if (ro_sign == 0) {
        // do nothing
      } else {
        ro_mantissa++;
      }
    }

    // write final outputs
    sign.write(ro_sign);
    ro.write(ro_result);

    // DEBUG PRINT: Result of internal calculation
    printf("Result calculation in Mul submodule:\n");
    printf("> Sign: %u, Exponent: %u, Mantissa: %u\n", ro_sign, ro_exponent,
           ro_mantissa_normalized);
    printf("> Result as bit pattern (uint32_t): %u\n", ro_result);

    done_event.notify();
  }
};

#endif

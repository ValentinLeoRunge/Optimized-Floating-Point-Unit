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
    printf("AddSub module has been activated.\n");

    uint32_t a = r1.read();
    uint32_t b = r2.read();

    zero.write(false);
    sign.write(false);
    overflow.write(false);
    underflow.write(false);
    inexact.write(false);
    nan.write(false);

    // helper flag to mark special case calculations
    bool special_case = false;

    // extract sign bits, exponent bits, and mantissa bits from inputs
    bool a_sign = (a >> 31) & 1;
    bool b_sign = (b >> 31) & 1;

    uint32_t a_exponent = (a << 1);
    a_exponent >>= (size_mantissa + 1);
    uint32_t b_exponent = (b << 1);
    b_exponent >>= (size_mantissa + 1);

    uint32_t a_mantissa = (a << (size_exponent + 1));
    a_mantissa >>= (size_exponent + 1);
    a_mantissa |= (1u << size_mantissa);
    uint32_t b_mantissa = (b << (size_exponent + 1));
    b_mantissa >>= (size_exponent + 1);
    b_mantissa |= (1u << size_mantissa);

    uint32_t ro_result;

    // different behaviour depending on operation
    sc_bv<4> opcode = op.read();
    // 8: add, 9: sub

    // change sign
    if (opcode == "1001") {
      b_sign = b_sign ^ 1u;
    }

    // handle special addition cases:
    // x + 0 = x
    // INF + x = INF, where x is positive
    // -INF + x = -INF, where x is negative
    // INF + (-INF) = NAN
    // a + (-b) = 0

    // if either input is zero, result is the other number
    if (isZero(a)) {
      if (isZero(b)) {
        printf("Special case 0 + 0 in AddSub submodule.\n");
        zero.write(true);
        ro.write(0);
      } else {
        printf("Special case 0 + x in AddSub submodule.\n");
        ro.write(b);
      }
      done_event.notify();
      return;
    } else if (isZero(b)) {
      printf("Special case x + 0 in AddSub submodule.\n");
      ro.write(a);
      done_event.notify();
      return;
    }

    // positive infinity plus anything positive is positive infinity
    else if ((isPosInf(a, size_exponent, size_mantissa) && b_sign) ||
             (isPosInf(b, size_exponent, size_mantissa) && a_sign)) {
      printf("Special case INF + x, where x > 0, in AddSub submodule.\n");
      overflow.write(true);
      ro.write(getPosInf(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // negative infinity plus anything negative is negative infinity
    else if ((isNegInf(a, size_exponent, size_mantissa) && !b_sign) ||
             (isNegInf(b, size_exponent, size_mantissa) && !a_sign)) {
      printf("Special case -INF + x, where x < 0, in AddSub submodule.\n");
      overflow.write(true);
      sign.write(true);
      ro.write(getNegInf(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // positive infinity plus negative infinity is NAN
    else if ((isPosInf(a, size_exponent, size_mantissa) &&
              isNegInf(b, size_exponent, size_mantissa)) ||
             (isPosInf(b, size_exponent, size_mantissa) &&
              isNegInf(a, size_exponent, size_mantissa))) {
      printf("Special case INF + -INF in AddSub submodule.\n");
      nan.write(true);
      ro.write(getPosNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // any number plus its negative is zero
    else if (a_sign != b_sign && a_exponent == b_exponent &&
             a_mantissa == b_mantissa) {
      printf("Special case x + (-x) in AddSub submodule.\n");
      zero.write(true);
      ro.write(0);
      done_event.notify();
      return;
    }

    // equalize exponents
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

    bool ro_sign;
    uint32_t ro_mantissa;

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

    // normalize ro_mantissa
    int shiftCounter = 0;
    while (((ro_mantissa >> 31) & 1) == 0 && ro_mantissa != 0) {
      ro_mantissa <<= 1;
      shiftCounter++;
    }
    ro_mantissa <<= 1;
    ro_exponent -= shiftCounter;

    bool lastBit = (ro_mantissa << (size_mantissa - 1)) >> 31;

    // round based on round mode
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

    ro_result = 0;
    ro_result = ro_sign << 31;
    ro_result |= (ro_exponent << size_mantissa);
    ro_result |= (ro_mantissa >> (size_exponent + 1));

    sign.write(ro_sign);
    ro.write(ro_result);

    // DEBUG PRINT: Result of internal calculation
    printf("Result calculation in AddSub submodule:\n");
    printf("> Sign: %u, Exponent: %u, Mantissa: %u\n", ro_sign, ro_exponent,
           ro_mantissa);
    printf("> Result as bit pattern (uint32_t): %u\n", ro_result);

    done_event.notify();
  }
};

#endif

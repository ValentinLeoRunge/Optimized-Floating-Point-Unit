#ifndef FPU_ADDSUB_SUBMODULE_HPP
#define FPU_ADDSUB_SUBMODULE_HPP

#include <cstdint>
#include <stdint.h>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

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

  SC_HAS_PROCESS(FPU_ADDSUB_SUBMODULE);

  FPU_ADDSUB_SUBMODULE(sc_module_name name, uint8_t size_exponent,
                       uint8_t size_mantissa, uint8_t round_mode)
      : sc_module(name), size_exponent(size_exponent),
        size_mantissa(size_mantissa), round_mode(round_mode) {
    SC_THREAD(update);
    sensitive << r1 << r2 << enable;
  }

  void update() {
    while (true) {
      wait();
      if (enable.read()) {

        // extract sign bits, exponent bits, and mantissa bits from inputs
        uint32_t a_bits = r1.read();
        uint32_t b_bits = r2.read();

        bool a_sign = (a_bits >> 31) & 0x1;
        bool b_sign = (b_bits >> 31) & 0x1;

        uint32_t a_exponent = (a_bits << 1);
        a_exponent >>= (size_mantissa + 1);

        uint32_t b_exponent = (b_bits << 1);
        b_exponent >>= (size_mantissa + 1);

        uint32_t a_mantissa = (a_bits << (size_exponent + 1));
        a_mantissa >>= (size_exponent + 1);
        a_mantissa |= (1u << size_mantissa);

        uint32_t b_mantissa = (b_bits << (size_exponent + 1));
        b_mantissa >>= (size_exponent + 1);
        b_mantissa |= (1u << size_mantissa);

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

        // different behaviour depending on operation
        sc_bv<4> opcode = op.read();
        // 8: add, 9: sub

        bool ro_sign;
        uint32_t ro_mantissa;

        // change sign
        if (opcode == "1001") {
          b_sign = b_sign ^ 1u;
        }

        // for addition, following special cases need to be checked:
        // INF+INF = INF
        // INF+(-INF) = NAN
        // a+(-b) = 0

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

        uint32_t ro_result = 0;
        ro_result = ro_sign << 31;
        ro_result |= (ro_exponent << size_mantissa);
        ro_result |= (ro_mantissa >> (size_exponent + 1));

        printf("sign result: %u\n", ro_sign);
        printf("exponent result: %u\n", ro_exponent);
        printf("mantissa result: %u\n", ro_mantissa);
        printf("Result in addsub: %u\n", ro_result);

        ro.write(ro_result);
      }
    }
  }
};

#endif

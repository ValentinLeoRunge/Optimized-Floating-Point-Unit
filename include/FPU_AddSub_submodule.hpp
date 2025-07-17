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
        uint32_t ro_exponent;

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

        if (opcode == "1000") {
          // for addition, following special cases need to be checked:
          // INF+INF = INF
          // INF+(-INF) = NAN
          //
          // differentiate: pos+pos, neg+neg, pos+neg and neg+pos.
          // flow: is add? -> is pospos? -> sub
          // difference is only if we add r sub the mantissas
        } else if (opcode == "1001") {
        }
      }
    }
  }
};

#endif

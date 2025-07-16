#ifndef FPU_MINMAX_SUBMODULE_HPP
#define FPU_MINMAX_SUBMODULE_HPP

#include <stdint.h>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

SC_MODULE(FPU_MINMAX_SUBMODULE) {

  // inputs
  sc_in<bool> clk, enable;
  sc_in<uint32_t> r1, r2, r3;
  sc_in<sc_bv<4>> op;

  // outputs
  sc_out<uint32_t> ro;
  sc_out<bool> zero, sign, overflow, underflow, inexact, nan;

  // IEEE 754 format paramters
  uint8_t size_exponent, size_mantissa, round_mode;

  SC_HAS_PROCESS(FPU_MINMAX_SUBMODULE);

  FPU_MINMAX_SUBMODULE(sc_module_name name, uint8_t size_exponent,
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
      }
    }
  }
};

#endif

#ifndef FPU_MUL_SUBMODULE_HPP
#define FPU_MUL_SUBMODULE_HPP

<<<<<<< HEAD
// macros
#define FLOAT_SIGN_MASK 0x80000000

#include <cstdint>
    == == ==
    =
#include "sysc/kernel/sc_module.h"
        >>>>>>>
        25d39e4(fixed method /
                threading logic so signals propagate at the right times.)
#include <stdint.h>
#include <systemc>

            using namespace sc_core;
using namespace sc_dt;

SC_MODULE(FPU_MINMAX_SUBMODULE) {

  // inputs
  sc_in<bool> enable;
  sc_in<uint32_t> r1, r2;
  sc_in<sc_bv<4>> op;

  // outputs
  sc_out<uint32_t> ro;
  sc_out<bool> zero, sign, overflow, underflow, inexact, nan;

  // IEEE 754 format paramters
  uint8_t size_exponent, size_mantissa, round_mode;

  // Helper function for mapping of float into lexicographically comparable
  // numbers
  uint32_t mapping_helper(uint32_t n) {
    // positive IEEE 754 floats are correctly sorted by default
    // negative floats however are in reversed order and "bigger", as their msb
    // is 1 due to sign bit

    // this method maps the values of the floats so that they can be
    // lexicographically compared.
    return (n & FLOAT_SIGN_MASK) ? ~n : (n ^ FLOAT_SIGN_MASK);
  }

  // Helper function to determine whether a number equals the representation of
  // NaN
  bool nan_helper(uint32_t n) {
    // IEEE representation of NaN: sign egal, exponent all 1s, mantissa non zero
    uint32_t exponent_mask = ((1u << size_exponent) - 1) << size_mantissa;
    uint32_t mantissa_mask = (1u << size_mantissa) - 1;

    return ((n & exponent_mask) == exponent_mask) && (n & mantissa_mask);
  }

  SC_HAS_PROCESS(FPU_MINMAX_SUBMODULE);

  FPU_MINMAX_SUBMODULE(sc_module_name name, uint8_t size_exponent,
                       uint8_t size_mantissa, uint8_t round_mode)
      : sc_module(name), size_exponent(size_exponent),
<<<<<<< HEAD
        size_mantissa(size_mantissa), round_mode(round_mode) {
    SC_METHOD(update);
    sensitive << enable;
    dont_initialize();
  }

  void update() {
    if (!enable.read()) {
>>>>>>> 25d39e4 (fixed method/threading logic so signals propagate at the right times.)
      return;
    }

    // read inputs
    uint32_t a_bits = r1.read();
    uint32_t b_bits = r2.read();

    // edge case: either a, b or both are NaN
    bool a_nan = nan_helper(a_bits);
    bool b_nan = nan_helper(b_bits);

    // nan handling
    if (a_nan && b_nan) {
      ro.write(a_bits);
      nan.write(1);

      overflow.write(0);
      underflow.write(0);
      inexact.write(0);
      zero.write(0);
      sign.write(0);
      return;
    } else if (a_nan) {

      
      nan.write(1);

      overflow.write(0);
      underflow.write(0);
      inexact.write(0);

      zero.write(b_bits != 0);

      if (b_bits & FLOAT_SIGN_MASK) {
        sign.write(1);
      } else
        sign.write(0);
        
      ro.write(b_bits);
      return;
    } else if (b_nan) {

      
      nan.write(1);

      overflow.write(0);
      underflow.write(0);
      inexact.write(0);

      zero.write(a_bits != 0);

      if (a_bits & FLOAT_SIGN_MASK) {
        sign.write(1);
      } else
        sign.write(0);
        
      ro.write(a_bits);
      return;
    }

    // map to comparable keys
    uint32_t a = mapping_helper(a_bits);
    uint32_t b = mapping_helper(b_bits);

    uint32_t res;
    // which op?
    if (op.read().to_uint() == 13) {
      res = (a <= b) ? a_bits : b_bits;
    } else if (op.read().to_uint() == 14) {
      res = (a >= b) ? a_bits : b_bits;
    } else {
      fprintf(stderr, "Invalid opcode for Min/Max module: %d",
              op.read().to_uint());
      exit(1);
    }

    // write result in ro
    

    // set flags
    zero.write(res != 0);

    if (res & FLOAT_SIGN_MASK) {
      sign.write(1);
    } else
      sign.write(0);

    overflow.write(0);
    underflow.write(0);
    inexact.write(0);
    nan.write(0);

    //printf(">------------------------------\nResult calculation in Min/Max "
    //       "submodule:\n");
    //printf("Sign: %u, Exponent: %u, Mantissa: %u\n", ro_sign, ro_exponent,
    //       ro_mantissa_normalized);
    //printf("Result as bit pattern (uint32_t): %u\n", res);
    //printf("Result as float: %f\n", ro_result_float);
    //printf(">------------------------------\n");
    
    ro.write(res);
  }
};

#endif

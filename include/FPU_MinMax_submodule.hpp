#ifndef FPU_MINMAX_SUBMODULE_HPP
#define FPU_MINMAX_SUBMODULE_HPP

#include "FPU_Utils.hpp"
#include "sysc/kernel/sc_module.h"
#include <cstdint>
#include <stdint.h>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

using fpu_utils::getNan;
using fpu_utils::isNan;
using fpu_utils::isZero;
using fpu_utils::SIGN_MASK;

SC_MODULE(FPU_MINMAX_SUBMODULE)
{

  // inputs
  sc_in<bool> enable;
  sc_in<uint32_t> r1, r2;
  sc_in<sc_bv<4>> op;

  // outputs
  sc_out<uint32_t> ro;
  sc_out<bool> zero, sign, nan;

  // IEEE 754 format paramters
  uint8_t size_exponent, size_mantissa;

  sc_event done_event;

  // Helper function to determine whether a number equals the representation of
  // NaN
  // bool nan_helper(uint32_t n) {
  // IEEE representation of NaN: sign egal, exponent all 1s, mantissa non zero
  //  uint32_t exponent_mask = ((1u << size_exponent) - 1) << size_mantissa;
  //  uint32_t mantissa_mask = (1u << size_mantissa) - 1;

  //  return ((n & exponent_mask) == exponent_mask) && (n & mantissa_mask);
  //}

  SC_HAS_PROCESS(FPU_MINMAX_SUBMODULE);

  FPU_MINMAX_SUBMODULE(sc_module_name name, uint8_t size_exponent,
                       uint8_t size_mantissa)
      : sc_module(name), size_exponent(size_exponent),
        size_mantissa(size_mantissa)
  {
    SC_METHOD(update);
    sensitive << enable << r1 << r2;
    dont_initialize();
  }

  void update()
  {
    if (!enable.read())
    {
      return;
    }

    // DEBUG PRINT
    printf("Min/Max module has been activated: ");
    bool isMax = (op.read() == "1110");

    if (isMax)
    {
      printf("Max.\n");
    }
    else
    {
      printf("Min. \n");
    }

    // read inputs
    uint32_t a_bits = r1.read();
    uint32_t b_bits = r2.read();

    // edge case: either a, b or both are NaN
    bool a_nan = isNan(a_bits, size_exponent, size_mantissa);
    bool b_nan = isNan(b_bits, size_exponent, size_mantissa);

    // set defaults for flags

    zero.write(false);
    sign.write(false);
    nan.write(false);

    // if one operand is nan return other operand
    // if both operands are nan, return nan but signal nan flag
    //
    if (a_nan && b_nan)
    {
      ro.write(getNan(size_exponent, size_mantissa));
      nan.write(true);
      done_event.notify();
      return;
    }
    else if (a_nan || b_nan)
    {
      uint32_t return_bits = (a_nan) ? b_bits : a_bits;
      if (isZero(return_bits))
      {
        zero.write(true);
      }
      done_event.notify();
      return;
    }

    uint32_t bias = (1 << (size_exponent - 1)) - 1;
    uint32_t mantissa_mask = (1 << size_mantissa) - 1;
    uint32_t exponent_mask = (1 << size_exponent) - 1;

    // is one number pos and other neg
    bool sign_a = a_bits & SIGN_MASK;
    bool sign_b = b_bits & SIGN_MASK;

    if (sign_a != sign_b)
    {
      if (sign_a)
      {
        if (isMax)
        {
          ro.write(b_bits);
        }
        else
        {
          ro.write(a_bits);
          sign.write(true);
        }
      }
      else
      {

        if (isMax)
        {
          ro.write(a_bits);
        }
        else
        {
          ro.write(b_bits);
          sign.write(true);
        }
      }
    }
    else
    {
      // next compare exponents
      // extract exponents
      uint32_t a_exponent = (a_bits >> (31 - size_exponent)) & exponent_mask;
      uint32_t b_exponent = (b_bits >> (31 - size_exponent)) & exponent_mask;

      if (a_exponent != b_exponent)
      {
        if (sign_a)
        {
          if (isMax)
          {
            ro.write((a_exponent < b_exponent) ? a_exponent : b_exponent);
          }
          else
          {
            ro.write((a_exponent < b_exponent) ? a_exponent : b_exponent);
          }
        }
        else
        {
          if (isMax)
          {
            ro.write((a_exponent > b_exponent) ? a_exponent : b_exponent);
          }
          else
          {
            ro.write((a_exponent > b_exponent) ? a_exponent : b_exponent);
          }
        }
      }
      else
      { // mantissenvergleich
        uint32_t a_mantissa = a_bits & mantissa_mask;
        uint32_t b_mantissa = b_bits & mantissa_mask;

        if (a_mantissa != b_mantissa)
        {
          if (sign_a)
          {
            if (isMax)
            {
              ro.write((a_mantissa < b_mantissa) ? a_mantissa : b_mantissa);
            }
            else
            {
              ro.write((a_mantissa > b_mantissa) ? a_mantissa : b_mantissa);
            }
          }
          else
          {
            if (isMax)
            {
              ro.write((a_mantissa > b_mantissa) ? a_mantissa : b_mantissa);
            }
            else
            {
              ro.write((a_mantissa < b_mantissa) ? a_mantissa : b_mantissa);
            }
          }
        }
        else
        { // both numbers equal
          ro.write(a_bits);
        }
      }
    }
    done_event.notify();
  }
};

#endif

#ifndef FPU_FUSEDMULTIPLYADD_SUBMODULE_HPP
#define FPU_FUSEDMULTIPLYADD_SUBMODULE_HPP

#include "FPU_Utils.hpp"
#include <cstdint>
#include <cstring>
#include <stdint.h>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

// helper functions
using fpu_utils::getNan;
using fpu_utils::getNegInf;
using fpu_utils::getPosInf;
using fpu_utils::isInf;
using fpu_utils::isNan;
using fpu_utils::isZero;

SC_MODULE(FPU_FUSEDMULTIPLYADD_SUBMODULE) {

  // inputs
  sc_in<bool> enable;
  sc_in<uint32_t> r1, r2, r3;

  // outputs
  sc_out<uint32_t> ro;
  sc_out<bool> zero, sign, overflow, underflow, inexact, nan;

  // IEEE 754 format paramters
  uint8_t size_exponent, size_mantissa, round_mode;

  sc_event done_event;

  SC_HAS_PROCESS(FPU_FUSEDMULTIPLYADD_SUBMODULE);

  FPU_FUSEDMULTIPLYADD_SUBMODULE(sc_module_name name, uint8_t size_exponent,
                                 uint8_t size_mantissa, uint8_t round_mode)
      : sc_module(name), size_exponent(size_exponent),
        size_mantissa(size_mantissa), round_mode(round_mode) {
    SC_METHOD(update);
    sensitive << enable << r1 << r2 << r3;
    dont_initialize();
  }

  void update() {
    if (!enable.read()) {
      return;
    }

    zero.write(false);
    sign.write(false);
    overflow.write(false);
    underflow.write(false);
    inexact.write(false);
    nan.write(false);

    printf("FMA has been activated\n");

    // reading inputs
    uint32_t a_bits = r1.read();
    uint32_t b_bits = r2.read();
    uint32_t c_bits = r3.read();

    // constants
    uint32_t bias = (1 << (size_exponent - 1)) - 1;
    uint64_t mantissa_mask = (1ULL << size_mantissa) - 1;
    uint32_t exponent_mask = (1 << size_exponent) - 1;

    // flags for special cases
    bool bcZero = false;
    bool bcInf = false;

    // Multiplication Special Cases
    // inf * 0 = nan
    if ((isInf(c_bits, size_exponent, size_mantissa) && isZero(b_bits)) ||
        (isInf(b_bits, size_exponent, size_mantissa) && isZero(c_bits))) {
      printf("Special case INF * 0 = NAN in FMA submodule.\n");
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // x*nan = nan
    if (isNan(c_bits, size_exponent, size_mantissa) && !isZero(b_bits) ||
        isNan(b_bits, size_exponent, size_mantissa) && !isZero(c_bits)) {
      printf("Special case NAN * x = NAN, where x != 0, in FMA submodule.\n");
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // create variables for partial result
    uint8_t bc_sign = 0;
    uint32_t bc_exponent = 0;
    uint64_t bc_mantissa = 0;
    uint64_t bc_mantissa_normalized = 0;

    // 0*x = 0
    // inf * x = inf
    if ((isZero(c_bits) || isZero(b_bits)) ||
        (isInf(c_bits, size_exponent, size_mantissa) ||
         isInf(b_bits, size_exponent, size_mantissa))) {
      bc_sign = ((c_bits >> 31) & 1) ^ ((b_bits >> 31) & 1);
      if (isInf(c_bits, size_exponent, size_mantissa) ||
          isInf(b_bits, size_exponent, size_mantissa)) {
        printf("Special case Inf * x = Inf, where x != 0, in FMA submodule.\n");
        bc_exponent = exponent_mask;
        bc_mantissa = 0;
        bcInf = true;
      } else {
        printf("Special case 0 * x = 0\n");
        bcZero = true;
      }
    } else {
      // extract components
      uint32_t c_sign = (c_bits >> 31) & 1;
      uint32_t b_sign = (b_bits >> 31) & 1;
      uint32_t c_exponent = (c_bits >> (31-size_exponent)) & exponent_mask;
      uint32_t b_exponent = (b_bits >> (31-size_exponent)) & exponent_mask;
      uint64_t c_mantissa = c_bits & mantissa_mask;
      uint64_t b_mantissa = b_bits & mantissa_mask;

      // add leading 1 to mantissa
      uint64_t c_mantissa_explicit = (1ULL << size_mantissa) | c_mantissa;
      uint64_t b_mantissa_explicit = (1ULL << size_mantissa) | b_mantissa;

      printf("Starting the Multiplication of b and c\n");

      printf("Reading The Inputs b and c\n");
      printf("b:\n");
      printf("sign as dec: %u\n", b_sign);
      printf("expo as dec: %u\n", b_exponent);
      printf("mant as dec: %lu\n", b_mantissa);
      printf("mant with leading 1 as dec: %lu\n", b_mantissa_explicit);

      printf("\n");

      printf("c:\n");
      // THIS IS JUST FOR TESTING
      printf("sign as dec: %u\n", c_sign);
      printf("expo as dec: %u\n", c_exponent);
      printf("mant as dec: %lu\n", c_mantissa);
      printf("mant with leading 1 as dec: %lu\n", c_mantissa_explicit);

      printf("\n");

      printf("Calculating the Result: \n");

      // determine sign
      bc_sign = c_sign ^ b_sign;

      // determine exponent
      bc_exponent = c_exponent + b_exponent - bias;
      printf("Biased result exponent is %d.\n", bc_exponent);

      // checker to see if exponent overflows
      int64_t bc_exponent_checker =
          (uint64_t)c_exponent + (uint64_t)b_exponent - bias;

      // check for overflow
      if (bc_exponent_checker >= (int64_t)exponent_mask) {
        overflow.write(true);
        inexact.write(true);
        printf("overflow while adding exponents\n");
        if (bc_sign) {
          bc_exponent = exponent_mask;
          bc_mantissa = 0;
        } else {
          bc_exponent = exponent_mask;
          bc_mantissa = 0;
        }
      } else if (bc_exponent_checker <= 0) {
        printf("Exponent not within normalized range\n");
        underflow.write(true);
        inexact.write(true);
        bc_exponent = 0;
        bc_mantissa = 0;
        bcZero = true;
      } else {

        // calculate mantissa
        bc_mantissa = c_mantissa_explicit * b_mantissa_explicit;
        printf("Raw result mantissa after calculation is 0x%08lX.\n",
               bc_mantissa);

        printf("Looking at the Leading bits of the multiplied mantissas\n");
        if ((bc_mantissa >> (size_mantissa * 2)) == 1) {
          printf("->case 01: The mantissa has a leading 1 and must not be "
                 "shifted\n");
        } else if ((bc_mantissa >> (size_mantissa * 2)) == 2) {
          printf("->case 10: The mantissa has to be shifted to the right by "
                 "one as it has a leading 10\n");
          if (bc_mantissa << (63) != 0) {
            printf("A bit was lost when shifting the mantissa");
            inexact.write(true);
          }
          bc_mantissa >>= 1;
          bc_exponent++;
        } else if ((bc_mantissa >> (size_mantissa * 2)) == 3) {
          printf("->case 11: The mantissa has to be shifted to the right by "
                 "one as it has a leading 11\n");
          if (bc_mantissa << (63) != 0) {
            printf("A bit was lost when shifting the mantissa");
            inexact.write(true);
          }
          bc_mantissa >>= 1;
          bc_exponent++;
        } else {
          printf("->case 00: The mantissa has to be shifted to the left until "
                 "it has a leading 1\n");
          while ((bc_mantissa >> (size_mantissa * 2)) == 0) {
            bc_mantissa <<= 1;
            bc_exponent--;
          }
        }

        // remove the leading 1
        bc_mantissa_normalized = (bc_mantissa << (64 - 2 * size_mantissa)) >>
                                 (64 - 2 * size_mantissa);
      }
    } // jump here when b or c is zero

    printf("\n");

    printf("b*c:\n");
    printf("sign as dec: %u\n", bc_sign);
    printf("expo as dec: %u\n", bc_exponent);
    printf("mant as dec: %lu\n", bc_mantissa_normalized);

    printf("\n");
    printf("Starting the Addition of a and bc");
    printf("\n");

    // a_sign
    bool a_sign = (a_bits >> 31) & 0x1;

    // a_exponent
    uint32_t a_exponent = (a_bits << 1);
    a_exponent >>= (size_mantissa + 1);

	a_exponent = (a_bits >> (31-size_exponent)) & exponent_mask;

    // a_mantissa
    uint32_t a_mantissa = a_bits & mantissa_mask;
    // a_mantissa with leading 1
    uint64_t a_mantissa_explicit = 0;
    if (a_exponent != 0) {
      a_mantissa_explicit =
          (1ULL << (64 - (size_exponent + 1))) | ((uint64_t)a_mantissa << 32);
    }

    // bc_mantissa with leading 1
    uint64_t bc_mantissa_explicit = 0;

    if (!bcZero && !bcInf) {
      bc_mantissa_explicit = (1ULL << (64 - (size_exponent + 1))) |
                             (bc_mantissa_normalized << (size_exponent + 1));
    }

    printf("a:\n");
    printf("sign as dec: %u\n", a_sign);
    printf("expo as dec: %u\n", a_exponent);
    printf("mant as dec: %u\n", a_mantissa);
    printf("mant with leading 1 as dec: %lu\n", a_mantissa_explicit);

    printf("\n");

    // bc + nan = nan
    if (isNan(a_bits, size_exponent, size_mantissa)) {
      printf("Special case NAN + x = NAN in FMA submodule\n");
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    bool bcIsPosInf =
        (bc_sign == 0 && bc_exponent == exponent_mask && bc_mantissa == 0);
    bool bcIsNegInf =
        (bc_sign == 1 && bc_exponent == exponent_mask && bc_mantissa == 0);

    if ((bcIsPosInf && isNegInf(a_bits, size_exponent, size_mantissa)) ||
        (bcIsNegInf && isPosInf(a_bits, size_exponent, size_mantissa))) {
      printf("Special case INF + -INF in AddSub submodule\n");
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    } else if (bcIsPosInf || isPosInf(a_bits, size_exponent, size_mantissa)) {
      printf("Special case INF + x = INF, where x != -INF, in FMA "
             "submodule.\n");
      ro.write(getPosInf(size_exponent, size_mantissa));
      done_event.notify();
      return;
    } else if (bcIsNegInf || isNegInf(a_bits, size_exponent, size_mantissa)) {
      printf("Special case -INF + x = -INF, where x != INF, in FMA "
             "submodule.\n");
      ro.write(getNegInf(size_exponent, size_mantissa));
      sign.write(true);
      done_event.notify();
      return;
    }

    printf("Calculating the Result: \n");

    bool ro_sign;
    uint32_t ro_exponent;
    uint64_t ro_mantissa;

    // flag to see if bits are lost
    bool sticky = false;

    if (isZero(a_bits) && bc_mantissa_explicit == 0) {
      ro_sign = bc_sign;
      ro_exponent = bc_exponent;
      ro_mantissa = bc_mantissa;
    } else {

      // align exponents -> The first rounding errors can happen here
      if (a_exponent < bc_exponent) {
        printf("Shifting explicit mantissa a right by %u.\n",
               (bc_exponent - a_exponent));
        if (a_mantissa_explicit << (64 - (bc_exponent - a_exponent)) != 0) {
          printf("Unequal exponents lead to loss in mantissa precision through "
                 "shift.\n");
          inexact.write(true);
          sticky = true;
        }
        a_mantissa_explicit >>= (bc_exponent - a_exponent);
        a_exponent = bc_exponent;
        ro_exponent = a_exponent;
      } else if (bc_exponent < a_exponent) {
        printf("Shifting explicit mantissa bc right by %u.\n",
               (a_exponent - bc_exponent));
        if (bc_mantissa_explicit << (64 - (a_exponent - bc_exponent)) != 0) {
          printf("Unequal exponents lead to loss in mantissa precision through "
                 "shift.\n");
          inexact.write(true);
          sticky = true;
        }
        bc_mantissa_explicit >>= (a_exponent - bc_exponent);
        bc_exponent = a_exponent;
        ro_exponent = a_exponent;
      }

      printf("A after making exponents equal %lu\n", a_mantissa_explicit);

      // add mantissa a and bc
      if (a_sign == bc_sign) {
        ro_mantissa = a_mantissa_explicit + bc_mantissa_explicit;
        ro_sign = a_sign;
      } else {
        if (a_mantissa > bc_mantissa_normalized) {
          ro_mantissa = a_mantissa_explicit - bc_mantissa_explicit;
          ro_sign = a_sign;
        } else {
          ro_mantissa = bc_mantissa_explicit - a_mantissa_explicit;
          ro_sign = bc_sign;
        }
      }

      // unnormalized result
      printf("Unnormalized res:\n");
      printf("sign as dec: %u\n", ro_sign);
      printf("expo as dec: %u\n", ro_exponent);
      printf("mant as dec: %lu\n", ro_mantissa);

      printf("\n");

      if (ro_mantissa != 0) {
        printf("Looking at the Leading bits of the added mantissas\n");
        if ((ro_mantissa >> (64 - (size_exponent + 1))) == 1) {
          printf("->case 01: The mantissa has a leading 1 and must not be "
                 "shifted\n");
        } else if ((ro_mantissa >> (64 - (size_exponent + 1))) == 2) {
          printf("->case 10: The mantissa has to be shifted to the right by "
                 "one as it has a leading 10\n");
          if (ro_mantissa << (63) != 0) {
            printf("A bit was lost when shifting the mantissa");
            inexact.write(true);
            sticky = true;
          }
          ro_mantissa >>= 1;
          ro_exponent++;
        } else if ((ro_mantissa >> (64 - (size_exponent + 1))) == 3) {
          printf("->case 11: The mantissa has to be shifted to the right by "
                 "one as it has a leading 11\n");
          if (ro_mantissa << (63) != 0) {
            printf("A bit was lost when shifting the mantissa");
            inexact.write(true);
            sticky = true;
          }
          ro_mantissa >>= 1;
          ro_exponent++;
        } else {
          printf("->case 00: The mantissa has to be shifted to the left until "
                 "it has a leading 1\n");
          while ((ro_mantissa >> (64 - (size_exponent + 1))) == 0) {
            ro_mantissa <<= 1;
            if (ro_exponent == 0) {
              printf("An underflow happened while shifting the mantissa\n");
              underflow.write(true);
              inexact.write(true);
            } else {
              ro_exponent--;
            }
          }
        }
      } else {
        ro_mantissa = 0;
        ro_exponent = 0;
        zero.write(true);
      }
    }

    // rounding
    bool round = false;
    if ((ro_mantissa & (1UL << 31))) {
      printf("Cutting the mantissas last 32 bits off: The 33rd bit is 1\n");
      inexact.write(true);
      round = true;
    }

    if ((ro_mantissa << 33) != 0) {
      printf("Cutting the mantissas last 32 bits off: The last 31 bits are not "
             "zero\n");
      inexact.write(true);
      sticky = true;
    }

    uint32_t ro_mantissa_final =
        (ro_mantissa >> 32) & ((1UL << (size_mantissa)) - 1);

    printf("Result:\n");
    printf("sign as dec: %u\n", ro_sign);
    printf("expo as dec: %u\n", ro_exponent);
    printf("mant as dec: %u\n", ro_mantissa_final);

    uint32_t ro_result =
        (ro_sign << 31) | (ro_exponent << size_mantissa) | (ro_mantissa_final);

	if (ro_mantissa_final == 0 && ro_exponent == 0 && !inexact.read()) {
      printf("Result was zero\n");
	  zero.write(true);
      ro.write(0);
      done_event.notify();
	  return;

    } else {

    bool lsb = (ro_mantissa_final & 1) != 0;
    bool increment = false;

    switch (round_mode) {
    case 0:
      // round to nearest, ties to even
      if (round) {
        if (sticky) {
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
      if (round) {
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
      if (!ro_sign && (round || sticky)) {
        printf("Rounding towards INF.\n");
        increment = true;
      }
      break;
    case 4:
      // round toward -INF
      if (ro_sign && (round || sticky)) {
        printf("Rounding towards -INF.\n");
        increment = true;
      }
      break;
    default:
      break;
    }

    if (increment) {
      ro_mantissa_final++;
      if (ro_mantissa_final > mantissa_mask) {
        printf("Normalized mantissa overflows as result of rounding.\n");
        ro_mantissa_final &= mantissa_mask;
        ro_exponent++;
      }
    }

    printf("\n");
    printf("Rounded Result:\n");
    printf("sign as dec: %u\n", ro_sign);
    printf("expo as dec: %u\n", ro_exponent);
    printf("mant as dec: %u\n", ro_mantissa_final);

    uint32_t rounded_ro_result =
        (ro_sign << 31) | ((ro_exponent & exponent_mask) << (31-size_exponent)) | (ro_mantissa_final & mantissa_mask);


    if (ro_exponent == 0 && ro_mantissa != 0) {
      underflow.write(true);
      inexact.write(true);
      ro.write(0);
    } else if (ro_exponent == exponent_mask) { // Exponent nur 1
      overflow.write(true);
      inexact.write(true);

      if (ro_sign == 0) {
        ro.write(getPosInf(size_exponent, size_mantissa));
      } else {
        ro.write(getNegInf(size_exponent, size_mantissa));
      }

    } else {
      if (ro_sign == 1) {
        sign.write(true);
      }
      ro.write(rounded_ro_result);
    }
    done_event.notify();
  }
}
};

#endif

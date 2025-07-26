/*
test cases:
//testing mul
    //base cases - in Abhängigkeit von normalisierung
        //case 01
        //case 10/11
        //case 00
   //special cases
   //flags

//testing add
    //base cases - in Abhängigkeit von normalisierung
        //case 01
        //case 10/11
        //case 00
   //special cases
   //flags

//testing in general
    //+A + (+B * +C)
    //-A + (+B * +C)
    //+A + (-B * +C)
    //-A + (-B * +C)
    //+A + (+B * -C)
    //-A + (+B * -C)
    //+A + (-B * -C)
    //-A + (-B * -C)

    //big numbers
    //small numbers

    //special cases
*/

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

    printf("\n-----------------------------------------------------------------"
           "-----------\n");
    printf("logging whats happening in the FMA");
    printf("\n-----------------------------------------------------------------"
           "-----------\n");

    uint32_t a_bits = r1.read();
    uint32_t b_bits = r2.read();
    uint32_t c_bits = r3.read();

    bool bcZero = false;
    bool bcInf = false;

    // Special cases und Signale

    /*
            wann werden wir 0
            -> r3 oder r2 ist 0 und r1 ist null
            -> r3 * r2 = -r1

            --- Exponentenabhängig ---
            underflow:
            der kleinste Exponent ist 1 -> wenn der Exponent kleiner wird
       handelt es sich um einen underflow overflow: der größte Exponent ist nur
       1 und dann eine 0 -> wenn der Exponent größer wird handelt es sich um
       einen overflow

            --- Mantissenabhängig ---
            inexact:
            tritt auf wenn
            Ergebnis einer Mantissenberechnung hat mehr Bits als dafür vorhanden
       sind

    */

    // handle special multiplication cases:
    // 1) INF * 0 = NAN
    // 2) x * 0 = 0
    // 3) x * NAN = NAN

    // any infinity multiplied by zero is nan
    // if ((isInf(a_bits, size_exponent, size_mantissa) && isZero(b_bits)) ||
    //    (isInf(b_bits, size_exponent, size_mantissa) && isZero(a_bits))) {
    //  nan.write(true);
    //  ro.write(getNan());
    //   return;
    //}

    // any multiplication with 0 is 0
    // if (isZero(a_bits) || isZero(b_bits)) {
    // zero.write(true); -> result may not be zero if r1 is not zero
    //  ro.write(0);
    //  return;
    //}

    // any multiplication with nan is nan
    // if (isNan(a_bits, size_exponent, size_mantissa) ||
    //    isNan(b_bits, size_exponent, size_mantissa)) {
    //  nan.write(true);
    //  ro.write(getNan());
    //  return;
    //}

    // constants
    uint32_t bias = (1 << (size_exponent - 1)) - 1;
    uint64_t mantissa_mask = (1ULL << size_mantissa) - 1;
    uint32_t exponent_mask = (1 << size_exponent) - 1;

    // Multiplikation Special Cases
    // inf * 0 = nan
    //  any infinity multiplied by zero is nan
    if ((isInf(c_bits, size_exponent, size_mantissa) && isZero(b_bits)) ||
        (isInf(b_bits, size_exponent, size_mantissa) && isZero(c_bits))) {
      printf(">>>SPECIAL CASE: inf * 0 = nan<<<");
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    // x*nan = nan
    if (isNan(c_bits, size_exponent, size_mantissa) && !isZero(b_bits) ||
        isNan(b_bits, size_exponent, size_mantissa) && !isZero(c_bits)) {
      printf(">>>SPECIAL CASE: x * nan = nan<<<");
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    uint8_t bc_sign = 0;
    uint32_t bc_exponent = 0;
    uint64_t bc_mantissa = 0;
    uint64_t bc_mantissa_normalized = 0;
    // 0*nan = 0
    //  any multiplication with 0 is 0
    // any multiplication with inf is inf
    if ((isZero(c_bits) || isZero(b_bits)) ||
        (isInf(c_bits, size_exponent, size_mantissa) ||
         isInf(b_bits, size_exponent, size_mantissa))) {
      bc_sign = ((c_bits >> 31) & 1) ^ ((b_bits >> 31) & 1);
      if (isInf(c_bits, size_exponent, size_mantissa) ||
          isInf(b_bits, size_exponent, size_mantissa)) {
        printf(">>>SPECIAL CASE: x * inf = inf<<<");
        bc_exponent = exponent_mask;
        bc_mantissa = 0;
        bcInf = true;
      } else {
        printf(">>>SPECIAL CASE: x * 0 = 0<<<");
        bcZero = true;
      }

      // zero.write(true); -> result may not be zero if r1 is not zero
      // ro.write(0);
      // done_event.notify();
      // return;
    } else {

      // extract components
      uint32_t c_sign = (c_bits >> 31) & 1;
      uint32_t b_sign = (b_bits >> 31) & 1;
      uint32_t c_exponent = (c_bits >> size_mantissa) & exponent_mask;
      uint32_t b_exponent = (b_bits >> size_mantissa) & exponent_mask;
      uint64_t c_mantissa = c_bits & mantissa_mask;
      uint64_t b_mantissa = b_bits & mantissa_mask;

      // add leading 1 to mantissa
      uint64_t c_mantissa_explicit = (1ULL << size_mantissa) | c_mantissa;
      uint64_t b_mantissa_explicit = (1ULL << size_mantissa) | b_mantissa;

      printf("Starting the Multiplication of b and c\n");

      printf("\n");

      printf("Reading The Inputs b and c\n");
      printf("b:\n");
      // THIS IS JUST FOR TESTING
      float b_initial;
      std::memcpy(&b_initial, &b_bits, sizeof(float));
      //________________________
      printf("input float: %f\n", b_initial);
      printf("sign as dec: %u\n", b_sign);
      printf("expo as dec: %u\n", b_exponent);
      printf("mant as dec: %lu\n", b_mantissa);
      printf("mant with leading 1 as dec: %lu\n", b_mantissa_explicit);
      // THIS IS JUST FOR TESTING
      uint32_t b_read = (b_sign << 31) |
                        ((b_exponent & exponent_mask) << size_mantissa) |
                        (b_mantissa_explicit & mantissa_mask);
      float b_read_float;
      std::memcpy(&b_read_float, &b_read, sizeof(float));
      //________________________
      printf("read float: %f\n", b_read_float);

      printf("\n");

      printf("c:\n");
      // THIS IS JUST FOR TESTING
      float c_initial;
      std::memcpy(&c_initial, &c_bits, sizeof(float));
      //________________________
      printf("input float: %f\n", c_initial);
      printf("sign as dec: %u\n", c_sign);
      printf("expo as dec: %u\n", c_exponent);
      printf("mant as dec: %lu\n", c_mantissa);
      printf("mant with leading 1 as dec: %lu\n", c_mantissa_explicit);
      // THIS IS JUST FOR TESTING
      uint32_t c_read = (c_sign << 31) |
                        ((c_exponent & exponent_mask) << size_mantissa) |
                        (c_mantissa_explicit & mantissa_mask);
      float c_read_float;
      std::memcpy(&c_read_float, &c_read, sizeof(float));
      //________________________
      printf("read float: %f\n", c_read_float);

      printf("\n");

      printf("Calculating the Result: \n");

      printf("\n");

      // determine sign
      bc_sign = c_sign ^ b_sign;

      bc_exponent = c_exponent + b_exponent -
                    bias; // TODO: Hier kann Overflow/ Underflow entstehen
      int64_t bc_exponent_checker =
          (uint64_t)c_exponent + (uint64_t)b_exponent - bias;
      printf("%ld", bc_exponent_checker);

      // check for overflow
      if (bc_exponent_checker >= (int64_t)exponent_mask) {
        overflow.write(true);
        inexact.write(true);
        printf("\n\n-----------------------------------------------------------"
               "---------------------------------l286\n\n");
        printf("checker OVERFLOW");
        if (bc_sign) {
          bc_exponent = exponent_mask;
          bc_mantissa = 0;
        } else {
          bc_exponent = exponent_mask;
          bc_mantissa = 0;
        }
      } else if (bc_exponent_checker <= 0) {
        printf("Exponent not within normalized range.\n");
        underflow.write(true);
        printf("\n\n-----------------------------------------------------------"
               "---------------------------------l299\n\n");
        inexact.write(true);
        bc_exponent = 0;
        bc_mantissa = 0;
        bcZero = true;
      } else {

        // calculate mantissa
        bc_mantissa = c_mantissa_explicit *
                      b_mantissa_explicit; // hier passieren keine
                                           // Rundungsfehler, da bc_mantissa 64
                                           // bits hat - max 62 davon benutzt

        // calculate mantissa
        // uint64_t bc_mantissa = c_mantissa_explicit * b_mantissa_explicit;

        // normalize mantissa
        /*
          we have 2 mantissas with size size mantissa (23)
          we add the leading 1 to them -> size 24
          -> the result has 48 bits (the first two are the lead)
          we get them with bc:mantissa >> size mantissa * 2
          -> 4 cases:
          00: we want to shift the mantissa to the left until we have 01
          01: we are done
          10: we want to shift the mantissa to the right by 1
          11: we want to shift the mantissa to the right by 1
        */

        printf("Looking at the Leading bits\n");
        if ((bc_mantissa >> (size_mantissa * 2)) == 1) {
          printf("->case 01\n"); // hier geht erst recht nichts verloren da
                                 // nichts passiert
        } else if ((bc_mantissa >> (size_mantissa * 2)) == 2) {
          printf("->case 10\n");
          if (bc_mantissa << (63) != 0) {
            printf("\n\n-------------------------------------------------------"
                   "-------------------------------------l334\n\n");
            inexact.write(true);
          }
          bc_mantissa >>= 1;
          bc_exponent++;
        } else if ((bc_mantissa >> (size_mantissa * 2)) == 3) {
          printf("->case 11\n");
          if (bc_mantissa << (63) != 0) {
            printf("\n\n-------------------------------------------------------"
                   "-------------------------------------l342\n\n");
            inexact.write(true);
          }
          bc_mantissa >>= 1;
          bc_exponent++;
        } else {
          printf("->case 00\n");
          while ((bc_mantissa >> (size_mantissa * 2)) == 0) {
            bc_mantissa <<= 1; // hier gehen keine bits verloren
            bc_exponent--;
          }
        }
        printf("\n");

        bc_mantissa_normalized =
            (bc_mantissa << (64 - 2 * size_mantissa)) >>
            (64 - 2 * size_mantissa); // hier gehen keine bits verloren
        //      bc_mantissa_normalized = (bc_mantissa >> size_mantissa) &
        //      mantissa_mask;	//das hier später nicht mehr verwenden: hier
        //      gehen viele bits verloren
      }
    } // hier machen wir weiter wenn b oder c = 0

    printf("b*c:\n");
    printf("sign as dec: %u\n", bc_sign);
    printf("expo as dec: %u\n", bc_exponent);
    printf("mant with leading 1 as dec: %lu\n", bc_mantissa);
    printf("mant normalized as dec: %lu\n", bc_mantissa_normalized);

    uint32_t bc_result =
        (bc_sign << 31) | ((bc_exponent & exponent_mask) << size_mantissa) |
        ((bc_mantissa_normalized >> size_mantissa) & mantissa_mask);

    float bc_result_float;
    std::memcpy(&bc_result_float, &bc_result, sizeof(float));

    printf("Result as float: %f\n", bc_result_float);

    // TODO 2 Add

    printf("\n");
    printf("Starting the Addition of a and bc");
    printf("\n");
    printf("\n");

    // bc_sign
    // bc_exponent
    // bc_mantissa
    bool a_sign = (a_bits >> 31) & 0x1;

    uint32_t a_exponent = (a_bits << 1);
    a_exponent >>= (size_mantissa + 1);

    uint32_t a_mantissa = (a_bits << (size_exponent + 1));
    a_mantissa >>= (size_exponent + 1);

    uint64_t a_mantissa_explicit = 0;
    if (a_exponent != 0) {
      a_mantissa_explicit =
          (1ULL << (64 - (size_exponent + 1))) | ((uint64_t)a_mantissa << 32);
    }

    uint64_t bc_mantissa_explicit = 0;

    if (!bcZero && !bcInf) {
      bc_mantissa_explicit = // TODO check this part
          (1ULL << (64 - (size_exponent + 1))) |
          (bc_mantissa_normalized
           << (size_exponent +
               1)); // hier gehen keine bits verloren: max 63 + 1 bits = 64
    }

    printf("\n%lu\n", bc_mantissa_explicit);

    printf("Reading The Input a\n");
    printf("a:\n");
    // THIS IS JUST FOR TESTING
    float a_initial;
    std::memcpy(&a_initial, &a_bits, sizeof(float));
    //________________________
    printf("input float: %f\n", a_initial);
    printf("sign as dec: %u\n", a_sign);
    printf("expo as dec: %u\n", a_exponent);
    printf("mant as dec: %u\n", a_mantissa);
    printf("mant with leading 1 as dec: %lu\n", a_mantissa_explicit);
    // THIS IS JUST FOR TESTING
    uint32_t a_read = (a_sign << 31) |
                      ((a_exponent & exponent_mask) << size_mantissa) |
                      (a_mantissa);
    float a_read_float;
    std::memcpy(&a_read_float, &a_read, sizeof(float));
    //________________________
    printf("read float: %f\n", a_read_float);

    // Special cases
    // inf + inf = inf
    // inf - inf = nan
    // x + nan = nan
    // inf * x = inf

    /*
    if ((isInf(c_bits, size_exponent, size_mantissa) && isZero(b_bits)) ||
    (isInf(b_bits, size_exponent, size_mantissa) && isZero(c_bits))) {
  nan.write(true);
  ro.write(getNan());
  return;
}

// x*nan = nan
if (isNan(c_bits, size_exponent, size_mantissa) ||
    isNan(b_bits, size_exponent, size_mantissa)) {
  nan.write(true);
  ro.write(getNan());
  return;
}
    */

    // was kann alles passieren
    // wir bekommen von oben +-0 oder +-inf
    // a ist +-inf, +-nan

    // bc + nan = nan
    if (isNan(a_bits, size_exponent, size_mantissa)) {
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    }

    if ((isPosInf(bc_result, size_exponent, size_mantissa) &&
         isNegInf(a_bits, size_exponent, size_mantissa)) ||
        (isNegInf(bc_result, size_exponent, size_mantissa) &&
         isPosInf(a_bits, size_exponent, size_mantissa))) {
      nan.write(true);
      ro.write(getNan(size_exponent, size_mantissa));
      done_event.notify();
      return;
    } else if (isPosInf(bc_result, size_exponent, size_mantissa) ||
               isPosInf(a_bits, size_exponent, size_mantissa)) {
      ro.write(getPosInf(size_exponent, size_mantissa));
      done_event.notify();
      return;
    } else if (isNegInf(bc_result, size_exponent, size_mantissa) ||
               isNegInf(a_bits, size_exponent, size_mantissa)) {
      ro.write(getNegInf(size_exponent, size_mantissa));
      sign.write(true);
      done_event.notify();
      return;
    }

    bool ro_sign;
    uint32_t ro_exponent;
    uint64_t ro_mantissa;

    bool sticky = false;

    if (isZero(a_bits) && bc_mantissa_explicit == 0) {
      ro_sign = bc_sign;
      ro_exponent = bc_exponent;
      ro_mantissa = bc_mantissa;
    } else {

      printf("\nAlso we have to add the leading 1 to the mantissa from bc\n");
      printf("mantissa bc part time: %lu\n", bc_mantissa_normalized);
      printf("mantissa bc with leading 1: %lu\n", bc_mantissa_explicit);

      printf("\n");
      printf("Calculating the Result:\n");

      // TODO 2.1 make Exponents equal

      if (a_exponent <
          bc_exponent) { // HIER KÖNNEN DIE ERSTEN RUNDUNGSFEHLER AUFTRETEN!!!
        if (a_mantissa_explicit << (64 - (bc_exponent - a_exponent)) !=
            0) { // INEXACT??
          inexact.write(true);
          sticky = true;
        }
        a_mantissa_explicit >>= (bc_exponent - a_exponent);
        a_exponent = bc_exponent;
        ro_exponent = a_exponent;
      } else if (bc_exponent < a_exponent) {
        if (bc_mantissa_explicit << (64 - (a_exponent - bc_exponent)) !=
            0) { // INEXACT??
          inexact.write(true);
          sticky = true;
        }
        bc_mantissa_explicit >>= (a_exponent - bc_exponent);
        bc_exponent = a_exponent;
        ro_exponent = a_exponent;
      }

      printf("\nA after making exponents equal %lu\n", a_mantissa_explicit);
      // TODO 2.2 add mantissa A and BC -> keine Rundungsfehler weil max 62 Bit
      // benutzt für mantissen und 62 + 62 = max 64 bit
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
      // TODO 2.3 normalize result
      // normalize 64 bit number

      printf("Unnormalized res:\n");
      printf("sign as dec: %u\n", ro_sign);
      printf("expo as dec: %u\n", ro_exponent);
      printf("mant as dec: %lu\n", ro_mantissa);

      printf("\n");

      /*
          int shiftCounter = 0;
          while (((ro_mantissa >> 63) & 1) == 0 && ro_mantissa != 0) {
            ro_mantissa <<= 1;
            shiftCounter++;
          }
          ro_mantissa <<= 1;
          ro_exponent -= shiftCounter;
        */

      // TODO Test this part: its probably causing trouble
      // normalize mantissa
      /*


        we have 2 mantissas with size size mantissa * 2 (46) -> in the last 46
        bits we add the leading 1 to them -> size 47
        -> the result has 49 bits (the first two are the lead)
        we get them with bc:mantissa >> (size mantissa * 2) + 1
        -> 4 cases:
        00: we want to shift the mantissa to the left until we have 01
        01: we are done
        10: we want to shift the mantissa to the right by 1
        11: we want to shift the mantissa to the right by 1

      */

      printf("We are normalizing the Mantissa\n");

      if (ro_mantissa != 0) {
        printf("Looking at the Leading bits\n");
        if ((ro_mantissa >> (64 - (size_exponent + 1))) == 1) {
          printf("->case 01\n");
        } else if ((ro_mantissa >> (64 - (size_exponent + 1))) == 2) {
          printf("->case 10\n");
          if (ro_mantissa << (63) != 0) {
            inexact.write(true);
            sticky = true;
          }
          ro_mantissa >>= 1;
          ro_exponent++;
        } else if ((ro_mantissa >> (64 - (size_exponent + 1))) == 3) {
          printf("->case 11\n");
          if (ro_mantissa << (63) != 0) {
            inexact.write(true);
            sticky = true;
          }
          ro_mantissa >>= 1;
          ro_exponent++;
        } else {
          printf("->case 00\n");
          while ((ro_mantissa >> (64 - (size_exponent + 1))) == 0) {
            ro_mantissa <<= 1;
            if (ro_exponent == 0) {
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

      printf("Normalized Mantissa %lu\n", ro_mantissa);
      printf("\n");
      //    uint64_t ro_mantissa_normalized = (ro_mantissa >> 32) &
      //    mantissa_mask
      //        (ro_mantissa >> size_mantissa) & mantissa_mask;

      //    if ((ro_mantissa >> (size_mantissa*2)) == 0){
      //      printf("Error causing part\n\n");
      //      ro_exponent++;
      //    }
    }


    bool round = false;
    if ((ro_mantissa & (1UL << 31))) {
      inexact.write(true);
      round = true;
    }

    if ((ro_mantissa << 33) != 0) {
      inexact.write(true);
      sticky = true;
    }

    uint32_t ro_mantissa_final =
        (ro_mantissa >> 32) & ((1UL << (size_mantissa)) - 1);
    // bool lastBit = (ro_mantissa << 32) >> 63;

    printf("Result:\n");
    printf("sign as dec: %u\n", ro_sign);
    printf("expo as dec: %u\n", ro_exponent);
    printf("mant as dec: %u\n", ro_mantissa_final);

    uint32_t ro_result =
        (ro_sign << 31) | (ro_exponent << size_mantissa) | (ro_mantissa_final);

    float ro_result_float;
    std::memcpy(&ro_result_float, &ro_result, sizeof(float));

    printf("Result as float: %f\n", ro_result_float);

    // TODO 3 round based on round mode and return
    /*
    if (round_mode == 0 && lastBit) { // round to nearest, ties to even
      bool beforeLastBit = (ro_mantissa_final << (size_mantissa - 2)) >> 31;
      if (beforeLastBit) {
        ro_mantissa_final++;
      } else {
        ro_mantissa_final--;
      }
    } else if (round_mode == 1 &&
               lastBit) { // round to nearest, ties away from zero
      ro_mantissa_final++;
    } else if (round_mode == 2) {            // round toward zero
                                             // do nothing
    } else if (round_mode == 3 && lastBit) { // round toward +inf
      if (ro_sign == 0) {                    // pos
        ro_mantissa_final++;
      } else { // neg
               // do nothing
      }
    } else if (round_mode == 4 && lastBit) { // round toward -inf
      if (ro_sign == 0) {                    // pos
                                             // do nothing
      } else {                               // neg
        ro_mantissa_final += 1;
      }
    }
    */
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
        (ro_sign << 31) | (ro_exponent << size_mantissa) | (ro_mantissa_final);

    float rounded_ro_result_float;
    std::memcpy(&rounded_ro_result_float, &rounded_ro_result, sizeof(float));

    printf("Result as float: %f\n", rounded_ro_result_float);

    printf("\n-----------------------------------------------------------------"
           "-----------\n");
    printf("FMA finished");
    printf("\n-----------------------------------------------------------------"
           "-----------\n");

    if (rounded_ro_result == 0) {
      zero.write(true);
      ro.write(0);
    } else if (ro_exponent == 0 && ro_mantissa != 0) {
      underflow.write(true);
      printf("\n\n-------------------------------------------------------------"
             "-------------------------------l697\n\n");
      inexact.write(true);
      ro.write(0);
    } else if (ro_exponent == exponent_mask) { // Exponent nur 1
      overflow.write(true);
      printf("\n\n-------------------------------------------------------------"
             "-------------------------------l700\n\n");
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
};

#endif

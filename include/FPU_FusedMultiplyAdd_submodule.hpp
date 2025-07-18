#ifndef FPU_FUSEDMULTIPLYADD_SUBMODULE_HPP
#define FPU_FUSEDMULTIPLYADD_SUBMODULE_HPP

#include <stdint.h>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

SC_MODULE(FPU_FUSEDMULTIPLYADD_SUBMODULE) {

  // inputs
  sc_in<bool> enable;
  sc_in<uint32_t> r1, r2, r3;
  sc_in<sc_bv<4>> op;

  // outputs
  sc_out<uint32_t> ro;
  sc_out<bool> zero, sign, overflow, underflow, inexact, nan;

  // IEEE 754 format paramters
  uint8_t size_exponent, size_mantissa, round_mode;

  SC_HAS_PROCESS(FPU_FUSEDMULTIPLYADD_SUBMODULE);

  FPU_FUSEDMULTIPLYADD_SUBMODULE(sc_module_name name, uint8_t size_exponent,
                                 uint8_t size_mantissa, uint8_t round_mode)
      : sc_module(name), size_exponent(size_exponent),
        size_mantissa(size_mantissa), round_mode(round_mode) {
    SC_METHOD(update);
    sensitive << enable;
  }

  void update() {
    if (!enable.read()) {
      return;
    }

    printf("\n-----------------------------------------------------------------------\n");

    uint32_t a_bits = r1.read();
    uint32_t b_bits = r2.read();
    uint32_t c_bits = r3.read();

    // constants
    uint32_t bias = (1 << (size_exponent - 1)) - 1;
    uint64_t mantissa_mask = (1ULL << size_mantissa) - 1;
    uint32_t exponent_mask = (1 << size_exponent) - 1;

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

    // determine sign
    uint8_t bc_sign = c_sign ^ b_sign;

    // calculate exponent
    uint32_t bc_exponent = c_exponent + b_exponent - bias;

    // calculate mantissa
    uint64_t bc_mantissa = c_mantissa_explicit * b_mantissa_explicit;
    printf("mant c expl: %llu\n", (c_mantissa));
    printf("mant b expl: %llu\n", (b_mantissa));
    printf("before nom mant: %llu\n", (bc_mantissa));


    // normalize mantissa and adjust exponent

/*
    if (bc_mantissa & (1ULL << (2 * size_mantissa))) {
      bc_mantissa >>= 1;
      bc_exponent++;
    }
*/
    // extract normalized mantissa
    uint64_t bc_mantissa_normalized =
        (bc_mantissa >> size_mantissa) & mantissa_mask;
    /*
        uint32_t a_bits = r1.read();
        uint32_t b_bits = r2.read();
        uint32_t c_bits = r3.read();

        // TODO: FMA calc

        bool b_sign = (b_bits >> 31) & 0x1;
        bool c_sign = (c_bits >> 31) & 0x1;

        uint32_t b_exponent = (b_bits << 1);
        b_exponent >>= (size_mantissa + 1);

        uint32_t c_exponent = (c_bits << 1);
        c_exponent >>= (size_mantissa + 1);

        uint64_t b_mantissa = (b_bits << (size_exponent + 1));
        b_mantissa >>= (size_exponent + 1);
        b_mantissa |= (1u << size_mantissa);

        uint64_t c_mantissa = (c_bits << (size_exponent + 1));
        c_mantissa >>= (size_exponent + 1);
        c_mantissa |= (1u << size_mantissa);

        // TODO 1: Multi r2 and r3
        // TODO 1.1: vorzeichen berechnen
        bool bc_sign = b_sign ^ c_sign;
        // TODO 1.2: exponenten berechnen
        uint32_t bias = (1 << (size_exponent - 1)) - 1;
        uint32_t bc_exponent = b_exponent + c_exponent - bias;
        // TODO 1.3: mantissen berechnen
        uint64_t bc_mantissa = b_mantissa * c_mantissa;

        bc_mantissa = 0x900000ULL * 0x880000ULL;
        printf("before nom mant: 0x%llx\n", (bc_mantissa));

        // normalize mantissa and adjust exponent
        if (bc_mantissa & (1ULL << (2 * size_mantissa))) {
          bc_mantissa >>= 1;
          bc_exponent++;
        }

        bc_mantissa =
            (bc_mantissa >> size_mantissa);
    */

    /*
        int mantissa_width = 2 * size_mantissa + 1;
        int shiftCounter = 0;
        while ((bc_mantissa >> (mantissa_width) & 1) == 0 && bc_mantissa != 0) {
          bc_mantissa <<= 1;
          shiftCounter++;
        }
        bc_mantissa <<= 1;
        bc_exponent -= shiftCounter;
        if (bc_exponent >= ((1u << size_exponent) - 1)) {
          overflow.write(true);
        }
    */

    printf("Mul\n");
    printf("b:\n");
    printf("sign: %u\n", b_sign);
    printf("expo: %u\n", b_exponent);
    printf("mant: %u\n", b_mantissa_explicit);
    printf("c:\n");
    printf("sign: %u\n", c_sign);
    printf("expo: %u\n", c_exponent);
    printf("mant: %u\n", c_mantissa_explicit);

    printf("result:\n");
    printf("sign: %u\n", bc_sign);
    printf("expo: %u\n", bc_exponent);
    printf("mant: %llu\n", bc_mantissa_normalized);

    uint32_t bc_result = (bc_sign << 31) |
                         ((bc_exponent & exponent_mask) << size_mantissa) |
                         (bc_mantissa_normalized & mantissa_mask);

    float bc_result_float;
    std::memcpy(&bc_result_float, &bc_result, sizeof(float));

    printf("Result as float: %f\n", bc_result_float);

    // TODO 2 Add
    // bc_sign
    // bc_exponent
    // bc_mantissa
    bool a_sign = (a_bits >> 31) & 0x1;

    uint32_t a_exponent = (a_bits << 1);
    a_exponent >>= (size_mantissa + 1);

    uint32_t a_mantissa = (a_bits << (size_exponent + 1));
    a_mantissa >>= (size_exponent + 1);
    a_mantissa |= (1u << size_mantissa);

    // TODO 2.1 make Exponents equal
    uint32_t ro_exponent;

    if (a_exponent < bc_exponent) {
      printf("a mant before exp equals: %u\n", a_mantissa);
      a_mantissa >>= (bc_exponent - a_exponent);      //TODO: the issue is how a mantissa is read
      printf("a mant before exp equals: %u\n", a_mantissa);
      a_exponent = bc_exponent;
      ro_exponent = a_exponent;
      inexact.write(true);
    } else if (bc_exponent < a_exponent) {
      bc_mantissa_normalized >>= (a_exponent - bc_exponent);
      bc_exponent = a_exponent;
      ro_exponent = a_exponent;
      inexact.write(true);
    }
    // TODO 2.2 add mantissa A and BC
    bool ro_sign;
    uint64_t ro_mantissa;
    if (a_sign == bc_sign) {
      ro_mantissa = a_mantissa + bc_mantissa_normalized;
      printf("check\n");
      printf("%u + %u = %u\n", a_mantissa, bc_mantissa_normalized, ro_mantissa);
      ro_sign = a_sign;
    } else {
      if (a_mantissa > bc_mantissa_normalized) {
        ro_mantissa = a_mantissa - bc_mantissa_normalized;
        ro_sign = a_sign;
      } else {
        ro_mantissa = bc_mantissa_normalized - a_mantissa;
        ro_sign = bc_sign;
      }
    }
    // TODO 2.3 normalize result
    // normalize 64 bit number

printf("\n");

    printf("unnormalized res\n");
    printf("sign: %u\n", ro_sign);
    printf("expo: %u\n", ro_exponent);
    printf("mant: %u\n", ro_mantissa);

    uint32_t ro_result1 = (ro_sign << 31) |
                         (ro_exponent << size_mantissa) |
                         (ro_mantissa);

    float ro_result_float1;
    std::memcpy(&ro_result_float1, &ro_result1, sizeof(float));

    printf("Result as float: %f\n", ro_result_float1);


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

    printf("%u", ro_mantissa);
    if ((ro_mantissa >> (size_mantissa*2)) == 0){
      printf("check2");
      ro_exponent++;
    }

    uint32_t ro_mantissa_final = ro_mantissa >> 32;
    bool lastBit = (ro_mantissa << (size_mantissa - 1)) >> 63;

    printf("\n");

    printf("+ a:\n");
    printf("sign: %u\n", a_sign);
    printf("expo: %u\n", a_exponent);
    printf("mant: %u\n", a_mantissa);

    printf("result:\n");
    printf("sign: %u\n", ro_sign);
    printf("expo: %u\n", ro_exponent);
    printf("mant: %llu\n", ro_mantissa_final);

    uint32_t ro_result = (ro_sign << 31) |
                         (ro_exponent << size_mantissa) |
                         (ro_mantissa_final);

    float ro_result_float;
    std::memcpy(&ro_result_float, &ro_result, sizeof(float));

    printf("Result as float: %f\n", ro_result_float);


    // TODO 3 round based on round mode and return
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
  }
};

#endif

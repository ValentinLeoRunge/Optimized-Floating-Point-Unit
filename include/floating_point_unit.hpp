#ifndef FPU_HPP
#define FPU_HPP

#include "FPU_AddSub_submodule.hpp"
#include "FPU_FusedMultiplyAdd_submodule.hpp"
#include "FPU_MinMax_submodule.hpp"
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

SC_MODULE(FPU) {
  // inputs
  sc_in<bool> clk;
  sc_in<uint32_t> r1, r2, r3;
  sc_in<sc_bv<4>> op;

  // outputs
  sc_out<uint32_t> ro;
  sc_out<bool> zero, sign, overflow, underflow, inexact, nan;

  // IEEE 754 format paramters
  uint8_t sizeExponent, sizeMantissa, roundMode;

  // internal signals for submodule wiring
  sc_signal<uint32_t> r1_sig, r2_sig, r3_sig;
  sc_signal<sc_bv<4>> op_sig;
  sc_signal<uint32_t> addsub_ro, fma_ro, minmax_ro, muldiv_ro;

  sc_signal<bool> addsub_en, fma_en, minmax_en, muldiv_en;

  sc_signal<bool> addsub_zero, addsub_sign, addsub_overflow, addsub_underflow,
      addsub_inexact, addsub_nan;
  sc_signal<bool> fma_zero, fma_sign, fma_overflow, fma_underflow, fma_inexact,
      fma_nan;
  sc_signal<bool> minmax_zero, minmax_sign, minmax_overflow, minmax_underflow,
      minmax_inexact, minmax_nan;
  sc_signal<bool> muldiv_zero, muldiv_sign, muldiv_overflow, muldiv_underflow,
      muldiv_inexact, muldiv_nan;

  // submodules
  FPU_ADDSUB_SUBMODULE *addSub;
  FPU_FUSEDMULTIPLYADD_SUBMODULE *fusedMultiplyAdd;
  FPU_MINMAX_SUBMODULE *minMax;

  // required to have the custom constructor work
  SC_HAS_PROCESS(FPU);

  FPU(sc_module_name name, uint8_t sizeExponent, uint8_t sizeMantissa,
      uint8_t roundMode)
      : sc_module(name), sizeExponent(sizeExponent), sizeMantissa(sizeMantissa),
        roundMode(roundMode) {
    // instantiate submodules
    addSub = new FPU_ADDSUB_SUBMODULE("addSub");
    fusedMultiplyAdd = new FPU_FUSEDMULTIPLYADD_SUBMODULE(
        "fusedMultiplyAdd", sizeExponent, sizeMantissa, roundMode);

    // connect clock
    addSub->clk(clk);
    fusedMultiplyAdd->clk(clk);

    SC_THREAD(update);
    sensitive << clk.pos();
  }

  void update() {
    while (true) {
      wait();
    }
  }

  // four required methods

  // I did not protect this for case sizeExponent + sizeMantissa > 31
  uint32_t getPositiveInf() {
    // IEEE 754 +inf: sign 0, exp all 1, mant all 0
    uint32_t exponent = (1 << sizeExponent) - 1;
    uint32_t mantissa = 0;
    uint32_t sign = 0;
    return (sign << (sizeExponent + sizeMantissa)) |
           (exponent << sizeMantissa) | mantissa;
  }

  uint32_t getNegativeInf() {
    // IEEE 754 +inf: sign 1, exp all 1, mant all 0
    uint32_t exponent = (1 << sizeExponent) - 1;
    uint32_t mantissa = 0;
    uint32_t sign = 1;
    return (sign << (sizeExponent + sizeMantissa)) |
           (exponent << sizeMantissa) | mantissa;
  }

  double getMax() {
    uint32_t exponent = (1 << sizeExponent) - 2;
    uint32_t mantissa = (1 << sizeMantissa) - 1;
    uint32_t sign = 0;
    uint32_t tempRes = (sign << (sizeExponent + sizeMantissa)) |
                       (exponent << sizeMantissa) | mantissa;

    float res;
    std::memcpy(&res, &tempRes, sizeof(float));
    return static_cast<double>(res);
  }

  double getMin() {
    uint32_t exponent = 0;
    uint32_t mantissa = 1;
    uint32_t sign = 0;
    uint32_t tempRes = (sign << (sizeExponent + sizeMantissa)) |
                       (exponent << sizeMantissa) | mantissa;

    float res;
    std::memcpy(&res, &tempRes, sizeof(float));
    return static_cast<double>(res);
  }
};

#endif

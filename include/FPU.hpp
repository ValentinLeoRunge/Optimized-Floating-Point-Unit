#ifndef FPU_HPP
#define FPU_HPP

#include "FPU_AddSub_submodule.hpp"
#include "FPU_FusedMultiplyAdd_submodule.hpp"
#include "FPU_MinMax_submodule.hpp"
#include "FPU_Mul_submodule.hpp"
#include "sysc/communication/sc_signal.h"
#include "sysc/kernel/sc_module.h"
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
  sc_signal<uint32_t> r1_sig, r2_sig, r3_sig, ro_sig;
  sc_signal<sc_bv<4>> op_sig;

  sc_signal<bool> addsub_en, fma_en, mul_en, minmax_en;

  // sc_signal<bool> addsub_zero, addsub_sign, addsub_overflow,
  // addsub_underflow, addsub_inexact, addsub_nan;
  // sc_signal<bool> fma_zero, fma_sign, fma_overflow, fma_underflow,
  // fma_inexact, fma_nan;
  // sc_signal<bool> mul_zero, mul_sign, mul_overflow, mul_underflow,
  // mul_inexact, mul_nan;
  // sc_signal<bool> minmax_zero, minmax_sign, minmax_overflow,
  // minmax_underflow, minmax_inexact, minmax_nan;

  sc_signal<bool> zero_sig, sign_sig, overflow_sig, underflow_sig, inexact_sig,
      nan_sig;

  // submodules
  FPU_ADDSUB_SUBMODULE *addSub;
  FPU_FUSEDMULTIPLYADD_SUBMODULE *fusedMultiplyAdd;
  FPU_MUL_SUBMODULE *mul;
  FPU_MINMAX_SUBMODULE *minMax;

  // required to have the custom constructor work
  SC_HAS_PROCESS(FPU);

  FPU(sc_module_name name, uint8_t sizeExponent, uint8_t sizeMantissa,
      uint8_t roundMode)
      : sc_module(name), sizeExponent(sizeExponent), sizeMantissa(sizeMantissa),
        roundMode(roundMode) {

    // instantiate submodules
    addSub = new FPU_ADDSUB_SUBMODULE("addSub", sizeExponent, sizeMantissa,
                                      roundMode);
    fusedMultiplyAdd = new FPU_FUSEDMULTIPLYADD_SUBMODULE(
        "fusedMultiplyAdd", sizeExponent, sizeMantissa, roundMode);
    mul = new FPU_MUL_SUBMODULE("mul", sizeExponent, sizeMantissa, roundMode);
    minMax = new FPU_MINMAX_SUBMODULE("minMax", sizeExponent, sizeMantissa,
                                      roundMode);

    // connect submodule signals
    addSub->r1(r1_sig);
    addSub->r2(r2_sig);
    addSub->op(op_sig);
    addSub->enable(addsub_en);
    addSub->ro(ro_sig);
    addSub->zero(zero_sig);
    addSub->sign(sign_sig);
    addSub->overflow(overflow_sig);
    addSub->underflow(underflow_sig);
    addSub->inexact(inexact_sig);
    addSub->nan(nan_sig);

    fusedMultiplyAdd->r1(r1_sig);
    fusedMultiplyAdd->r2(r2_sig);
    fusedMultiplyAdd->r3(r3_sig);
    fusedMultiplyAdd->op(op_sig);
    fusedMultiplyAdd->enable(fma_en);
    fusedMultiplyAdd->ro(ro_sig);
    fusedMultiplyAdd->zero(zero_sig);
    fusedMultiplyAdd->sign(sign_sig);
    fusedMultiplyAdd->overflow(overflow_sig);
    fusedMultiplyAdd->underflow(underflow_sig);
    fusedMultiplyAdd->inexact(inexact_sig);
    fusedMultiplyAdd->nan(nan_sig);

    mul->r1(r1_sig);
    mul->r2(r2_sig);
    mul->op(op_sig);
    mul->enable(mul_en);
    mul->ro(ro_sig);
    mul->zero(zero_sig);
    mul->sign(sign_sig);
    mul->overflow(overflow_sig);
    mul->underflow(underflow_sig);
    mul->inexact(inexact_sig);
    mul->nan(nan_sig);

    minMax->r1(r1_sig);
    minMax->r2(r2_sig);
    minMax->op(op_sig);
    minMax->enable(minmax_en);
    minMax->ro(ro_sig);
    minMax->zero(zero_sig);
    minMax->sign(sign_sig);
    minMax->overflow(overflow_sig);
    minMax->underflow(underflow_sig);
    minMax->inexact(inexact_sig);
    minMax->nan(nan_sig);

    SC_METHOD(route_inputs);

    SC_METHOD(set_enables);

    SC_METHOD(route_output);

    SC_THREAD(update);
    sensitive << clk.pos();
  }

  void route_inputs() {
    r1_sig.write(r1.read());
    r2_sig.write(r2.read());
    r3_sig.write(r3.read());
    op_sig.write(op.read());
  }

  void set_enables() {
    sc_bv<4> opcode = op.read();
    // 8: add, 9: sub, 10: mul, 13: min, 14: max, 15: fma

    addsub_en.write((opcode == "1000") | (opcode == "1001"));
    mul_en.write(opcode == "1010");
    minmax_en.write((opcode == "1101") | (opcode == "1110"));
    fma_en.write(opcode == "1111");
  }

  void route_output() {
    ro.write(ro_sig.read());
    zero.write(zero_sig.read());
    sign.write(sign_sig.read());
    overflow.write(overflow_sig.read());
    underflow.write(underflow_sig.read());
    inexact.write(inexact_sig.read());
    nan.write(nan_sig.read());
  }

  void update() {
    while (true) {
      wait();
      route_inputs();
      set_enables();
      route_output();
    }
  }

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
    // IEEE 754 -inf: sign 1, exp all 1, mant all 0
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

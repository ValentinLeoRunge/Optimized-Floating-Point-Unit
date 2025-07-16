#ifndef FPU_HPP
#define FPU_HPP

#include "FPU_AddSub_submodule.hpp"
#include "FPU_FusedMultiplyAdd_submodule.hpp"
#include "FPU_MinMax_submodule.hpp"
#include "FPU_Mul_submodule.hpp"
#include "sysc/communication/sc_signal.h"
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
  sc_signal<uint32_t> addsub_ro, fma_ro, mul_ro, minmax_ro;

  sc_signal<bool> addsub_en, fma_en, mul_en, minmax_en;

  sc_signal<bool> addsub_zero, addsub_sign, addsub_overflow, addsub_underflow,
      addsub_inexact, addsub_nan;
  sc_signal<bool> fma_zero, fma_sign, fma_overflow, fma_underflow, fma_inexact,
      fma_nan;
  sc_signal<bool> mul_zero, mul_sign, mul_overflow, mul_underflow, mul_inexact,
      mul_nan;
  sc_signal<bool> minmax_zero, minmax_sign, minmax_overflow, minmax_underflow,
      minmax_inexact, minmax_nan;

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
    addSub->clk(clk);
    addSub->r1(r1_sig);
    addSub->r2(r2_sig);
    addSub->op(op_sig);
    addSub->enable(addsub_en);
    addSub->ro(addsub_ro);
    addSub->zero(addsub_zero);
    addSub->sign(addsub_sign);
    addSub->overflow(addsub_overflow);
    addSub->underflow(addsub_underflow);
    addSub->inexact(addsub_inexact);
    addSub->nan(addsub_nan);

    fusedMultiplyAdd->clk(clk);
    fusedMultiplyAdd->r1(r1_sig);
    fusedMultiplyAdd->r2(r2_sig);
    fusedMultiplyAdd->r3(r3_sig);
    fusedMultiplyAdd->op(op_sig);
    fusedMultiplyAdd->enable(fma_en);
    fusedMultiplyAdd->ro(fma_ro);
    fusedMultiplyAdd->zero(fma_zero);
    fusedMultiplyAdd->sign(fma_sign);
    fusedMultiplyAdd->overflow(fma_overflow);
    fusedMultiplyAdd->underflow(fma_underflow);
    fusedMultiplyAdd->inexact(fma_inexact);
    fusedMultiplyAdd->nan(fma_nan);

    mul->clk(clk);
    mul->r1(r1_sig);
    mul->r2(r2_sig);
    mul->op(op_sig);
    mul->enable(mul_en);
    mul->ro(mul_ro);
    mul->zero(mul_zero);
    mul->sign(mul_sign);
    mul->overflow(mul_overflow);
    mul->underflow(mul_underflow);
    mul->inexact(mul_inexact);
    mul->nan(mul_nan);

    minMax->clk(clk);
    minMax->r1(r1_sig);
    minMax->r2(r2_sig);
    minMax->op(op_sig);
    minMax->enable(minmax_en);
    minMax->ro(minmax_ro);
    minMax->zero(minmax_zero);
    minMax->sign(minmax_sign);
    minMax->overflow(minmax_overflow);
    minMax->underflow(minmax_underflow);
    minMax->inexact(minmax_inexact);
    minMax->nan(minmax_nan);

    SC_THREAD(route_inputs);

    SC_THREAD(set_enables);

    SC_THREAD(select_output);

    SC_THREAD(update);
    sensitive << clk.pos();
  }

  void route_inputs() {
    while (true) {
      wait();
      r1_sig.write(r1.read());
      r2_sig.write(r2.read());
      r3_sig.write(r3.read());
      op_sig.write(op.read());
    }
  }

  void set_enables() {
    while (true) {
      wait();
      sc_bv<4> opcode = op.read();
      // 8: add, 9: sub, 10: mul, 13: min, 14: max, 15: fma

      addsub_en.write((opcode == "1000") | (opcode == "1001"));
      mul_en.write(opcode == "1010");
      minmax_en.write((opcode == "1101") | (opcode == "1110"));
      fma_en.write(opcode == "1111");
    }
  }

  void select_output() {
    while (true) {
      wait();
      sc_bv<4> opcode = op.read();
      // 8: add, 9: sub, 10: mul, 13: min, 14: max, 15: fma

      if ((opcode == "1000") | (opcode == "1001")) {
        ro.write(addsub_ro.read());
        zero.write(addsub_zero.read());
        sign.write(addsub_sign.read());
        overflow.write(addsub_overflow.read());
        underflow.write(addsub_underflow.read());
        inexact.write(addsub_inexact.read());
        nan.write(addsub_nan.read());
      } else if (opcode == "1010") {
        ro.write(mul_ro.read());
        zero.write(mul_zero.read());
        sign.write(mul_sign.read());
        overflow.write(mul_overflow.read());
        underflow.write(mul_underflow.read());
        inexact.write(mul_inexact.read());
        nan.write(mul_inexact.read());
      } else if ((opcode == "1101") | (opcode == "1110")) {
        ro.write(minmax_ro.read());
        zero.write(minmax_zero.read());
        sign.write(minmax_sign.read());
        overflow.write(minmax_overflow.read());
        underflow.write(minmax_underflow.read());
        inexact.write(minmax_inexact.read());
        nan.write(minmax_nan.read());
      } else if (opcode == "1111") {
        ro.write(fma_ro.read());
        zero.write(fma_zero.read());
        sign.write(fma_sign.read());
        overflow.write(fma_overflow.read());
        underflow.write(fma_underflow.read());
        inexact.write(fma_inexact.read());
        nan.write(fma_nan.read());
      }
    }
  }

  void update() {
    while (true) {
      wait();
      route_inputs();
      set_enables();
      select_output();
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

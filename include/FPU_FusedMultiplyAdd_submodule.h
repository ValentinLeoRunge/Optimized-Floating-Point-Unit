#ifndef FPU_FUSEDMULTIPLYADD_SUBMODULE_H
#define FPU_FUSEDMULTIPLYADD_SUBMODULE_H

#include <stdint.h>
#include <systemc>

using namespace sc_core;

SC_MODULE(FPU_FUSEDMULTIPLYADD_SUBMODULE) {

    uint8_t size_exponent;
    uint8_t size_mantissa;
    uint8_t round_mode;

    sc_in<bool> clk;
    sc_in<sc_uint<32>> r1;
    sc_in<sc_uint<32>> r2;
    sc_in<sc_uint<32>> r3;

    sc_out<sc_uint<32>> ro;
    sc_out<bool> zero;
    sc_out<bool> sign;
    sc_out<bool> overflow;
    sc_out<bool> underflow;
    sc_out<bool> inexact;
    sc_out<bool> nan;

    FPU_FUSEDMULTIPLYADD_SUBMODULE (sc_module_name name, uint8_t size_exponent, uint8_t size_mantissa, uint8_t round_mode)
        : sc_module(name),
        size_exponent(size_exponent),
        size_mantissa(size_mantissa),
        round_mode(round_mode)
    {
        SC_THREAD(update);
        sensitive << clk.pos();
    }

    void update() {
        while (true) {
            wait();
            uint32_t a_bits = r1.read().to_uint();
            uint32_t b_bits = r2.read().to_uint();
            uint32_t c_bits = r3.read().to_uint();

            //TODO: FMA calc

            bool a_sign = (a_bits >> 31) & 0x1;
            bool b_sign = (a_bits >> 31) & 0x1;
            //TODO 1: Multi r2 and r3
                //TODO 1.1: vorzeichen berechnen
                bool ab_sign = a_sign ^ b_sign;
                //TODO 1.2: exponenten berechnen
                //TODO 1.3: mantissen berechnen

            //TODO 2 Add
        }
    }
};


#endif //FPU_FUSEDMULTIPLYADD_SUBMODULE_H

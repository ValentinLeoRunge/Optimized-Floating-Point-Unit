#ifndef FPU_MINMAX_SUBMODULE_HPP
#define FPU_MINMAX_SUBMODULE_HPP

#include <systemc>
using namespace sc_core;
using namespace sc_dt;

SC_MODULE(FPU_MINMAX_SUBMODULE)
{
    uint8_t sizeExponent, sizeMantissa, roundMode;

    sc_in<bool> clk;
    sc_in<sc_uint<32>> r1, r2, r3;

    sc_out<sc_uint<32>> ro;
    sc_out<bool> zero;
    sc_out<bool> sign;
    sc_out<bool> overflow;
    sc_out<bool> underflow;
    sc_out<bool> inexact;
    sc_out<bool> nan;


    SC_CTOR(FPU_MINMAX_SUBMODULE)
    {
        SC_THREAD(update);
        sensitive << clk.pos();
    }

    void update()
    {
        while (true)
        {
            wait();
        }
    }
};

#endif

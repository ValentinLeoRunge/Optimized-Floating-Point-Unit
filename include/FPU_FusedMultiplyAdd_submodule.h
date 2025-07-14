#ifndef FPU_FUSEDMULTIPLYADD_SUBMODULE_H
#define FPU_FUSEDMULTIPLYADD_SUBMODULE_H

#include <stdint.h>
#include <systemc>

using namespace sc_core;

SC_MODULE(FPU_FUSEDMULTIPLYADD_SUBMODULE)
{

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

    SC_HAS_PROCESS(FPU_FUSEDMULTIPLYADD_SUBMODULE);

    FPU_FUSEDMULTIPLYADD_SUBMODULE(sc_module_name name, uint8_t size_exponent, uint8_t size_mantissa, uint8_t round_mode)
        : sc_module(name),
          size_exponent(size_exponent),
          size_mantissa(size_mantissa),
          round_mode(round_mode)
    {
        SC_THREAD(update);
        sensitive << clk.pos();
    }

    void update()
    {
        while (true)
        {
            wait();
            uint32_t a_bits = r1.read().to_uint();
            uint32_t b_bits = r2.read().to_uint();
            uint32_t c_bits = r3.read().to_uint();

            // TODO: FMA calc

            bool b_sign = (b_bits >> 31) & 0x1;
            bool c_sign = (c_bits >> 31) & 0x1;

            uint32_t b_exponent = (b_bits << 1);
            b_exponent >>= (size_mantissa + 1);

            uint32_t c_exponent = (c_bits << 1);
            c_exponent >>= (size_mantissa + 1);

            uint32_t b_mantissa = (b_bits << (size_exponent + 1));
            b_mantissa >>= (size_exponent + 1);
            b_mantissa |= (1u << size_mantissa);

            uint32_t c_mantissa = (c_bits << (size_exponent + 1));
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
            // normalize mantissa
            int mantissa_width = 2 * size_mantissa + 1;
            int shiftCounter = 0;
            while ((bc_mantissa >> (mantissa_width) & 1) == 0 && bc_mantissa != 0)
            {
                bc_mantissa <<= 1;
                shiftCounter++;
            }
            bc_mantissa <<= 1;
            bc_exponent -= shiftCounter;
            if (bc_exponent >= ((1u << size_exponent) - 1))
            {
                overflow.write(true);
            }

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

            if (a_exponent < bc_exponent)
            {
                a_mantissa >>= (bc_exponent - a_exponent);
                a_exponent = bc_exponent;
                ro_exponent = a_exponent;
                inexact.write(true);
            }
            else if (bc_exponent < a_exponent)
            {
                bc_mantissa >>= (a_exponent - bc_exponent);
                bc_exponent = a_exponent;
                ro_exponent = a_exponent;
                inexact.write(true);
            }
            // TODO 2.2 add mantissa A and BC
            bool ro_sign;
            uint64_t ro_mantissa;
            if (a_sign == bc_sign)
            {
                ro_mantissa = a_mantissa + bc_mantissa;
                ro_sign = a_sign;
            }
            else
            {
                if (a_mantissa > bc_mantissa)
                {
                    ro_mantissa = a_mantissa - bc_mantissa;
                    ro_sign = a_sign;
                }
                else
                {
                    ro_mantissa = bc_mantissa - a_mantissa;
                    ro_sign = bc_sign;
                }
            }
            // TODO 2.3 normalize result
            // normalize 64 bit number

            int shiftCounter = 0;
            while (((ro_mantissa >> 63) & 1) == 0 && ro_mantissa != 0)
            {
                ro_mantissa <<= 1;
                shiftCounter++;
            }
            ro_mantissa <<= 1;
            ro_exponent -= shiftCounter;

            uint32_t ro_mantissa_final = ro_mantissa >> 32;
            bool lastBit = (ro_mantissa << 32) >> 63;

            // TODO 3 round based on round mode and return
            if (round_mode == 0 && lastBit)
            { // round to nearest, ties to even
                bool beforeLastBit = (ro_mantissa_final << 31) >> 31;
                if (beforeLastBit)
                {
                    ro_mantissa_final++;
                }
                else
                {
                    ro_mantissa_final--;
                }
            }
            else if (round_mode == 1 && lastBit)
            { // round to nearest, ties away from zero
                ro_mantissa_final++;
            }
            else if (round_mode == 2)
            { // round toward zero
                // do nothing
            }
            else if (round_mode == 3 && lastBit)
            { // round toward +inf
                if (ro_sign == 0)
                { // pos
                    ro_mantissa_final++;
                }
                else
                { // neg
                    // do nothing
                }
            }
            else if (round_mode == 4 && lastBit)
            { // round toward -inf
                if (ro_sign == 0)
                { // pos
                    // do nothing
                }
                else
                { // neg
                    ro_mantissa_final += 1;
                }
            }
        }
    }
};

#endif // FPU_FUSEDMULTIPLYADD_SUBMODULE_H

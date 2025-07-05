#ifndef SIMULATION_HPP
#define SIMULATION_HPP

#include <cstdint>

/*
struct FloatingPointNumber
{
  uint8_t size_exponent, size_mantissa;
  float value;
};
*/

struct Request
{
  uint32_t r1, r2, r3, ro;
  uint8_t op;
};

struct Result
{
  // assignment pdf has spelling mistake: "inextacts"
  uint32_t cycles, signs, overflows, underflows, inexacts, nans;
};

/*
struct FloatingPointNumber floating_point_number_to_32_bit_register(uint8_t size_exponent, uint8_t size_mantissa, float value);
*/

extern "C" struct Result run_simulation(uint32_t cylces, const char *tracefile, uint8_t sizeExponent, uint8_t sizeMantissa, uint8_t roundMode, uint32_t numRequests, struct Request *requests);

#endif
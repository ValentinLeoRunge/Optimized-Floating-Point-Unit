#include "../include/simulation.hpp"
#include "../include/floating_point_unit.hpp"
#include <systemc>

using namespace sc_core;

Result run_simulation(uint32_t cylces, const char *tracefile, uint8_t sizeExponent, uint8_t sizeMantissa, uint8_t roundMode, uint32_t numRequests, struct Request *requests) {
  Result result{};
  result.cycles = result.signs = result.overflows = result.underflows = result.inexacts = result.nans = 0;
  return result;
}

FloatingPointNumber floating_point_number_to_32_bit_register(uint8_t size_exponent, uint8_t size_mantissa, float value){
  if (size_exponent + size_mantissa + 1 != 32){
    fprintf(stderr, "Error: Sign Bit (%d) + Exponent Bits (%d) + Mantissa Bits (%d) is not equal to 32Bits.\n", 1, size_exponent, size_mantissa);
    return 1;
  }

  FloatingPointNumber result_struct;
  result_struct.size_exponent = size_exponent;
  result_struct.size_mantissa = size_mantissa;
  result_struct.value = value;

  //erstelle das result
  uint32_t result = 0;
  if (value < 0.0f){
    //Negatives Vorzeichen
    result = 1 << 31;
  }  //else Positives Vorzeichen: ist schon 0

  //füge den rest hinzu

}

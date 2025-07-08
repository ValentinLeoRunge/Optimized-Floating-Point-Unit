#include "../include/simulation.hpp"
#include "../include/floating_point_unit.hpp"
#include <systemc>

using namespace sc_core;

Result run_simulation(uint32_t cylces, const char *tracefile, uint8_t sizeExponent, uint8_t sizeMantissa, uint8_t roundMode, uint32_t numRequests, struct Request *requests) {
  // Iteratively call FPU module with request values
  // Add FPU outputs together to track nans, inexacts, etc
  // return that information in the form of a result struct

  Result result{};
  result.cycles = result.signs = result.overflows = result.underflows = result.inexacts = result.nans = 0;
  return result;
}

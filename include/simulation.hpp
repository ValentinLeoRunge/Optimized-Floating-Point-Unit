#ifndef SIMULATION_HPP
#define SIMULATION_HPP

#include <cstdint>

struct Request {
  uint32_t r1, r2, r3, ro;
  uint8_t op;
};

struct Result {
  // assignment pdf has spelling mistake: "inextacts"
  // assignment doesn't include 'zero' signals in Result, added here for
  // completeness
  uint32_t cycles, signs, overflows, underflows, inexacts, nans, zeros;
};

extern "C" struct Result run_simulation(uint32_t cycles, const char *tracefile,
                                        uint8_t sizeExponent,
                                        uint8_t sizeMantissa, uint8_t roundMode,
                                        uint32_t numRequests,
                                        struct Request *requests);

#endif

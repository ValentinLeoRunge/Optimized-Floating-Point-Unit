#include "../include/simulation.hpp"
#include "../include/FPU.hpp"
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

//  global clock speed
const sc_time CLOCK_PERIOD(1, SC_NS);

Result run_simulation(uint32_t cycles, const char *tracefile,
                      uint8_t sizeExponent, uint8_t sizeMantissa,
                      uint8_t roundMode, uint32_t numRequests,
                      struct Request *requests) {

  // Iteratively call FPU module with request values
  // Add FPU outputs together to track nans, inexacts, etc
  // return that information in the form of a result struct

  Result result{};
  result.cycles = result.signs = result.overflows = result.underflows =
      result.inexacts = result.nans = 0;

  // Set up signals
  sc_clock clk("clk", CLOCK_PERIOD);
  sc_signal<uint32_t> r1_sig, r2_sig, r3_sig;
  sc_signal<sc_bv<4>> op_sig;

  sc_signal<uint32_t> ro_sig;
  sc_signal<bool> zero_sig, sign_sig, overflow_sig, underflow_sig, inexact_sig,
      nan_sig;

  // instantiate FPU
  FPU fpu("fpu", sizeExponent, sizeMantissa, roundMode);
  fpu.clk(clk);
  fpu.r1(r1_sig);
  fpu.r2(r2_sig);
  fpu.r3(r3_sig);
  fpu.op(op_sig);

  fpu.ro(ro_sig);
  fpu.zero(zero_sig);
  fpu.sign(sign_sig);
  fpu.overflow(overflow_sig);
  fpu.underflow(underflow_sig);
  fpu.inexact(inexact_sig);
  fpu.nan(nan_sig);

  // determine amount simulation length
  uint32_t max_iterations = std::min(cycles, numRequests);

  // iteratively set input signals and read output signals
  for (uint32_t i = 0; i < max_iterations; i++) {

    // printf("Simulation is writing signals.\n");
    r1_sig.write(requests[i].r1);
    r2_sig.write(requests[i].r2);
    r3_sig.write(requests[i].r3);
    op_sig.write(requests[i].op);

    // printf("Simulation is advancing one clock cycle.\n");
    // simulate one clock cycle
    sc_start(CLOCK_PERIOD);

    result.cycles++;

    if (sign_sig.read())
      result.signs++;
    if (overflow_sig.read())
      result.overflows++;
    if (underflow_sig.read())
      result.underflows++;
    if (inexact_sig.read())
      result.inexacts++;
    if (nan_sig.read())
      result.nans++;

    requests[i].ro = ro_sig.read();

    printf("Request %d: >--------------------------------\n", i);
    printf("r1: %u, r2: %u\n", r1_sig.read(), r2_sig.read());
    printf("Result as bit pattern (uint32_t): %u\n", ro_sig.read());
    printf(">--------------------------------------------\n");
  }

  return result;
}

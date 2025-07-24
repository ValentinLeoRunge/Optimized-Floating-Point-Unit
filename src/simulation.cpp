#include "../include/simulation.hpp"
#include "../include/FPU.hpp"
#include <cstring>
#include <systemc>

using namespace sc_core;
using namespace sc_dt;

// global clock speed
const sc_time CLOCK_PERIOD(1, SC_NS);

Result run_simulation(uint32_t cycles, const char *tracefile,
                      uint8_t sizeExponent, uint8_t sizeMantissa,
                      uint8_t roundMode, uint32_t numRequests,
                      struct Request *requests)
{

  // set up result struct
  Result result{};
  result.cycles = result.signs = result.overflows = result.underflows =
      result.inexacts = result.nans = result.zeros = 0;

  // set up signals
  sc_clock clk("clk", CLOCK_PERIOD);
  sc_signal<uint32_t> r1_sig, r2_sig, r3_sig;
  sc_signal<sc_bv<4>> op_sig;

  sc_signal<uint32_t> ro_sig;
  sc_signal<bool> sign_sig, overflow_sig, underflow_sig, inexact_sig, nan_sig,
      zero_sig;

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

  // tracefile: is tracefile needed?
  sc_trace_file *tf = nullptr;

  if (tracefile != nullptr && strlen(tracefile) > 0)
  {
    tf = sc_create_vcd_trace_file(tracefile);

    sc_trace(tf, clk, "clk");
    sc_trace(tf, r1_sig, "r1");
    sc_trace(tf, r2_sig, "r2");
    sc_trace(tf, r3_sig, "r3");
    sc_trace(tf, op_sig, "op");

    sc_trace(tf, ro_sig, "ro");
    sc_trace(tf, zero_sig, "zero");
    sc_trace(tf, sign_sig, "sign");
    sc_trace(tf, overflow_sig, "overflow");
    sc_trace(tf, underflow_sig, "underflow");
    sc_trace(tf, inexact_sig, "inexact");
    sc_trace(tf, nan_sig, "NaN");
  }

  // determine amount simulation length
  uint32_t max_iterations = std::min(cycles, numRequests);

  // iteratively set input signals and read output signals
  for (uint32_t i = 0; i < max_iterations; i++)
  {

    r1_sig.write(requests[i].r1);
    r2_sig.write(requests[i].r2);
    r3_sig.write(requests[i].r3);
    op_sig.write(requests[i].op);

    // DEBUG PRINT: input signals
    printf("\n");
    printf("Simulating cycle %d\n", i);
    printf("Simulation is writing signals.\n");

    // DEBUG PRINT
    printf("Simulation is advancing one clock cycle.\n");

    // simulate one clock cycle
    sc_start(CLOCK_PERIOD);

    // update result fields
    result.cycles++;

    if (sign_sig.read())
      result.signs++;
    if (overflow_sig.read())
      result.overflows++;
    if (underflow_sig.read())
      result.underflows++;
    if (inexact_sig.read())
      result.inexacts++;
    if (zero_sig.read())
      result.zeros++;
    if (nan_sig.read())
      result.nans++;

    // set requests ro
    requests[i].ro = ro_sig.read();

    // DEBUG PRINT: inputs and outputs of FPU calculation
    float ro_result_float;
    std::memcpy(&ro_result_float, &ro_sig.read(), sizeof(float));

    printf("Request %d: >--------------------------------\n", i);
    printf("r1: 0x%08X, r2: 0x%08X, r3: 0x%08X, op: %d.\n", requests[i].r1,
           requests[i].r2, requests[i].r3, requests[i].op);
    printf("Result as bit pattern: 0x%08X\n", ro_sig.read());
    printf("Result as float: %f\n", ro_result_float);
    printf(">--------------------------------------------\n");
  }

  if (tf != nullptr)
  {
    sc_close_vcd_trace_file(tf);
  }

  return result;
}

#ifndef FPU_ADDSUB_SUBMODULE_HPP
#define FPU_ADDSUB_SUBMODULE_HPP

#include <systemc>
using namespace sc_core;

SC_MODULE(FPU_ADDSUB_SUBMODULE) {

  sc_in<bool> clk;

  SC_CTOR(FPU_ADDSUB_SUBMODULE) {
    SC_THREAD(update);
    sensitive << clk.pos();
  }

  void update() {
    while (true) {
      wait();
    }
  }
};

#endif

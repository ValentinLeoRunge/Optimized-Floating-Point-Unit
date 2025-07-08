#ifndef FLOATING_POINT_UNIT_HPP
#define FLOATING_POINT_UNIT_HPP 

#include <systemc>
#include "FPU_addSub_submodule.hpp"
using namespace sc_core;

SC_MODULE(FLOATING_POINT_UNIT) {

  sc_in<bool> clk;

  SC_CTOR(FLOATING_POINT_UNIT) {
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
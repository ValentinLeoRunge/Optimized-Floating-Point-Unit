# ---------------------------------------
# CONFIGURATION BEGIN, structure copied from IO counter exercise
# ---------------------------------------

# main c entry file
MAIN := src/main.c

# C++ course files
CPPSRCS := src/simulation.cpp

# Header files
HEADERS := include/simulation.hpp include/FPU.hpp include/FPU_FusedMultiplyAdd_submodule.hpp include/FPU_AddSub_submodule.hpp include/FPU_MinMax_submodule.hpp include/FPU_Mul_submodule.hpp include/FPU_Utils.hpp

# target name, given by assignment specification
TARGET := project

# Path to your systemc installation
SCPATH = $(SYSTEMC_HOME)

# Compiler and flags
CXXFLAGS := -std=c++14  -I$(SCPATH)/include -L$(SCPATH)/lib -lsystemc -lm -Wall -Wextra

# ---------------------------------------
# CONFIGURATION END
# ---------------------------------------


# Determine if clang or gcc is available
CXX := $(shell command -v g++ || command -v clang++)
ifeq ($(strip $(CXX)),)
    $(error Neither clang++ nor g++ is available. Exiting.)
endif

# Add rpath except for MacOS
UNAME_S := $(shell uname -s)

ifneq ($(UNAME_S), Darwin)
    CXXFLAGS += -Wl,-rpath=$(SCPATH)/lib
endif


# Default to release build for both app and library
all: $(TARGET)

# Release build
$(TARGET): CXXFLAGS += -O2

# recipe for building the program, not sure if $(LDFLAGS) is needed
$(TARGET): $(MAIN) $(CPPSRCS) $(HEADERS)
	$(CXX) -o $@ $(MAIN) $(CPPSRCS) $(CXXFLAGS)

# clean up
clean:
	rm -f $(TARGET)

.PHONY: all clean

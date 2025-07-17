// given includes
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

// own includes Kai
#include "../include/simulation.hpp"
#include <getopt.h>
#include <stdint.h>
#include <systemc.h>

// own includes Takeru
#include <ctype.h>
#include <math.h>
#include <string.h>

// c++ function from simulation.cpp
extern struct Result run_simulation(uint32_t cylces, const char *tracefile,
                                    uint8_t sizeExponent, uint8_t sizeMantissa,
                                    uint8_t roundMode, uint32_t numRequests,
                                    struct Request *requests);

const char *usage_msg =
    "Usage: %s [options] <file>      Execute Floating-Point Calculations\n"
    "    or %s -h                    Show help message and exit\n";

const char *help_msg =
    "Positional arguments:\n"
    "    <file>                      Path to the input file"
    "Module Configuration Options:\n"
    "    --size-exponent             Number of bits for exponent    (standard "
    "= 8)\n"
    "    --size-mantissa             Number of bits for mantissa    (standard "
    "= 23)\n"
    "    --round-mode                Desired rounding mode          (standard "
    "= 0)\n"
    "                                0 = Round to nearest, ties to even\n"
    "                                1 = Round to nearest, ties away from "
    "zero\n"
    "                                2 = Round toward zero\n"
    "                                3 = Round toward +INF\n"
    "                                4 = Round toward -INF\n"
    "Workflow Options:\n"
    "    --cycles                    Number of cycles to simulate   (standard "
    "= 1000)\n"
    "    --tf                        Path to create a trace file    (standard "
    "-> create none)\n"
    "    --h                         Show help message and exit\n";

void print_usage(const char *progname) {
  fprintf(stderr, usage_msg, progname, progname, progname);
}

void print_help(const char *progname) {
  printf(usage_msg, progname, progname, progname);
  printf("\n%s", help_msg);
}

int convert_uint8_t(char *c, uint8_t *i) {
  errno = 0;
  char *endptr;

  *i = strtoul(c, &endptr, 10);

  if (endptr == c || *endptr != '\0') {
    fprintf(stderr, "Invalid number: %s could not be converted to uint8_t\n",
            c);
    return 1;
  } else if (errno == ERANGE) {
    fprintf(stderr, "Invalid number: %s over- or underflows long\n", c);
    return 1;
  }
  return 0;
}

int convert_uint32_t(char *c, uint32_t *i) {
  errno = 0;
  char *endptr;

  *i = strtoul(c, &endptr, 10);

  if (endptr == c || *endptr != '\0') {
    fprintf(stderr, "Invalid number: %s could not be converted to uint32_t\n",
            c);
    return 1;
  } else if (errno == ERANGE) {
    fprintf(stderr, "Invalid number: %s over- or underflows long\n", c);
    return 1;
  }
  return 0;
}

// Helper function to convert integers to 32 bit numbers in IEEE 754 standard.
uint32_t integer_to_32_bit_register(uint8_t size_exponent,
                                    uint8_t size_mantissa, int32_t value) {
  // Validate total bit count
  if (size_exponent + size_mantissa + 1 != 32) {
    fprintf(stderr,
            "Error: Sign Bit (%d) + Exponent Bits (%d) + Mantissa Bits (%d) is "
            "not equal to 32Bits.\n",
            1, size_exponent, size_mantissa);
    exit(EXIT_FAILURE);
  }

  uint32_t result = 0;

  // Set sign bit only if number is negative
  if (value < 0) {
    result = 1 << 31;
    value = -value;
  }

  // Normalize value to extract exponent and mantissa
  int32_t mantissa = value;
  int exponent = 31;
  while ((mantissa & 0x80000000) != 0x80000000) {
    mantissa <<= 1;
    exponent--;
  }

  int mantissa_length = exponent;

  // Align mantissa to correct position
  mantissa <<= 1;
  mantissa >>= (31 - exponent);

  // Calculate bias and apply it to exponent
  uint32_t bias = (1 << (size_exponent - 1)) - 1;
  exponent += bias;

  // Bounds check for exponent and mantissa
  int max_exponent = (1 << size_exponent) - 1;
  if (exponent > max_exponent) {
    fprintf(stderr, "Exponent does not fit in %d bits.\n", size_exponent);
    exit(EXIT_FAILURE);
  }

  int max_mantissa = (1 << size_mantissa) - 1;
  if (mantissa > max_mantissa) {
    fprintf(stderr, "Mantissa does not fit in %d bits.\n", size_mantissa);
    exit(EXIT_FAILURE);
  }

  // Shift exponent into position and add to result
  result |= (exponent << size_mantissa);

  // Shift mantissa into position and add to result
  mantissa <<= (30 - size_exponent) - mantissa_length;
  result |= mantissa;

  return result;
}

// Helper function to convert floats to 32 bit numbers in IEEE 754 standard.
uint32_t float_to_32_bit_register(uint8_t size_exponent, uint8_t size_mantissa,
                                  float value)

// TODO: This needs more flexibility for different exponent and mantissa sizes

{
  // IDEA: Float is already in IEEE754 standard but with 1 sign bit, 8 exponent
  // bits, 23 mantissa bits -> change according dot size_exponent and
  // size_mantissa
  if (size_exponent + size_mantissa + 1 != 32) {
    fprintf(stderr,
            "Error: Sign Bit (%d) + Exponent Bits (%d) + Mantissa Bits (%d) is "
            "not equal to 32Bits.\n",
            1, size_exponent, size_mantissa);
    exit(1);
  }

  uint32_t result = 0;

  // create copy of bits for value
  uint32_t bits = 0;
  memcpy(&bits, &value, sizeof(value));

  // extract the parts
  uint32_t sign_bit = (bits & 0x80000000); // get the first bit
  uint32_t exponent = (bits >> 23 & 0xFF); // get the next 8 bit
  uint32_t mantissa = (bits & 0x7FFFFF);   // get the last 23 bits

  // rebiase exponent
  // old bias = 127
  int new_bias = (1 << (size_exponent - 1)) - 1;
  uint32_t actual_exp = exponent - 127;
  exponent = actual_exp + new_bias;

  int max_exponent = (1 << size_exponent) - 1;
  if (exponent > max_exponent) {
    fprintf(stderr, "Exponent does not fit in %d bits.\n", size_exponent);
    exit(EXIT_FAILURE);
  }

  int max_mantissa = (1 << size_mantissa) - 1;
  if (mantissa > max_mantissa) {
    fprintf(stderr, "Mantissa does not fit in %d bits.\n", size_mantissa);
    exit(EXIT_FAILURE);
  }

  result |= sign_bit;
  // Shift exponent into position and add to result
  result |= (exponent << size_mantissa);

  // Shift mantissa into position and add to result
  mantissa <<= (size_mantissa - 23);
  result |= mantissa;

  return result;
}

// Helper funtion to convert input parsed as strings into correctly formatted 32
// bit numbers
uint32_t get_operand(const char *str, uint8_t size_exponent,
                     uint8_t size_mantissa) {
  if (str == NULL || strlen(str) == 0) { // emtpy?
    return 0;
  }

  // problem: how do i check whether string is not e.g. "abc"?
  // idea: strtoul() will give me the next char after the processed num, which
  // woudl for example be 'a' in example case
  char *next;

  if (strchr(str, '.')) { // float?

    float val = strtof(str, &next);

    if (next == str || *next != '\0') {
      fprintf(stderr, "invalid floating point value -Takeru\n");
      exit(EXIT_FAILURE);
    }
    uint32_t res;
    memcpy(&res, &val, sizeof(uint32_t));

    // convert into IEEE 754 standard and return
    // res = float_to_32_bit_register(res);
    return res;
  }

  // hex?
  if (strncmp(str, "0x", 2) == 0 || strncmp(str, "0X", 2) == 0) {

    unsigned long val = strtoul(str, &next, 16);

    if (next == str || *next != '\0') {
      fprintf(stderr, "invalid hex value in operand -Takeru\n");
      exit(1);
    }
    if (val > UINT32_MAX) {
      fprintf(stderr, "hex operand ist too large -Takeru\n");
      exit(1);
    }

    // convert into IEEE 754 standard and return
    return integer_to_32_bit_register(size_exponent, size_mantissa,
                                      (int32_t)val);
  }

  // dezimal
  unsigned long tmp = strtoul(str, &next, 10);
  if (next == str || *next != '\0') {
    fprintf(stderr, "Invalid decimal operand -Takeru\n");
    exit(1);
  }

  if (tmp > UINT32_MAX) {
    fprintf(stderr, "one operand is too large -Takeru\n");
    exit(1);
  }

  // convert into IEEE 754 standard and return
  return integer_to_32_bit_register(size_exponent, size_mantissa, (int32_t)tmp);
}

char *trim_whitespaces(char *str) {
  while (isspace(*str)) {
    str++;
  }

  if (*str == '\0')
    return str;

  char *end = str + strlen(str) - 1;

  while (end > str && isspace(*end)) {
    end--;
  }

  *(end + 1) = '\0';
  return str;
}

int sc_main(int argc, char *argv[]) {

  /*
  printf("Exponent 8 Mantissa 23");   //this works apparently

  float f = -5.0f;
  uint32_t fNew = float_to_32_bit_register(8, 23, f);
  printf("\n -5.0 = C0A00000   => value = 0x%08X\n", fNew);

  float f1 = 10.2f;
  uint32_t f1New = float_to_32_bit_register(8, 23, f1);
  printf("\n 10.2 = 41233333   => value = 0x%08X\n", f1New);


  printf("Exponent 11 Mantissa 20");  //TODO: THIS DOES NOT WORK AS IT SHOULD
  for certain values float f2 = 2.0f; uint32_t f2New =
  float_to_32_bit_register(11, 20, f2); printf("\n 2.5 => value = 0x%08X\n",
  f2New);
  */

  // submodule test block
  struct Request testRequests[3];
  testRequests[0].r1 = 0b11111111100000000000000000000000;
  testRequests[0].r2 = 0b10000000000000000000000000000000;
  testRequests[0].r3 = 0;
  testRequests[0].ro = 0;
  testRequests[0].op = 10;

  testRequests[1].r1 = 0b01110110111111110001111110000000;
  testRequests[1].r2 = 0b10000000000000000000000000000000;
  testRequests[1].r3 = 0;
  testRequests[1].ro = 0;
  testRequests[1].op = 10;

  testRequests[2].r1 = 0b11111111111111111111111111111111;
  testRequests[2].r2 = 0b10000000000100000000000001000000;
  testRequests[2].r3 = 0;
  testRequests[2].ro = 0;
  testRequests[2].op = 10;

  struct Result testResult =
      run_simulation(10, "bla", 8, 23, 1, 3, testRequests);

  exit(0);

  const char *progname = argv[0];
  if (argc == 1) {
    print_usage(progname);
    return EXIT_FAILURE;
  }

  int opt;
  int option_index = 0;

  static struct option long_options[] = {
      {"size-exponent", required_argument, 0, 0}, // index 0
      {"size-mantissa", required_argument, 0, 0}, // index 1
      {"round-mode", required_argument, 0, 0},    // index 2
      {"cycles", required_argument, 0, 0},        // index 3
      {"tf", required_argument, 0, 0},            // index 4
      {"help", no_argument, 0, 'h'},              // index 5
      {0, 0, 0, 0}};

  uint8_t size_exponent = 8;
  uint8_t size_mantissa = 23;
  uint8_t round_mode = 0;
  uint32_t cycles = 1000;
  char *tf = NULL;

  while ((opt = getopt_long(argc, argv, "h", long_options, &option_index)) !=
         -1) {
    if (opt == 0) {
      switch (option_index) {
        // aufpassen mit casting!

      case 0: // size-exponent
        if (convert_uint8_t(optarg, &size_exponent) != 0) {
          return EXIT_FAILURE;
        }
        break;
      case 1: // size-mantissa
        if (convert_uint8_t(optarg, &size_mantissa) != 0) {
          return EXIT_FAILURE;
        }
        break;
      case 2: // round-mode
        if (convert_uint8_t(optarg, &round_mode) != 0) {
          return EXIT_FAILURE;
        }
        break;
      case 3: // cycles
        if (convert_uint32_t(optarg, &cycles) != 0) {
          return EXIT_FAILURE;
        }
        break;
      case 4: // tf
        tf = optarg;
        break;
      case 5: // help
        print_help(progname);
        return EXIT_SUCCESS;
      default:
        print_usage(progname);
        return EXIT_FAILURE;
      }
    } else if (opt == 'h') {
      print_help(progname);
      return EXIT_SUCCESS;
    } else {
      print_usage(progname);
      return EXIT_FAILURE;
    }
  }

  if (optind == argc) {
    printf("%s: Missing positional argument: '<file>'\n", progname);
    print_usage(progname);
    return EXIT_FAILURE;
  }

  const char *file_path = argv[optind];
  // hier weitermachen -> input file auslesen

  // basic idea:
  // array of request structs

  // read the file given through file_path line by line, skip the first as it is
  // the header probably best to use strtok parse op, r1, r2, r3

  // if line has: not enough values, values are not valid, file cannot be read,
  // op-code is invalid or value > 32bit -> abort, throw fprintf(stderr, "") +
  // exit(1)

  // else match values with request struct, store in array, move to next line

  FILE *input = fopen(file_path, "r");
  if (!input) {
    fprintf(stderr, "file could not be opened -Takeru\n");
    exit(EXIT_FAILURE);
  }

  uint32_t count = 0; // #valid requests
  char buffer[256];
  struct Request requests[128];

  int line = 0;

  if (!fgets(buffer, sizeof(buffer), input)) {
    fprintf(stderr, "file is empty (header) -Takeru\n");
    fclose(input);
    return 1;
  } // skip headr + check for error

  while (fgets(buffer, sizeof(buffer), input)) {
    line++;

    if (count >= 128) {
      fprintf(stderr, "Limit of requests reached -Takeru");
      fclose(input);
      return 1;
    }

    int empty = 1; // skip if empty
    for (char *p = buffer; *p != '\0'; p++) {
      if (*p != ' ' && *p != '\n' && *p != '\t') {
        empty = 0;
        break;
      }
    }
    if (empty)
      continue;

    char *parameter =
        strtok(buffer, ","); // parameter refers to either op, r1,r2,r3
    char *parameters[4] = {NULL, NULL, NULL, NULL};
    int counter = 0;
    while (parameter != NULL &&
           counter < 4) { // splitting the line into an array of parameters,
      parameters[counter] = trim_whitespaces(parameter);
      parameter = strtok(NULL, ",");
      counter++;
    }

    if (counter < 3 || !parameters[0] || !parameters[1] || !parameters[2]) {
      fprintf(stderr,
              "Parameters op, rs1, rs2 must not be empty, line: %d -Takeru\n",
              line);
      fclose(input);
      return 1;
    }

    uint8_t op =
        (uint8_t)get_operand(parameters[0], size_exponent, size_mantissa);

    if (op == 15 && (!parameters[3] || strlen(parameters[3]) == 0)) {
      fprintf(stderr, "FMA needs 3 operands. line: %d", line);
      fclose(input);
      return 1;
    }

    // printf("%s, %s, %s, %s", parameters[0], parameters[1], parameters[2],
    // parameters[3]);

    requests[count].op = op;
    // printf("parameter1 = %s", parameters[1]);
    requests[count].r1 =
        get_operand(parameters[1], size_exponent, size_mantissa);
    // printf("parameter2 = %s", parameters[2]);
    requests[count].r2 =
        get_operand(parameters[2], size_exponent, size_mantissa);

    if (parameters[3]) {
      // printf("parameter3 = %s", parameters[3]);
      requests[count].r3 =
          get_operand(parameters[3], size_exponent, size_mantissa);
    } else {
      requests[count].r3 = 0;
    }

    requests[count].ro = 0;

    count++;
  }

  // Initialize result struct
  struct Result result;

  // IDEA (Kai):  call run_simulation()
  //              then print the result struct which is returned

  return EXIT_SUCCESS;
}

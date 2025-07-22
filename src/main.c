#include "../include/simulation.hpp"
#include <cstdint>
#include <ctype.h>
#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <systemc.h>

// c++ function from simulation.cpp
extern struct Result run_simulation(uint32_t cycles, const char *tracefile,
                                    uint8_t sizeExponent, uint8_t sizeMantissa,
                                    uint8_t roundMode, uint32_t numRequests,
                                    struct Request *requests);

const char *usage_msg =
    "\nUsage: %s [options] <file>      Execute Floating-Point "
    "Calculations\n"
    "    or %s -h                    Show help message and exit\n";

const char *help_msg =
    "\nPositional arguments:\n"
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
  printf("%s", help_msg);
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

// get +NAN
uint32_t getPosNan(uint8_t size_exponent, uint8_t size_mantissa) {
  uint32_t exponent = ((1U << size_exponent) - 1) << size_mantissa;
  uint32_t mantissa = 1U << (size_mantissa - 1);
  uint32_t sign = 0;
  return sign | exponent | mantissa;
}

// get -NAN
uint32_t getNegNan(uint8_t size_exponent, uint8_t size_mantissa) {
  uint32_t exponent = ((1U << size_exponent) - 1) << size_mantissa;
  uint32_t mantissa = 1U << (size_mantissa - 1);
  uint32_t sign = 1;
  return sign | exponent | mantissa;
}

// get +INF
uint32_t getPosInf(uint8_t sizeExponent, uint8_t sizeMantissa) {
  // IEEE 754 +inf: sign 0, exp all 1, mant all 0
  uint32_t exponent = (1 << sizeExponent) - 1;
  uint32_t mantissa = 0;
  uint32_t sign = 0;
  return (sign << (sizeExponent + sizeMantissa)) | (exponent << sizeMantissa) |
         mantissa;
}

// get -INF
uint32_t getNegInf(uint8_t sizeExponent, uint8_t sizeMantissa) {
  // IEEE 754 -inf: sign 1, exp all 1, mant all 0
  uint32_t exponent = (1 << sizeExponent) - 1;
  uint32_t mantissa = 0;
  uint32_t sign = 1;
  return (sign << (sizeExponent + sizeMantissa)) | (exponent << sizeMantissa) |
         mantissa;
}

// Helper to compare two strings, ignoring case
bool equals_ignore_case(const char *str1, const char *str2) {
  while (*str1 && *str2) {
    if (tolower((unsigned char)*str1) != tolower((unsigned char)*str2)) {
      return false;
    }
    str1++;
    str2++;
  }
  return *str1 == '\0' && *str2 == '\0';
}

// Helper function to convert integers to 32 bit numbers in IEEE 754 standard.
uint32_t integer_to_32_bit_register(uint8_t size_exponent,
                                    uint8_t size_mantissa, int32_t value) {

  // Validate total bit count
  if (size_exponent + size_mantissa + 1 != 32) {
    fprintf(stderr,
            "Error: Sign Bit 1 + Exponent Bits (%d) + Mantissa Bits (%d) is "
            "not equal to 32Bits.\n",
            size_exponent, size_mantissa);
    exit(EXIT_FAILURE);
  }

  // zero check
  if (value == 0) {
    return 0;
  }

  uint32_t sign = 0;
  uint32_t abs_value = value;

  if (value < 0) {
    sign = 1;
    abs_value = -value;
  }

  // Find position of leading 1
  int msb_index = 31;
  while ((abs_value & (1U << msb_index)) == 0 && msb_index > 0) {
    msb_index--;
  }

  int bias = (1 << (size_exponent - 1)) - 1;
  int exponent = bias + msb_index;

  // Bound check exponent
  if (exponent >= (1 << size_exponent)) {
    fprintf(stderr, "\nExponent overflow: cannot encode %d in %d bits.\n",
            exponent, size_exponent);
    exit(EXIT_FAILURE);
  }

  // remove leading 1, shift remainin bits to mantissa
  uint32_t shifted_value = abs_value << (31 - msb_index);
  uint32_t mantissa = (shifted_value << 1) >> (32 - size_mantissa);

  uint32_t result = (sign << 31) | (exponent << size_mantissa) |
                    (mantissa & ((1U << size_mantissa) - 1));

  printf("Integer %d encoded to 0x%08X\n", value, result);
  return result;
}

// Helper function to adjust floats to correct exponent and mantissa sizes
uint32_t float_to_32_bit_register(uint8_t size_exponent, uint8_t size_mantissa,
                                  float value) {

  // floats are already in IEEE 754, exponent and mantissa need to be adjusted
  if (size_exponent + size_mantissa + 1 != 32) {
    fprintf(stderr,
            "Error: Sign Bit (1) + Exponent Bits (%d) + Mantissa Bits (%d) is "
            "not equal to 32Bits.\n",
            size_exponent, size_mantissa);
    exit(1);
  }

  uint32_t result = 0;

  // create copy of bits for value
  uint32_t bits = 0;
  memcpy(&bits, &value, sizeof(value));

  // extract sign, exponent, and mantissa
  uint32_t sign_bit = (bits & 0x80000000);
  uint32_t exponent = (bits >> 23 & 0xFF);
  uint32_t mantissa = (bits & 0x7FFFFF);

  // rebiase exponent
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

// Helper funtion to convert parsed strings into correctly formatted 32 bits
// Returns false for invalid operands
bool read_operand(const char *str, uint32_t *reg, int line_counter,
                  const char *file_path, uint8_t size_exponent,
                  uint8_t size_mantissa) {

  // empty string check
  if (str == NULL || strlen(str) == 0) {
    fprintf(stderr, "Empty operand in %s, line %d\n", file_path, line_counter);
    return false;
  }

  // handle special string inputs
  if (equals_ignore_case(str, "inf") || equals_ignore_case(str, "+inf") ||
      equals_ignore_case(str, "infinity") ||
      equals_ignore_case(str, "+infinity")) {
    *reg = getPosInf(size_exponent, size_mantissa);
    return true;
  } else if (equals_ignore_case(str, "-inf") ||
             equals_ignore_case(str, "-infinity")) {
    *reg = getNegInf(size_exponent, size_mantissa);
    return true;
  } else if (equals_ignore_case(str, "nan") ||
             equals_ignore_case(str, "+nan")) {
    *reg = getPosNan(size_exponent, size_mantissa);
    return true;
  } else if (equals_ignore_case(str, "-nan")) {
    *reg = getNegNan(size_exponent, size_mantissa);
    return true;
  }

  char *next;

  // might be float
  if (strchr(str, '.')) {
    float val = strtof(str, &next);

    if (next == str || *next != '\0') {
      fprintf(stderr, "Invalid floating point value in %s, line %d\n",
              file_path, line_counter);
      return false;
    }

    uint32_t res;
    memcpy(&res, &val, sizeof(uint32_t));

    // convert into IEEE 754 standard and return
    *reg = float_to_32_bit_register(size_exponent, size_mantissa, val);
    return true;
  }

  // might be hex
  // skip leading sign if its '+' or '-'
  const char *s = str;
  if (*s == '+' || *s == '-') {
    s++;
  }

  if (strncmp(s, "0x", 2) == 0 || strncmp(s, "0X", 2) == 0) {
    long val = strtol(str, &next, 0);

    if (next == str || *next != '\0') {
      fprintf(stderr, "Invalid hexadecimal value in %s, line %d\n", file_path,
              line_counter);
      return false;
    } else if (val > INT32_MAX) {
      fprintf(stderr, "Hexadecimal value in %s, line %d, is too big\n",
              file_path, line_counter);
      return false;
    } else if (val < INT32_MIN) {
      fprintf(stderr, "Hexadecimal value in %s, line %d, is too small\n",
              file_path, line_counter);
      return false;
    }

    // convert into IEEE 754 standard and return
    *reg = integer_to_32_bit_register(size_exponent, size_mantissa, val);
    return true;
  } else if (strstr(str, "0x") || strstr(str, "0X")) {
    fprintf(stderr, "Invalid hexadecimal value in %s, line %d\n", file_path,
            line_counter);
    return false;
  }

  // might be decimal
  long val = strtol(str, &next, 10);
  if (next == str || *next != '\0') {
    fprintf(stderr, "Invalid decimal value in %s, line %d\n", file_path,
            line_counter);
    return false;
  } else if (val > INT32_MAX) {
    fprintf(stderr, "Decimal value in %s, line %d, is too big\n", file_path,
            line_counter);
    return false;
  } else if (val < INT32_MIN) {
    fprintf(stderr, "Decimal value in %s, line %d, is too small\n", file_path,
            line_counter);
    return false;
  }

  // convert into IEEE 754 standard and return
  *reg = integer_to_32_bit_register(size_exponent, size_mantissa, val);
  return true;
}

// Helper function used to parse opcodes
// Returns -1 on error, 1 on opcode 15, and 0 for other valid codes
int read_opcode(const char *str, uint8_t *reg, int line_counter,
                const char *file_path) {

  // empty string check
  if (str == NULL || strlen(str) == 0) {
    fprintf(stderr, "No opcode given in %s, line %d\n", file_path,
            line_counter);
    return -1;
  }

  char *next;
  unsigned long opcode = strtoul(str, &next, 10);

  // validity check
  if (next == str || *next != '\0' || opcode < 8 || opcode == 11 ||
      opcode == 12 || opcode > 15) {
    fprintf(stderr, "Invalid opcode '%lu' in %s, line %d\n", opcode, file_path,
            line_counter);
    return -1;
  } else if (opcode == 15) {
    *reg = (uint8_t)opcode;
    return 1;
  }

  *reg = (uint8_t)opcode;
  return 0;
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

// Helper function to determine validity of input lines
// Erroneus line returns -1, empty returns 0, and well formed returns 1
int parse_request_line(const char *line, const char *file_path,
                       int line_counter, struct Request *req,
                       uint8_t size_exponent, uint8_t size_mantissa) {

  char buffer[256];
  strncpy(buffer, line, sizeof(buffer));
  buffer[sizeof(buffer) - 1] = '\0';

  bool is_empty = true;
  for (char *c = buffer; *c != '\0'; c++) {
    if (*c != ' ' && *c != '\n' && *c != '\t') {
      is_empty = false;
      break;
    }
  }

  if (is_empty) {
    if (!req) {
      fprintf(stderr, "Empty line %d in %s\n", line_counter, file_path);
    }

    return 0;
  }

  // parameters: opcode, r1, r2, and r3
  char *parameters[4] = {NULL, NULL, NULL, NULL};
  int counter = 0;

  // read line into array of parameters
  char *parameter = strtok(buffer, ",");
  while (parameter != NULL && counter < 4) {
    parameters[counter++] = trim_whitespaces(parameter);
    parameter = strtok(NULL, ",");
  }

  // ensure opcode, and at least the first two parameters are given
  if (!parameters[0] || !parameters[1] || !parameters[2]) {
    fprintf(stderr, "Missing parameter in %s line %d.\n", file_path,
            line_counter);
    return -1;
  }

  // ensure fma operations have all three parameters set
  uint8_t op;
  int op_check = read_opcode(parameters[0], &op, line_counter, file_path);

  if (op_check > 0 && (!parameters[3] || strlen(parameters[3]) == 0)) {
    fprintf(stderr, "FMA calculation needs 3 operands: %s line %d.\n",
            file_path, line_counter);
    return -1;
  } else if (op_check < 0) {
    return -1;
  }

  if (req) {
    bool r1_check = read_operand(parameters[1], &req->r1, line_counter,
                                 file_path, size_exponent, size_mantissa);
    bool r2_check = read_operand(parameters[2], &req->r2, line_counter,
                                 file_path, size_exponent, size_mantissa);
    bool r3_check = true;
    if (parameters[3]) {
      r3_check = read_operand(parameters[3], &req->r3, line_counter, file_path,
                              size_exponent, size_mantissa);
    }

    if (!r1_check || !r2_check || !r3_check) {
      return -1;
    }

    read_opcode(parameters[0], &req->op, line_counter, file_path);
    req->ro = 0;
  }

  return 1;
}

int sc_main(int argc, char *argv[]) {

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
      case 0:
        // size-exponent
        if (convert_uint8_t(optarg, &size_exponent) != 0) {
          exit(EXIT_FAILURE);
        }
        break;
      case 1:
        // size-mantissa
        if (convert_uint8_t(optarg, &size_mantissa) != 0) {
          exit(EXIT_FAILURE);
        }
        break;
      case 2:
        // round-mode
        if (convert_uint8_t(optarg, &round_mode) != 0) {
          exit(EXIT_FAILURE);
        }
        break;
      case 3:
        // cycles
        if (convert_uint32_t(optarg, &cycles) != 0) {
          exit(EXIT_FAILURE);
        }
        break;
      case 4:
        // tracefile
        tf = optarg;
        break;
      case 5:
        // help
        print_help(progname);
        exit(EXIT_SUCCESS);
      default:
        print_usage(progname);
        exit(EXIT_SUCCESS);
      }
    } else if (opt == 'h') {
      print_help(progname);
      exit(EXIT_SUCCESS);
    } else {
      print_usage(progname);
      exit(EXIT_FAILURE);
    }
  }

  // check for input csv file
  if (optind == argc) {
    printf("\nMissing positional argument '<file>': %s\n", progname);
    print_usage(progname);
    exit(EXIT_FAILURE);
  }

  // open input csv file
  const char *file_path = argv[optind];

  FILE *input_file = fopen(file_path, "r");
  if (!input_file) {
    fprintf(stderr, "\nError opening file: %s\n", file_path);
    exit(EXIT_FAILURE);
  }

  char buffer[256];

  // check for contents, skip header
  if (!fgets(buffer, sizeof(buffer), input_file)) {
    fprintf(stderr, "\nMissing header line: %s\n", file_path);
    fclose(input_file);
    exit(EXIT_FAILURE);
  }

  // line counter for debugging
  int line_counter = 2;

  // empty line counter for correct requests array sizing
  int empty_line_counter = 0;

  // count number of requests and check if they're valid
  // operands themselves aren't checked here
  // incorrect opcodes however will stop code in this loop
  printf("\nCalculating request count, validating opcodes and operand "
         "counts:\n");
  while (fgets(buffer, sizeof(buffer), input_file)) {
    printf("Checking line %d\n", line_counter);
    int validity_check = parse_request_line(buffer, file_path, line_counter,
                                            NULL, size_exponent, size_mantissa);
    if (validity_check < 0) {
      printf("> Line %d failed\n", line_counter);
      fclose(input_file);
      exit(EXIT_FAILURE);
    }

    if (validity_check == 0) {
      empty_line_counter++;
    }

    printf("> Line %d passed\n", line_counter);
    line_counter++;
  }

  // allocate appropriately sized Request array
  struct Request *requests = (struct Request *)malloc(
      sizeof(struct Request) * (line_counter - empty_line_counter - 2));

  if (!requests) {
    fprintf(stderr, "\nMemory allocation of requests array failed\n");
    fclose(input_file);
    exit(EXIT_FAILURE);
  }

  // rewind file, skip header, reset line counter
  rewind(input_file);
  fgets(buffer, sizeof(buffer), input_file);
  line_counter = 2;
  int request_counter = 0;

  // read lines into Request array
  printf("\nBuilding requests and validating operands:\n");
  while (fgets(buffer, sizeof(buffer), input_file)) {
    int validity_check = parse_request_line(buffer, file_path, line_counter,
                                            &requests[request_counter],
                                            size_exponent, size_mantissa);

    if (validity_check > 0) {
      printf("Parsed line %d into Request array\n", line_counter);
      request_counter++;
    } else if (validity_check < 0) {
      printf("Line %d couldn't be parsed into Request array\n", line_counter);
      fclose(input_file);
      exit(EXIT_FAILURE);
    }

    line_counter++;
  }

  // Run the simulation and print returned Result struct
  struct Result result =
      run_simulation(cycles, tf, size_exponent, size_mantissa, round_mode,
                     line_counter - empty_line_counter - 2, requests);

  free(requests);

  printf("\n");
  printf("<>--------------------------------<>\n");
  printf("Result of simulation:\n");
  printf("Cycles: %u\n", result.cycles);
  printf("Signs: %u\n", result.signs);
  printf("Overflows: %u\n", result.overflows);
  printf("Underflows: %u\n", result.underflows);
  printf("Inexacts: %u\n", result.inexacts);
  printf("Nans: %u\n", result.nans);
  printf("Zeros: %u\n", result.zeros);
  printf("<>--------------------------------<>\n");

  exit(EXIT_SUCCESS);
}

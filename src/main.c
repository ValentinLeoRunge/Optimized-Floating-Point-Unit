//given includes
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

//own includes
#include <getopt.h>
#include <stdint.h>

// extern function inclusion;

const char* usage_msg =
    "Usage: %s [options] <file>      Execute Floating-Point Calculations\n"
    "    or %s -h                    Show help message and exit\n";
const char* help_msg =
    "Positional arguments:\n"
    "    <file>                      Path to the input file"
    "Module Configuration Options:\n"
    "    --size-exponent             Number of bits for exponent    (standard = 8)\n"
    "    --size-mantissa             Number of bits for mantissa    (standard = 23)\n"
    "    --round-mode                Desired rounding mode          (standard = 0)\n"
    "                                0 = Round to nearest, ties to even\n"
    "                                1 = Round to nearest, ties away from zero\n"
    "                                2 = Round toward zero\n"
    "                                3 = Round toward +INF\n"
    "                                4 = Round toward -INF\n"
    "Workflow Options:\n"
    "    --cycles                    Number of cycles to simulate   (standard = 1000)\n"
    "    --tf                        Path to create a trace file    (standard -> create none)\n"
    "    --h                         Show help message and exit\n";

void print_usage(const char* progname){
    fprintf(stderr, usage_msg, progname, progname, progname);
}

void print_help(const char* progname){
    printf(usage_msg, progname, progname, progname);
    printf("\n%s", help_msg);
}

int convert_uint8_t(char* c, uint8_t* i) {
    errno = 0;
    char* endptr;

    *i = strtoul(c, &endptr, 10);

    if (endptr == c || *endptr != '\0') {
        fprintf(stderr, "Invalid number: %s could not be converted to uint8_t\n", c);
        return 1;
    } else if (errno == ERANGE) {
        fprintf(stderr, "Invalid number: %s over- or underflows long\n", c);
        return 1;
    }
    return 0;
}

int convert_uint32_t(char* c, uint32_t* i) {
    errno = 0;
    char* endptr;

    *i = strtoul(c, &endptr, 10);

    if (endptr == c || *endptr != '\0') {
        fprintf(stderr, "Invalid number: %s could not be converted to uint32_t\n", c);
        return 1;
    } else if (errno == ERANGE) {
        fprintf(stderr, "Invalid number: %s over- or underflows long\n", c);
        return 1;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    const char* progname = argv[0];
    if (argc == 1) {
        print_usage(progname);
        return EXIT_FAILURE;
    }

    int opt;
    int option_index = 0;

    static struct option long_options[] = {
        {"size-exponent", required_argument, 0, 0}, //index 0
        {"size-mantissa", required_argument, 0, 0}, //index 1
        {"round-mode", required_argument, 0, 0},    //index 2
        {"cycles", required_argument, 0, 0},        //index 3
        {"tf", required_argument, 0, 0},            //index 4
        {"help", no_argument, 0, 'h'},              //index 5
        {0,0,0,0}
    };

    uint8_t size_exponent = 8;
    uint8_t size_mantissa = 23;
    uint8_t round_mode = 0;
    uint32_t cycles = 1000;
    char* tf = NULL;

    while ((opt = getopt_long(argc, argv, "h", long_options, &option_index)) != -1) {
        if (opt == 0) {
            switch (option_index) {
                //aufpassen mit casting!

                case 0: //size-exponent
                    if (convert_uint8_t(optarg, &size_exponent) != 0) {
                        return EXIT_FAILURE;
                    }
                    break;
                case 1: //size-mantissa
                    if (convert_uint8_t(optarg, &size_mantissa) != 0) {
                        return EXIT_FAILURE;
                    }
                    break;
                case 2: //round-mode
                    if (convert_uint8_t(optarg, &round_mode) != 0) {
                        return EXIT_FAILURE;
                    }
                    break;
                case 3: //cycles
                    if (convert_uint32_t(optarg, &cycles) != 0) {
                        return EXIT_FAILURE;
                    }
                    break;
                case 4: //tf
                    tf = optarg;
                    break;
                case 5: //help
                    print_help(progname);
                    return EXIT_SUCCESS;
                default:
                    print_usage(progname);
                    return EXIT_FAILURE;
            }
        } else if (opt == 'h') {
            print_usage(progname);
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

    const char* file_path = argv[optind];
    //hier weitermachen -> input file auslesen

    return EXIT_SUCCESS;
}

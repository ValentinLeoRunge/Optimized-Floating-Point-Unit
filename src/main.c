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
    "    --size-exponent             Number of bits for exponent\n"
    "    --size-mantissa             Number of bits for mantissa\n"
    "    --round-mode                Desired rounding mode\n"
    "                                0 = Round to nearest, ties to even\n"
    "                                1 = Round to nearest, ties away from zero\n"
    "                                2 = Round toward zero\n"
    "                                3 = Round toward +INF\n"
    "                                4 = Round toward -INF\n"
    "Workflow Options:\n"
    "    --cycles                    Number of cycles to simulate\n"
    "    --tf                        Path to create a trace file\n"
    "    --h                         Show help message and exit\n"; //muss ich --help explizit implementieren?

void print_usage(const char* progname){
    fprintf(stderr, usage_msg, progname, progname, progname);
}

void print_help(const char* progname){
    printf(usage_msg, progname, progname, progname);
    printf("\n%s", help_msg);
}

int main(int argc, char *argv[])
{
    //Rahmenprogramm flags
    //CLI operationen einlesen und modul entsprechend konfigurieren
        //sinnvolle standartwerte
    //zusätzlich CLI Parameter
        //--cycles uint32_t
        //--tf string
        //<file> string
        //--help flag

    //für jede option testen ob eingabe gültig: sonst fehlermeldung -> exit

    //!getopt long zum einlesen

    //1.Teste ob das Programm erfolgreich gerufen wurde
    const char* progname = argv[0];
    if (argc == 1) {
        print_usage(progname);
        return EXIT_FAILURE;
    }

    //2.Sammle die Argumente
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
                    size_exponent = optarg;
                    break;
                case 1: //size-mantissa
                    size_mantissa = optarg;
                    break;
                case 2: //round-mode
                    round_mode = optarg;
                    break;
                case 3: //cycles
                    cycles = optarg;
                    break;
                case 4: //tf
                    tf = optarg;
                    break;
                case 5: //help
                    break;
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

    return 0;
}

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

// extern function inclusion;

const char* usage_msg =
    "Usage: %s [options] project     Execute Floating-Point Calculations\n"
    "    or %s -h                    Show help message and exit\n";
const char* help_msg =
    "Module Configuration Options:\n"
    "    --size-exponent    Number of bits for exponent\n"
    "    --size-mantissa    Number of bits for mantissa\n"
    "    --round-mode       Desired rounding mode\n"
    "        0 = Round to nearest, ties to even\n"
    "        1 = Round to nearest, ties away from zero\n"
    "        2 = Round toward zero\n"
    "        3 = Round toward +INF\n"
    "        4 = Round toward -INF\n"
    "Workflow Options:\n"
    "    --cycles           Number of cycles to simulate\n"
    "    --tf               Path to create a trace file\n"
    "    <file>             \n"
    "    --help             Show help message and exit\n"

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
    return 0;
}

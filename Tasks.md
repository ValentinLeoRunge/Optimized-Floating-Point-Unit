Todo:
*) Diff Bit sizes for exponent and mantissa
*) Tracefile
*) empty lines with opcode 15

9) Rework FPU Untermodul MinMax
15) Slides erstellen

Completed:
1) Framework - Kai
2) Rahmenprogramm flags - Valentin
    - Behobener Fehler: help flag gibt keine help message aus
3) Eingabedatei in request structs lesen
    - Behobener Fehler: Fehlermeldungen stimmen nicht
    - Behobener Fehler: Eingabestructs in anzahl limitiert
6) floating point darstellung umwalden in 32 bit register - Valentin und Kai
    - Fehler: float_to_32_bit_register exponent needs rework
7) floating point unit, 4 vorgegebene moethoden implementieren
8) FPU Untermodul addSub und Mul - Kai
10) FPU Untermodul FMA - Valentin
11) Untermodule einbinden in FPU - Kai
12) run_simulation() Methode vervollstaendigen - Kai
13) Literatur Recherche
14) Artikel schreiben
16) all submodules must be able to deal with special cases (zero, INF etc)

Removed:
4) Bisherige HPPs für tiny riscv cpu einbinden - Kai
5) CU erweitern für floating point ops - Kai
-> Note: these require an addition to the instruction format, as well as converting the project input data into a tinyRISCV instruction format. For this reason, these tasks have been changed to optional, end of project tasks.
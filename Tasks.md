1) Framework - Kai
2) Rahmenprogramm flags - Valentin
    - Fehler: help flag gibt keine help message aus
3) Eingabedatei in request structs lesen - Takeru
6) floating point darstellung umwalden in 32 bit register - Valentin und Kai
10) FPU Untermodul FMA - Valentin

-- ABOVE TASKS HAVE BEEN COMPLETED --

DELAYED:    4) Bisherige HPPs für tiny riscv cpu einbinden - Kai 
            5) CU erweitern für floating point ops - Kai
    -> Note: these require an addition to the instruction format, as well as converting the project input data into a tinyRISCV instruction format. For this reason, these tasks have been changed to optional, end of project tasks.

7) floating point unit, 4 vorgegebene moethoden implementieren - Takeru 
8) FPU Untermodul Basic Ops (Add, Sub, Mul) - Kai
9) FPU Untermodul MinMax - Takeru
10) 
-- ABOVE TASKS HAVE BEEN DELEGATED -- 

11) Untermodule einbinden in FPU
12) run_simulation() Methode vervollstaendigen
13) Literatur Recherche
14) Artikel schreiben 
15) Slides erstellen


Bis zur Abgabe:
-Fehlermeldungen korrigieren, aktuell für testzwecke markiert zu welchem Teil sie gehören -Takeru

THIS NEEDS REWORK
16) float_to_32_bit_register - exponent needs rework
17) FusedMultiplyAdd - round mode not exact enough
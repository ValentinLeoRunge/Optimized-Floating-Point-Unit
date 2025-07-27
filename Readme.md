# Team T064 Projektbericht: Floating-Point Unit (FPU) mit FMA
Fließkommazahlen und deren Verarbeitung sind zentral für viele rechenintensive Anwendungen der heutigen IT-Infrastruktur.
Im Rahmen dieses Projekts wurde eine modulare FPU für 32 Bit Register mit integrierter Fused-Multiply-Add (FMA) Funktionalität als System-C Projekt entwickelt.
Dieser Bericht beschreibt Aufbau und Funktionsweise der FPU, das verwendete Fließkommazahlenformat, die Einbindung in ein Rahmenprogramm, sowie die Stärken und Verwendbarkeit der FMA-Operation in praxisrelevanten Anwendungen.
Abschließend erfolgt eine Evaluation der FPU im Kontext neuronaler Netzwerke.

**Fließkommazahlenformat: IEEE-754**

Der etablierte IEEE-754 Standard definiert die Darstellung und Verarbeitung von Fließkommazahlen, analog zur wissenschaftlichen Notation von Dezimalzahlen, im Binärsystem.
Eine Fließkommazahl besteht hier aus Vorzeichen, Exponent und Mantisse. Ein Bias ermöglicht die Darstellung von negativen Exponenten.

```
(-1)^{\test{Sign}} \times (1, \text{Mantissenbits}) \times 2^{\text{Exponent} - {Bias}}

```
Verglichen mit Festkommazahlen lassen sich weitaus größere und kleinere Werte platzsparend abbilden.
Die FPU erlaubt Einstellungen für Exponenten- und Mantissenlänge. Standardmäßig werden, entsprechend IEEE-754 Single Precision, 8 Exponenten- und 23 Mantissenbits verwendet.
Die Anzahl der Exponentenbits bestimmt den darstellbaren Wertebereich, die der Mantissenbits die Genauigkeit bezogen auf Nachkommastellen.
Minimal- und Maximalwerte sind somit von diesen abhängig:
```
Maximalwert = \left(2 - 2^{-\text{Mantissenbits}}\right) \times 2^{\text{Bias}}
Minimalwert_subnormal = 2^{-(\text{Bias} + \text{Mantissenbits}-1)}
```
Die Handhabung von Sonderwerten wie Not-a-Number (NaN) und Infinity, sowie Rundungsmodi und Status-Flags ist auch definiert.

**FPU Implementierung**

Die FPU unterstützt 6 Operationen: Addition, Subtraktion, Multiplikation, Min, Max, und FMA.
Die Funktionalität der FPU ist in einem System-C Modul beschrieben, welches die Submodule "MinMax" (Takeru), "FMA" (Valentin), "Mul" und "AddSub" (Kai) einbindet.
Die Berechnungslogik der Submodule ist in HPP Dateien im include Ordner des Projekts definiert.
Das FPU-Modul aktiviert per Enable-Signal das benötigte Submodul, leitet Eingaben weiter und verarbeitet die Ergebnisse inklusive Statusflags (Kai).
Diese sind "Sign", "Zero", "NaN", "Overflow", "Underflow" und "Inexact", und werden gemäß Aufgabenstellung gesetzt.
Zusätzlich gibt es Methoden zur Ermittlung von +/-Infinity, sowie der minimalen und maximalen darstellbaren Werte (Takeru).
FMA berechnet in einem Taktzyklus, ohne Zwischenrundung, eine Multiplikation des zweiten und dritten Operanden, gefolgt von einer Addition des Produkts auf den ersten Operanden.
Die FMA-Multiplikation unterscheidet sich von der normalen, da das Produkt nicht auf die Datenbreite der Operanden gekürzt wird, sondern in größerer Datenbreite für die Addition weiterverwendet wird.
Erst nach der Addition wird die Summe auf die entsprechende Operandengröße angepasst und gerundet, was eine Verringerung von Genauigkeitsfehlern bewirkt.
Neben des Ersparnisses zusätzlicher Read-Write Operationen ist dies, verglichen mit sequenzieller Multiplikation und Addition, der Vorteil von FMA.

**Rahmenprogramm**

Die FPU wird über ein Rahmenprogramm main.c, welches Operationen aus einer Nutzer-bestimmten CSV Datei (Takeru) einliest und Kommandozeilenparameter annimmt (Valentin), und der darin aufgerufenen Simulationsmethode run_simulation() aus der Datei simulation.cpp gesteuert (Kai).
Hier sieht man ein Nutzungsbeispiel des Programms:
```bash
  user@User ~/GRA_code/final_project$ make project
  user@User ~/GRA_code/final_project$ ./project test/inputs.csv --tf out/tracefile --round-mode 2
```
Angabe des Eingabedateipfades als Kommandozeilenparameter ist Voraussetzung, weitere Optionen sind Rundungsmodus, Simulationszyklenanzahl, Bitlängen von Exponent und Mantissa, und der Tracefilepfad (Valentin).
Die Eingabedatei akzeptiert hexadezimale, dezimale, oder Fließkommadarstellungen der Operanden, jeweils mit vorgestelltem Operationscode.
Nach dem Einlesen der Eingabedatei in eine entsprechende Liste von Request Structs, wird diese der run_simulation() Methode zum Bearbeiten übergeben (Takeru/Kai).
Daraufhin werden die Requests in der Simulationsmethode sequenziell durch das FPU-Modul abgearbeitet.
Die, während der Ausführung gesetzten Statusflags, werden in einem Result Struct mitgezählt, welcher nach der Simulation auf der Kommandozeile angezeigt wird (Kai).

**Literaturrecherche: FMA**

Wie bereits beschrieben, verbessert FMA sowhol Berechnungsgenauigkeit als auch Ausführungsgeschwindigkeit.
Besonders nützlich ist es beim Berechnen von Neuronwerten in neuronalen Netzen, wo typische Berechnungen einem Schema folgen, welches einer FMA Operation entspricht:
```
linear_activation_output = weight_i \times input_i + accumulator
```
Dies macht FMA in Bereichen der Künstlichen Intelligenz unverzichtbar.
Darüber hinaus findet FMA dort, wo große Datenmengen in SIMD-Strukturen (Single-Instruction, Multiple-Data) bearbeitet werden, Verwendung:

- Grafikprozessoren: Bildverarbeitung, Computervision, 3D-Rendering
- Wissenschaftliche Simulationen: Wettermodelle, Strömungssimulationen
- Signalverarbeitung: Audio-, Radar- oder Videotechnik

Auch bei Matrix- oder Vektoroperationen ist FMA von Vorteil.
Viele moderne GPUs nutzen FMA Recheneinheiten so intensiv, dass Addition und Multiplikation intern darüber abgebildet werden.
Die breite Einsetzbarkeit und hohe Effizienz sind Gründe, weshalb FMA die rechnerische Grundlage für viele Hochleistungsanwendungen bildet.
Während es also viele auf Fließkommazahlen und FMA ausgelegte Strukturen gibt, verwenden nicht alle Anwendungen Fließkommazahlen, weshalb die Unterstützung dieser in vielen Prozessorarchitekturen aus Kostenersparnissgründen nur als optionale Floating-Point Erweiterung existiert.
Analog zu Floating-Point-Erweiterungen in realen Prozessorarchitekturen wie Intel oder ARM, kann die FPU in die TinyRISC-CPU der Hausaufgaben integriert werden.

**Evaluation**

Evaluiert wurde der Genauigkeitsvorteil des FMA Submoduls der FPU gegenüber MAD.
Bei der Berechnung des Ausgabewertes eines simplen neuronalen Netzwerkes wurde eine bedeutungsvolle Differenz aufgezeigt.
Dies kann auf den Genauigkeitsvorteil von FMA zurückgeführt werden, was die Funktionsfähigkeit des Submoduls belegt.

**Fazit**

Die Implementierung der modularen FPU mit FMA erbrachte uns ein tiefes Verständnis von Fließkommazahl-Arithmetik und -Darstellung in Computern.
Der Fokus auf Korrektheit und Modularität ermöglichen eine einfache Erweiterbarkeit, und eine hohe Nutzerfreundlichkeit.
Zukünftige Erweiterungen könnten die Unterstützung von dedizierten Fließkomma-Registern beinhalten oder die FPU vollständig in den TinyRISC-Prozessor integrieren.

**Literaturquellen**

[1] Videos des GRA Kurses<br>
[2] Offizielle IEEE Dokumentation: https://ieee.org<br>
[3] Wikipedia Eintrag zu FMA: https://de.wikipedia.org/wiki/Fused_multiply-add<br>
[4] Video-Reihe zu Neuronalen Netzen von 3Blue1Brown: https://www.youtube.com/watch?v=aircAruvnKk<br>
[5] Wissenschaftliches Paper zu Floating Point Arithmetik: https://docs.oracle.com/cd/E19957-01/806-3568/ncg_goldberg.html<br>
[6] Zusammenfassung der  IEEE 754 Floating Point Representation, Cornell University (Tom Ferrin): https://www.cs.cornell.edu/~tomf/notes/cps104/floating<br>
[7] Blog-Post zu Floating Point Zahlen: http://jasperbekkers.nl/posts/floating-point/<br>
[8] Dissertation zu "Floating-Point Fused Multiply-Add Architectures": https://repositories.lib.utexas.edu/server/api/core/bitstreams/5ac02400-450f-4975-912b-046051ebd0b2/<br>
[9] Offizieller IEEE-754 (2019): https://ieeexplore.ieee.org/Xplore/home.jsp<br>
[10] Wörter gezählt mit: https://wordcounter.net/ (793)<br>
[11] IEEE-754 Floating Point Konvertierer: https://www.h-schmidt.net/FloatConverter/IEEE754.html<br>
[12] IEEE-754 FLoating Point Rechner: https://weitz.de/ieee/<br>
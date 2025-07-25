# Team T064 Projektbericht: Floating-Point Unit (FPU) mit FMA
Fließkommazahlen und deren Verarbeitung sind zentral für viele rechenintensive Anwendungen der heutigen IT-Infrastruktur. 
Im Rahmen dieses Projekts wurde eine auf 32 Bit Register ausgelegte, modulare FPU mit integrierter Fused-Multiply-Add (FMA) Funktionalität, als System-C Projekt entwickelt. 
Die Implementierung der FPU und des begleitenden Rahmenprogramms wird, zusammen mit dem verwendeten Fließkommazahlenformat, im Folgenden erläutert. 
Anschließend wird die FMA-Operation, ihre Anwendungen und Stärken, und ihre Rolle in praxisrelevanten Anwendungen beschrieben. 
Zuletzt wird die FPU anhand der Genauigkeit ihrer FMA Operation im Kontext eines neuronalen Netzwerks evaluiert, um ihre Leistungsfähigkeit einzuordnen.

**Fließkommazahlenformat: IEEE-754**

IEEE 754 ist ein etablierter Standard zur Darstellung und Verarbeitung von Fließkommazahlen in Rechnern. 
Angelehnt an das Prinzip der wissenschaftlichen Notation von Dezimalzahlen, übertragen auf das Binärsystem, definiert er eine Fließkommazahl durch ein Vorzeichen, einen Exponenten und eine Mantisse:

```
(-1)^Sign * (1,Mantissenbits) * 2^(Exponent-Bias)
```

Verglichen mit Festkommazahlen lassen sich weitaus größere und kleinere Werte platzsparend abbilden, allerdings zu Teil nur genähert.
Die Anzahl der Exponentenbits, welche den darstellbaren Wertebereich beeinflusst, und der Mantissenbits, welche die Genauigkeit bezogen auf Nackommastellen bestimmt, sind in der FPU variabel. 
Die Standardwerte sind, wie im IEE-754 Single-Precision Standard für 32 Bit Fließkommazahlen, 8 Exponenten- und 23 Mantissenbits. 
Die Handhabung von Sonderwerten wie Not-a-Number (NAN) und Infinity, sowie Rundungsmodi und Status-Flags sind auch definiert.
Unsere technische Umsetzung erfüllt diese Vorgaben, sowie die der Aufgabenstellung.

**FPU Implementierung**
!FlagExplanations
!Testing
!FloatingPointExtension

Unterstützt werden 6 Operationen: Addition, Subtraktion, Multiplikation, Min, Max, und FMA.
FMA berechnet in einem Taktzyklus, ohne Zwischenrundung, eine Multiplikation des zweiten und dritten gegebenen Operanden, gefolgt von einer Addition des Produkts auf den ersten Operanden.
Die FMA-Multiplikation unterscheidet sich von der Normalen, da das Produkt nicht auf die Datenbreite der Operanden gekürzt wird, sondern in größerer Datenbreite für die Addition weiterverwendet wird.
Erst nach der Addition wird die Summe auf die entsprechende Operandengröße angepasst und gerundet, was eine Verringerung von Genauigkeitsfehlern bewirkt, was neben des Ersparnisses zusätzlicher Read-Write Operationen, verglichen mit getrennter Multiplikation und Addition, ein Vorteil von FMA ist. 
Die Statusflags "Sign", "Zero", "NAN", "Overflow", "Underflow", und "Inexact", werden pro Operation dem Standard entsprechend gesetzt.
Die Funktionalität der FPU ist in einem System-C Modul geschrieben, welches die Submodule "MinMax" (Takeru), "FMA" (Valentin), "Mul" und "AddSub" (Kai) einbindet. 
Die Submodule und deren Implementierung sind in entsprechenden HPP Dateien im include Ordner des Projekts definiert.
Die FPU selbst steuert lediglich per Enable-Signal das jeweils für die Operation benötigte Submodul an, und liest dessen Ausgabeports an die eigenen Ausgabeports (Kai). 
Zusätzlich stellt die FPU Hilfsmethoden bereit, um +/-Infinity, sowie die unter den gegebenen Größenparametern minimalen und maximalen darstellbaren Werte zurückzugeben (Takeru).

**Rahmenprogramm**
!Makefile

Die FPU wird über ein Rahmenprogramm main.c, welches Operationen aus einer Nutzer-bestimmten CSV Datei (Takeru/Kai), und Kommandozeilenparameter einliest (Valentin), und der Simulationsmethode run_simulation() in der Datei simulation.cpp gesteuert.
Angabe des Eingabedateipfades ist Voraussetzung, weitere Optionen sind Rundungsmodus, Simulationszyklenanzahl, die Anzahl von Exponenten- und Mantissenbits, und ein Tracefilepfad (Valentin).
Nach dem Einlesen der Eingabedatei in eine entsprechende Liste von Request structs, wird die Simulation gestartet (Kai/Takeru). 
Die Requests werden dann in der Simulationsmethode sequenziell durch das FPU-Modul abgearbeitet.
Die Statusflags werden nach jeder Operation ausgelesen und in einem Result struct mitgezählt.
Nach allen Berechnungen wird dieser struct auf der Kommandozeile angezeigt.

**Literaturrecherche: FMA**

Wie bereits beschrieben, verbessert FMA gleichzeitig die Berechnungsgenauigkeit und Rechengeschwindigkeit.
Ein großes Einsatzgebiet ist die Berechnung von Neuronwerten in neuronalen Netzen. 
Viele dieser Berechnungen folgen einem Schema, welches ersichtlich einer FMA Operation entspricht: 
```
Neuron_Output = Bias + (Weight * Input_Signal) 
```
Die Einsetzbarkeit der FMA Operation in diesem Anwendungsfall ist Begründung für die Beliebtheit von FMA in Bereichen der Künstlichen Intelligenz.
Jedoch ist FMA auch in anderen Bereichen von großer Bedeutung, oftmals dort, wo große Datenmengen in SIMD-Strukturen (Single-Instruction, Multiple-Data), bearbeitet werden. Beispielsweise:

- Grafikprozessoren: Bildverarbeitung, Computervision, 3D-Rendering 
- Wissenschaftliche Simulationen: Wettermodelle, Strömungssimulationen
- Signalverarbeitung: Audio-, Radar- oder Videotechnik

Auch wenn Daten in Matrix- oder Vektoroperationen bearbeitet werden, ist FMA für Performanz vorteilhaft.
Viele moderne GPU-Instruktionssätze profitieren so sehr von FMA Recheneinheiten, dass Addition und Multiplikation intern als FMA Operationen umgesetzt werden, wobei der unbenötigte dritte Operand durch Identitätselemente ersetzt wird. 
Diese breite Einsetzbarkeit ist der Grund, weshalb FMA die rechnerische Grundlage für viele Hochleistungsanwendungen bildet. 

**Evaluation der FPU**

Um den Genauigkeitsvorteil des FMA Submoduls der FPU gegenüber einer sequenziellen Ausführung von Multiplikation und Addition zu zeigen, wird in der Abschlusspräsentation gezeigt, wie oft in einem neuronalen Netz fälschlicherweise Neuronen, aufgrund von inexakten sequenziellen Berechnungen, geschaltet werden.

**Fazit**

Die Implementierung der modularen FPU mit FMA ermöglichte uns, ein tiefes Verständnis von Fließkommazahl-Arithmetik und Darstellung in Computern zu erlangen. 
Durch den Fokus auf Korrektheit und Modularität konnten wir ein Prgramm entwickeln, welches akurat und benutzerfreundlich ist.
Spannende nächste Schritte wären die Unterstützung von spezifischen Fließkomma Registern, wie man sie in modernen Prozessoren finden kann, oder die Integration der FPU in den TinyRISC-Prozessor aus den Hausaufgaben.

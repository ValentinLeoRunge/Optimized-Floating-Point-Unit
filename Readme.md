# Team T064 Projektbericht: Floating Point Unit (FPU) with FMA
Fließkommazahlen und deren Verarbeitung sind zentral für viele rechenintensive Anwendungen der heutigen IT-Infrastruktur. 
Im Rahmen dieses Projekts wurde eine auf 32 Bit Register ausgelgte, modulare FPU mit integrierter Fused-Multiply-Add (FMA) Funktionalität, als System-C Projekt entwickelt. 
Die Implementierung der FPU und des begleitenden Rahmenprogramms wird, zusammen mit dem verwendeten Fließkommazahlenformat, im Folgenden erläutert. 
Anschließend wird die FMA-Operation, ihre Anwendungen und Stärken, und ihre Rolle in praxisrelevanten Anwendungen beschrieben. 
Zuletzt wird die FPU anhand der Genauigkeit ihrer FMA Operation im Kontext eines neuronalen Netzwerks evaluiert, um ihre Leistungsfähigkeit einzuordnen.

**Das Fließkommazahlenformat: IEEE-754**

IEEE 754 ist ein etablierter Standard zur Darstellung und Verarbeitung von Fließkommazahlen in Rechnern. 
Angelehnt an das Prinzip der wissenschaftlichen Notation von Dezimalzahlen, übertragen auf das Binärsystem, definiert er eine Fließkommazahl durch durch ein Vorzeichen, einen Exponenten und eine Mantisse:

```
(-1)^Sign * 2^(Exponent-Bias) * (1,Mantissenbits)
```

Verglichen mit Festkommazahlen lassen sich weitaus größere und kleinere Werte platzsparend abbilden, allerdings in Teilen nur genähert.
Die Anzahl der Exponentenbits, welche den darstellbaren Wertebereich beeinflussen, und der Mantissenbits, welche die Genauigkeit bezogen auf Nackommastellen bestimmen, sind in der FPU variabel. Die default Werte sind wie im IEE-754 Single-Precision Standard für 32 Bit Fließkommazahlen 8 Exponenten- und 23 Mantissenbits. 
Die Handhabung von Sonderwerten wie Not-a-Number (NAN) und Infinity, sowie Rundungsmodi und Status-Flags sind auch definiert.
Unsere technische Umsetzung erfüllt diese Vorgaben, sowie die der Aufgabenstellung.

**FPU Implementierung**
!FlagExplanations
!Testing
!FloatingPointExtension

Unterstützt werden 6 Operationen: Addition, Subtraktion, Multiplikation, Min, Max, und FMA, welche eine Multiplikation des zweiten und dritten gegebenen Operanden, und Addition des Produkts auf den ersten Operanden, ohne Zwischenrundung, in einem Taktzyklus berechnet. 
Die FMA Multiplikation unterscheidet sich von der normalen, da das Produkt nicht auf die Datenbreite der Operanden gekürzt wird, sondern in größerer Datenbreite für die Addition weiterverwendet wird.
Erst nach der Addition wird die Summe auf die entsprechende Operandengröße angepasst und gerundet, eine Verringerung von Rundungsfehlern, welche neben des Ersparnisses zusätzlicher Read-Write Operationen, verglichen mit seperater Multiplikation und Addition, ein Vorteil der FMA ist. 
Die Statusflags "Sign", "Zero", "NAN", "Overflow", "Underflow", und "Inexact", werden pro Operation dem Standard entsprechend gesetzt.
Die operative Funktionalität der FPU ist in einem System-C Modul geschrieben, welches die Submodule "MinMax" (Takeru), "FMA" (Valentin), "Mul" und "AddSub" (Kai) einbindet. Die Submodule und deren Implementierung sind in entsprechenden HPP Dateien im include Ordner des Projekts definiert.
Zusätzlich stellt die FPU Hilfsmethoden bereit, um +/-Infinity, sowie die unter den gegebenen Größenparametern minimalen und maximalen darstellbaren Werte zurückzugeben (Imp. T).

**Das Rahmenprogramm**
! Makefile, Ordnerstruktur, Imp. K

Die FPU wird über ein Rahmenprogramm, geschrieben in C, gesteuert, welches Operationen aus einer Nutzer bestimmten CSV Datei (Imp. T und K), und Kommandozeilenparameter einliest.
Die Angabe des Eingabedateipfades ist Voraussetzung, weitere Optionen sind Rundungsmodus, Simulationszyklenanzahl, die Anzahl von Exponenten- und Mantissenbits, und der Pfad zu einer Tracefile (Imp. V).
Nach der Übersetzung der Eingabedatei in eine entsprechende Liste von Request structs, wird die Simulation gestartet (Imp. K und T). 
Die Requests werden in einer C++ Funktion run_simulation() sequenziell abgearbeitet.
Die FPU aktiviert per Enable Signal nur das jeweils benötigte Untermodul, vom selben Modul werden Operationsergebnis und Status Flags ausgelesen, wobei die Flags in einem Result structs gezählt werden.
Am Ende der Simulation wird dieser Result struct auf der Kommandozeile angezeigt (Imp. K).

**Literaturrecherche: FMA**
! Inv Square Root

FMA kombiniert Multipliktion und Addition in einem Taktuzyklus, ohne Zwischenrundung.
Verbessert werden hierdurch die numerische Genauigkeit, durch minimierte Rundungsfehler, und Rechenleistung, durch minimierte Speicherzugriffe.
Ein zentrales Einsatzgebiet ist die Verarbeitung von Eingaben in neuronalen Netzen. 
Viele Neuron Berechnungen folgen dem Schema, welches ersichtlich einer FMA Operation entspricht: 
```
Neuron Output = Bias + (Weight x Input Signal) 
```
Die Beliebtheit der FMA Operation für Genauigkeit und Geschwindigkeit in Bereichen der Künstlichen Intelligenz ist dadurch begründet.
Jedoch ist FMA auch in anderen Bereichen essenziell, meist dort, wo große Datenmengen in SIMD-Strukturen (Single Instruction, Multiple Data), wie in Grafikprozessoren, bearbeitet werden. Beispiele hierfür sind:

- Bildverarbeitung, Computervision, 3D-Rendering in Grafikprozessoren
- Wissenschaftliche Simulationen: Wettermodelle, Strömungssimulationen
- Signalverarbeitung: Audio-, Radar- oder Videotechnik

Dort, wo Daten in Matrix- oder Vektoroperationen bearbeitet werden können, wirken die Stärken von FMA am besten. 
Viele moderne GPU-Instruktionssätze profitieren so viel von FMA, dass Addition und Multiplikation als FMA umgesetzt werden, wobei unbenötigte Operanden durch Identitätselemente ersetzt werden. 
Diese Mehrzahl an Vorteilen ist der Grund, weshalb FMA die rechnerische Grundlage für viele Hochleistungsanwendungen bildet. 

**Evaluation der FPU**

Um den Genauigkeitsvorteil des FMA Submoduls der FPU gegenüber einer sequenziellen Ausführung von Multiplikation und Addition zu zeigen, wird in der Abschlusspräsentation gezeigt wie oft in einem neuronalen Netz fälschlicherweise Neuronen, aufgrund von inexakten Berechnungen, geschaltet werden.

**Fazit**

Die Implementierung einer modularen FPU mit FMA Submodul ermöglichte uns, ein tiefes Verständnis von Fließkomma-Arithmetik und Darstellung in Computern zu erlangen. 
Durch den Fokus auf Korrektheit und Modularität konnten wir ein Prgramm entwickeln, welches akurat und benutzerfreundlich ist.
Spannende nächste Schritte wären die Unterstützung von spezifischen Fließkomma Registern, wie man sie in einigen Prozessoren finden kann, oder die Integration der FPU in den TinyRISC-Prozessor aus den Hausaufgaben.

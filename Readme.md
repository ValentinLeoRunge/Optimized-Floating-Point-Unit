# Team T064 Projektbericht: Floating Point Unit with FMA
Fließkommazahlen und ihre Verarbeitung sind essenziell für viele rechenintensive Anwendungen, die unabdingbar für einen Großteil der heutigen IT-Infrastruktur sind. Im Rahmen dieses Projekts wurde eine modulare Floating-Point Unit (FPU), für 32 Bit breite Register,  mit integrierter Fused-Multiply-Add (FMA) Funktionalität entwickelt. Die Implementierung der FPU und des begleitenden Rahmenprogramms wird, in Kombination des verwendeten Fließkommaformats, im Folgenden erläutert. Anschließend wird die FMA-Operation, ihre Anwendungen und Stärken, und ihre Rolle in praxisrelevanten Anwendungen beschrieben. Zuletzt wird unsere FPU anhand der Genauigkeit ihrer FMA Operation im Kontext eines neuronalen Netzwerks evaluiert, um ihre Leistungsfähigkeit einzuordnen.

**Das FLoating Point Format - IEEE 754 (2019)**

IEEE 754 ist ein etablierter Standard zur Darstellung von Fließkommazahlen in Computern. 
Er basiert auf dem Prinzip der wissenschaftlichen Notation, übertragen auf das Binärsystem. 
Eine Fließkommazahl wird wie folgt durch ein Vorzeichen, einen Exponenten und eine Mantisse definiert:
(-1)^sign * 2^(Exponent - Bias) * (1.Mantissenbits).
Verglichen mit Festkommazahlen lassen sich weitaus größere und kleinere Werte platzsparend abbilden, allerdings oft nur näherungsweise. 
Die Anzahl der Exponentenbits bestimmt den darstellbaren Wertebereich, die der Mantissenbits die Genauigkeit in Bezug auf Stellen. 
Diese Anzahlen sind in unserer FPU begrenzt variabel, der IEEE 754 Standard für 32 Bit Register, genannt Single Precision, verwendet 8 Exponenten- und 23 Mantissenbits. 
Außerdem sind die Handhabung von Sonderwerten wie Not-a-Number und Infinity, sowie Rundungsmodi und Status-Flags definiert.
Unsere technische Umsetzung erfüllt diese Vorgaben, sowie die der Aufgabenstellung.

**Implementierung der FPU**

Unterstützt werden 6 Operationen: Addition, Subtraktion, Multiplikation, Min, Max, und FMA, welche eine Multiplikation und Addition ohne Zwischenrundung in einem Taktzyklus durchführt.
Die Statusflags "Sign", "Zero", "NaN", "Overflow", "Underflow", und "Inexact", werden pro Operation dem Standard entsprechend gesetzt.
Die operative Funktionalität der FPU ist in die Submodule "MinMax" (Implementierung T), "FMA" (Imp. V), "Mul" und "AddSub" (Imp. K). 
Zusätzlich stellt die FPU Hilfsmethoden bereit, um +/-Infinity, sowie die unter den gegebenen Größenparametern minimalen und maximalen darstellbaren Werte zurückzugeben (Imp. T).

**Das Rahmenprogramm**

Die FPU wird über ein Rahmenprogramm gesteuert, welches Operationen aus einer Nutzer bestimmten CSV Datei (Imp. T und K), und Kommandozeilenparameter einliest.
Die Angabe des Eingabedateipfades ist Voraussetzung, weitere Optionen sind Rundungsmodus, Simulationszyklenanzahl, die Anzahl von Exponenten- und Mantissenbits, und der Pfad zu einer Tracefile (Imp. V).
Nach der Übersetzung der Eingabedatei in eine entsprechende Liste von Request structs, wird die Simulation gestartet (Imp. K und T). 
Die Requests werden sequenziell abgearbeitet, die FPU aktiviert per Enable Signal nur das jeweils benötigte Untermodul, vom selben Modul werden Operationsergebnis und Status Flags ausgelesen, wobei die Flags in einem Result structs gezählt werden.
Am Ende der Simulation wird dieser Result struct auf der Kommandozeile angezeigt (Imp. K).

**Literaturrecherche: FMA**

FMA kombiniert Multipliktion und Addition in einem Taktuzyklus, ohne Zwischenrundung.
Verbessert werden hierdurch die numerische Genauigkeit, durch minimierte Rundungsfehler, und Rechenleistung, durch minimierte Speicherzugriffe.
Ein zentrales Einsatzgebiet ist die Verarbeitung von Eingaben in neuronalen Netzen. 
Viele Neuron Berechnungen folgen dem Schema: output = bias + (weight x input), was ersichtlich einer FMA Operatio entspricht. 
Die Beliebtheit der FMA Operation für Genauigkeit und Geschwindigkeit in Bereichen der Künstlichen Intelligenz ist dadurch begründet.
Jedoch ist FMA auch in anderen Bereichen essenziell, meist dort, wo große Datenmengen in SIMD-Strukturen (Single Instruction, Multiple Data) bearbeitet werden. Beispiele hierfür sind:

- Grafikprozessoren: Bei Bildverarbeitung, Computervision, oder 3D-Rendering
- Wissenschaftliche Simulationen: Wettermodelle, oder Strömungssimulationen
- Signalverarbeitung: Audio-, Radar- oder Videotechnik

Dort, wo Daten in Matrix- oder Vektoroperationen bearbeitet werden können, wirken die Stärken von FMA am besten. 
Viele moderne GPU-Instruktionssätze profitieren so viel von FMA, dass Addition und Multiplikation als FMA umgesetzt werden, wobei unbenötigte Operanden durch Identitätselemente ersetzt werden. 
Diese Mehrzahl an Vorteilen ist der Grund, weshalb FMA die rechnerische Grundlage für viele Hochleistungsanwendungen bildet. 

**Evaluation anhand einer Metrik**
Um den Vorteil der FMA gegenüber einer sequenziellen Ausführung von FMUL und FADD zu zeigen, haben wir uns entschieden, den Rundungsfehler in Matlab zu plotten. 

**Fazit**
Die Implementierung einer modularen Floating-Point-Unit mit FMA-Funktionalität ermöglichte uns nicht nur ein tieferes Verständnis der IEEE 754 Arithmetik, sondern auch der Herausforderungen bei präziser Gleitkomma-Berechnung. Durch den Fokus auf Korrektheit, Modularität und Erweiterbarkeit konnten wir ein System entwickeln, das flexibel, konfigurierbar, benutzerfreundlich und leicht integrierbar ist.

Spannende nächste Schritte wären die Erweiterung auf Double Precision oder die vollständige Integration in den TinyRISC-Prozessor mit Steuerlogik auf Befehlsebene.

Einige dieser Fälle erfordern besondere Aufmerksamkeit:
Die FMA-Operation ist eine ternäre Berechnung, bei der Multiplikation und Addition in einem einzigen Taktzyklus durchgeführt werden, ohne Zwischenergebnis-Rundung. An späterer Stelle wird die Operation ausführlicher erläutert. 
Ein Underflow tritt auf, wenn ein Ergebnis näher an 0 liegt, als durch das gewählte Format darstellbar ist. Die Zahl wird dann auf 0 gesetzt, obwohl dies eigentlich nicht der Fall ist. 
Die Inexact Flag signalisiert einen Rundungsfehler, etwa bei der Darstellung irrationaler Zahlen ins Binärsystem, deren Darstellungen zwangsläufig ungenau ist. 

**Architektur und Implementierung** (183)
Die Floating-Point-Unit (FPU) wurde modular aufgebaut und wird über ein C-Rahmenprogramm gesteuert. Nutzer definieren Operationen in einer .csv Datei im Format "opcode, operand1, operand2, operand3 (falls FMA)" und übergeben diese beim Programmaufruf als Argument. Optional lassen sich Exponenten- und Mantissenlänge angeben, deren Summe 31 ergeben muss (Valentin).

Nach dem Einlesen wird jede Zeile in ein Request-Struct übersetzt, das die gewählte Operation sowie die Operanden enthält (Takeru). Di*e Simulation, das Makefile und die Ordnerstruktur wurden von Kai erstellt. Nach erfolgreichem Einlesen startet die SystemC-Simulation automatisch.

Die Requests werden nacheinander verarbeitet: Die FPU agiert als Router und delegiert die jeweilige Anfrage an das passende Untermodul. Alle Submodule werden zu Beginn instanziiert, aber nur bei Bedarf aktiviert (mittels Enable-Signal). Die Aufteilung erfolgte wie folgt:


- Add/Sub (Kai)
- Mul (Kai)
- Min/Max (Takeru)
- FMA (Valentin)

Die Ergebnisse werden anschließend auf der Konsole ausgegeben und die Status-Flags werden in einem Results-Struct gespeichert. 

Zusätzlich stell die FPU vier geforderte Hilfsmethoden bereit, die +INF, -INF, sowie den maximalen und minimalen darstellbaren Wert zurückgeben (Takeru, FPU_Utils.hpp). 

Ein optionaler CLI-Parameter erlaubt die Auswahl eines Rundungsmodus (IEEE 754).

**Beschreibung des FMA moduls (Valentin)**:
Fused Multiply-Add (FMA) berechnet die beiden Operationen Multiplikation und Addition innerhalb eines einzigen Taktzyklus. Die Implementierung erfolgt mithilfe des Submoduls FPU_FusedMultiplyAdd_submodule.hpp. 

Die letzten beiden übergebenen Operanden werden dabei zunächst multipliziert und, anschließend wird das Ergebnis mit dem ersten Operanden addiert.

Die Multiplikation unterscheidet sich von einer klassischen Gleitkomma-Multiplikation insofern, als das Produkt der übergebenen Mantissen nicht sofort auf die ursprüngliche Mantissenbreite gekürzt wird. Stattdessen wird das Produkt in doppelter Mantissenlänge weiterverwendet.

Erst nach der Addition erfolgt die Normalisierung und Rundung der Ergebnis-Mantisse auf die vorgegebene Breite. Dabei kann es, je nach Bitbesetzung, zu Informationsverlust durch Rundung kommen.

Der zentrale Vorteil von FMA besteht darin, dass nur einmal am Ende gerundet wird. Würde man Multiplikation und Addition getrennt in je einem Taktyklus durchführen, müsste bereits nach der ersten Operation gerundet werden, was insgesamt zu einem größeren Genauigkeitsverlust führen kann.

**Vorteile von FMA und einsatzbereich (Takeru)**:

Das Fused-Multiply-Add (FMA) ist eine ternäre Operation, die drei Operanden verarbeitet: Sie multipliziert zwei Werte b x c und addiert anschließend einen dritten Wert a, alles in einem einzigen Rechenschritt, ohne Zwischenrundung. 

Gerade in der Verarbeitung neuronaler Netze ist diese Operation essenziell. Dort werden Matrix-Vektor-Multiplikationen ausgeführt, z.B. zur Berechnung der Gewichtung jeder Neuron-Verbindung. Diese Rechenmuster entsprechen exakt dem FMA-Schema: 

output = bias + (weight x input)

FMA bringt dabei zwei entscheidende Vorteile: 

1. Performance:
    Durch eine Aufteilung in zwei Operationen (Multiplikation, dann Addition), werden mehr CPU-Takte benötigt. Da das Zwischenergebnis nach jedem Takt gespeichert werden muss, entstehen zusätzliche Register- und Speicherzugriffe, was die Verarbeitung erheblich verlangsamt. FMA reduziert diesen Aufwand auf einen einzigen Takt. 

2. Numerische Genauigkeit:
    Im Fall einer getrennten Ausführung der Multiplikation und Addition wird bereits nach der Multiplikation das Ergebnis gerundet. Daraufhin wird das Ergebnis nach der Addition erneut gerundet. Dies führt zu kumulativen Rundungsfehlern, die sich besonders in tiefen neuronalen Nnetzen stark auswirken können. Da FMA die Rundung erst ganz am Ende durchführt, können genauere Ergebnisse erziehlt werden. 
    
**Einsatzbereich**
Aufgrund dieser Vorteile ist FMA überall dort von Nutzen, wo viele Multiplikationen und Additionen eng gekoppelt sind, insbesondere in Matrix-Vektor- oder Matrix-Matrix-Multiplikationen. 

Ein zentrales Einsatzgebiet sind Grafikprozessoren (GPUs). Diese verfügen über hunderte bis tausende SIMD (Single Instruction, Multiple Data) Kerne, die gleichzeitig identische Operationen auf unterschiedlichen Daten ausführen. Gerade für 3d-Modelle in der Computergrafik oder für die Bildverarbeitung lassen sich viele Rechenschritte als Matrixoperationen darstellen, was ideal für FMA ist. 
FMA eignet sich also hervorragend für die Verarbeitung großer Datenströme, wie in der Signalverarbeitung, in wissenschaftlichen Simulationen, in der Computergrafik oder im Machine Learning Bereich.

# Auch dass viele moderne GPUs oder ähnliche recheneinheiten, nur fma unterstützen, und für add und mul einfach leere werte setzen. von daher ist wichtig dass fma, addsub, und mul gleich funktionieren.  
# Metrik und Einbinden 

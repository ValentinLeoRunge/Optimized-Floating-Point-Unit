Team T064 final project: Floating Point Unit with FMA.

Hier soll der Bericht rein afaik - Kai

**Einleitung** (84)
Fließkommazahlen und ihre Verarbeitung sind essenziell für viele rechenintensive Anwendungen, die sich heute kaum noch aus unserem Leben herausdenken lassen. Im Rahmen dieses Projekts wurde daher eine modulare Floating-Point Unit (FPU) mit intergrierter FMA-Funktionalität entwickelt. Der Aufbau der FPU und des begleitenden Rahmenprogramms wird im Folgenden erläutert. Anschließend folgt eine Einordnung der FMA-Operation, ihrer Bedeutung in aktuellen Rechnerarchitekturen und ihrer Rolle in praxisrelevanten Anwendungen. Abschließend wird unsere FPU anhand geeigneter Metriken evaluiert und mit realen Floating-Point Units verglichen, um ihre Leistungsfähigkeit realistisch einzuordnen.

**Erklärung von IEEE 754** (123)
IEEE 754 ist der etablierte Standard zur Darstellung von Fließkommazahlen in Computern. Er basiert auf dem Prinzip der wissenschaftlichen Notation, überträgt dieses jedoch auf das Binärsystem: Eine Zahl wird dargestellt durch ein Vorzeichen (Sign), einen Exponenten und eine Mantisse in der Form:

(-1)^sign * 2^(Exponent - Bias) * (1.Mantissenbits)

Im Vergleich zu Festkommazahlen lassen sich damit sehr große und sehr kleine Werte platzsparend abbilden, allerdings nur näherungsweise, was zu Rundungsfehlern führen kann. Die Anzahl der Exponentenbits bestimmt den darstellbaren Wertebereich, die Anzahl der Mantissenbits die Genauigkeit in Bezug auf Stellen. Standardmäßig sind für das Vorzeichen 1 bit, den Exponenten 8 bit und für die Mantisse 23 bits vorgeschrieben, allerdings ist die Anzahl der Exponenten- und Mantissenbits in unserer FPU gemäß der Aufgabenstellung variabel.

Der Standard definiert außerdem die Handhabung von Sonderfällen wie NaN, +-Unendlich und 0 sowie zulässige Operationen, Rundungsmodi und Status-Flags. 

Auf dieser Grundlage basiert auch die technische Umsetzung unserer Module:


**Überblick und Architektur der Floating-Point-Unit (FPU)** (229)
Die FPU wurde gemäß IEEE 754 als modulares SystemC-Modul implementiert. Sie unterstützt sechs Operationen: 

- FADD (8): f1 + f2
- FSUB (9): f1 - f2
- FMUL (10): f1 * f2
- FMIN (13): min(f1, f2)
- FMAX (14): max(f1, f2)
- FMA (Fused Multiply-Add)(15): f3 + (f1 * f2) in einem Taktzyklus ohne Zwischenrundung

Zu jeder Operation werden Status-Flags gesetzt: 
- Sign
- Zero
- NaN
- Overflow
- Underflow
- Inexact

Underflow signalisiert, dass das Ergebnis näher an 0 liegt, als darstellbar ist. Inexact weist auf Rundungsfehler hin, beispielsweise bei der Darstellung von Brüchen wie 1/3.

Die FPU wird über ein Rahmenprogramm gesteuert. Nutzer definieren Operationen in einer .csv-Datei und übergeben sie per Kommandozeilenargument. Optional können auch Mantissen- und Exponentengröße (sofern Summe = 31) sowie der Rundungsmodus angegeben werden (Valentin).

Nach dem Einlesen wird jede Zeile in ein Request-Struct übersetzt (Takeru) und die Simulation wird gestartet (Kai). Die Requests werden sequenziell abgearbeitet: Die FPU agiert als Router und aktiviert per Enable-Signal nur das jeweils benötigte Untermodul (Kai). 

Die Unterteilung ist wie folgt strukturiert, um Redundanz zu vermeiden:

- Add/Sub (Kai)
- Mul (Kai)
- Min/Max (Takeru)
- FMA (Valentin)

Die Ergebnisse werden ausgegeben, Status-Flags im Result-Struct gespeichert. 

Zusätzlich stellt die FPU Hilfsmethoden bereit, um +-INF, sowie die unter den gegebenen Größenparametern minimalen und maximalen darstellbaren Werte zurückzugeben (Takeru, FPU_Utils.hpp).

**Vorteile und Einsatz von FMA - Literaturrecherche**

Die Fused Multiply-Add (FMA) Operation kombiniert Multipliktion und Addition zu einem einzigen Rechenschritt, ohne Zwischenrundung. Das verbessert sowohl die numerische Genauigkeit als auch die Rechenleistung, da Speicherzugriffe und Rundungsfehler minimiert werden.

Ein zentrales Einsatzgebiet ist die Verarbeitung neuronaler Netze. Dort folgt nahezu jede Neuron-Berechnung dem Schema:

ouput = bias + (weight x input)

Dies entspricht exakt einer FMA. In tiefen Netzwerken kann FMA die Genauigkeit deutlich verbessern, da Rundungsfehler nicht kumulativ auftreten. 

Auch in anderen Bereichen ist FMA essenziell, insbesondere dort, wo große Datenmengen in paralleler SIMD-Struktur (Single Instruction, Multiple Data) auftreten. Typische Beispiele sind:

- Grafikprozessoren (GPUs): Bei Bildverarbeitung, Computervision, 3D-Rendering
- Wissenschaftliche Simulationen: Wettermodelle, Strömungssimulationen
- Signalverarbeitung: z.B. in Audio-, Radar- oder Videotechnik

Allen Anwendungen gemeinsam ist: Daten lassen sich als Matrix- odr Vektoroperationen darstellen, Rechenmuster, die stark von FMA profitieren. 

Moderne GPU-Instruktionssätze optimieren FMA zusätzlich: Selbst einfache Operationen wie FADD oder FMUL werden intern als FMA umgesetzt, wobei unbenötigte Operanden durch Identitätselemente ersetzt werden (beispielsweise a + (b x 1) oder 0 + (a x b)). Dadurch kann hardware gezielter optimiert und parallele Ausführung effizienter gestaltet werden. 

FMA ist somit nicht nur schneller, sondern bildet die rechnerische Grundlage für viele Hochleistungsanwendungen. 

**Evaluation anhand einer Metrik**
Um den Vorteil der FMA gegenüber einer sequenziellen Ausführung von FMUL und FADD zu zeigen, haben wir uns entschieden, den Rundungsfehler in Matlab zu plotten. 

**Fazit**
Die Implementierung einer modularen Floating-Point-Unit mit FMA-Funktionalität ermöglichte uns nicht nur ein tieferes Verständnis der IEEE 754 Arithmetik, sondern auch der Herausforderungen bei präziser Gleitkomma-Berechnung. Durch den Fokus auf Korrektheit, Modularität und Erweiterbarkeit konnten wir ein System entwickeln, das flexibel, konfigurierbar, benutzerfreundlich und leicht integrierbar ist.

Spannende nächste Schritte wären die Erweiterung auf Double Precision oder die vollständige Integration in den TinyRISC-Prozessor mit Steuerlogik auf Befehlsebene.
 

<>------------------------------------------------------------<>

## was noch fehlt: wie anbinden an tinyrisc, evaluation anhand metrik tatsächliche werte

## Ich präsentiere euch morgen nochmal die ergebnisse der literaturrecherche und wie die struktur des berichts aussehen sollte. nachdem ich die teile geschrieben habe, ist mir aufgefallen, dass die aktuelle reihenfolge der teile nicht so viel sinn ergibt. darum kümmere ich mich aber, keine sorge.

## Danke, ich hab auch noch paar erwähenenswerte dinge. Zum einen, dass IEEE 754 viele Zahlen in geringem Platz darstellen kann. Auch der Vergleich mit wissenschaftlicher notation, der das Verständnis erleichtert sollte irgendwo erwähnt werden. Auch dass viele moderne GPUs oder ähnliche recheneinheiten, nur fma unterstützen, und für add und mul einfach leere werte setzen. von daher ist wichtig dass fma, addsub, und mul gleich funktionieren.  


**Überblick über die Floating-Point-Unit (FPU) und das zugehörige Rahmenprogramm** (208)
Gemäß IEEE 754 und der Aufgabenstellung unterstützt das Modul folgende Operationen mit Opcodes:
8. FADD: Addition zweier Fließkommazahlen (f1 + f2)
9. FSUB: Subtraktion (f1 - f2)
10. FMUL: Multiplikation (f1 * f2)
13. FMIN: Minimum von f1 und f2
14. FMAX: Maximum von f1 und f2
15. FMA: Fused Multiply-Add (f3 + (f1 * f2)) in einem Schritt

Zusätzlich werden bei jeder Berechnung die folgenden Status-Flags gesetzt:
- Sign: Ergebnis ist negativ oder -0
- Zero: Ergebnis ist exakt 0
- NaN: Ergebnis ist undefiniert (Inf / 0, 0 * NaN, ...)
- Overflow: Ergebnis übersteigt den darstellbaren Bereich
- Underflow: Ergebnis liegt betragsmäßig unterhalb der
darstellbaren Grenze
- Inexact: Ergebnis musste gerundet werden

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
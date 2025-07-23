Team T064 final project: Floating Point Unit with FMA.

Hier soll der Bericht rein afaik - Kai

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

**Einleitung**
Fließkommazahlen und ihre Verarbeitung sind essenziell für viele rechenintensive Anwendungen, die sich heute kaum noch aus unserem Leben herausdenken lassen. Im Rahmen dieses Projekts wurde daher eine modulare Floating-Point Unit (FPU) mit intergrierter FMA-Funktionalität entwickelt. Der Aufbau der FPU und des begleitenden Rahmenprogramms wird im Folgenden erläutert. Anschließend folgt eine Einordnung der FMA-Operation, ihrer Bedeutung in aktuellen Rechnerarchitekturen und ihrer Rolle in praxisrelevanten Anwendungen. Abschließend wird unsere FPU anhand geeigneter Metriken evaluiert und mit realen Floating-Point Units verglichen, um ihre Leistungsfähigkeit realistisch einzuordnen.

**Arbeitsteilung** habe ich bewusst noch nicht geschrieben

## Ich präsentiere euch morgen nochmal die ergebnisse der literaturrecherche und wie die struktur des berichts aussehen sollte. nachdem ich die teile geschrieben habe, ist mir aufgefallen, dass die aktuelle reihenfolge der teile nicht so viel sinn ergibt. darum kümmere ich mich aber, keine sorge.

## Danke, ich hab auch noch paar erwähenenswerte dinge. Zum einen, dass IEEE 754 viele Zahlen in geringem Platz darstellen kann. Auch der Vergleich mit wissenschaftlicher notation, der das Verständnis erleichtert sollte irgendwo erwähnt werden. Auch dass viele moderne GPUs oder ähnliche recheneinheiten, nur fma unterstützen, und für add und mul einfach leere werte setzen. von daher ist wichtig dass fma, addsub, und mul gleich funktionieren.  

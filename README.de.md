# M3 Energie

Die Energie des Hauses auf einen Blick auf einem Tessera-Bildschirm, im Material-3-Stil der anderen M3-Kacheln. Eine
Reihe aus drei:

- **Solaranlage**: was sie gerade erzeugt, in kW.
- **Akku**: was er gerade hält, in kWh, und sein Ladestand in %.
- **Haus**: was es gerade verbraucht, in kW.

Jedes steht in einem runden Feld in eigener Farbe: Bernstein für die Sonne, Grün für den Akku, Blau für das Haus. Auf
einer breiten Kachel stehen die Zahlen neben den Symbolen, auf einer schmalen darunter.

## Einrichten

1. Das Plugin in Tessera einem Bildschirm hinzufügen. Der Bildschirm wird einmal neu gebaut.
2. Unter Layout die Kachel **Energie** aus der Gruppe Plugins der Bibliothek platzieren. Sie nimmt 1x1 bis 4x2; ab 2x1 liest sie sich am besten.
3. Im Inspektor **Solarleistung**, **Akku-Energie**, **Akkustand** und **Hausverbrauch** wählen. Was fehlt, bleibt
   leer: Sein Feld zeigt einen Strich.

## Gut zu wissen

- Leistungssensoren dürfen W oder kW liefern, die Akku-Energie Wh oder kWh: Die Kachel liest die Einheit und zeigt kW
  und kWh.
- Ein nicht verfügbarer Sensor zeigt einen Strich.

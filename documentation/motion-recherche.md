# Motion-Recherche: Spiele und Bewegungssteuerung

Zurück zur [Übersicht](index.md).

**Stand:** 2026-12-01

**Ziel:** Spielideen für das vorhandene Pixelboard bewerten und einen ersten, mit dem Joystick umsetzbaren Prototypen festlegen. Der Code-Prototyp baut erfolgreich und wurde auf den ESP32 an COM5 geladen; die LED-Anzeige und Spielsteuerung wurden noch nicht visuell geprüft. Zusatzsensoren wurden nicht angeschlossen.

## 1. Ausgangslage

Das aktuelle Projekt verwendet einen ESP32 im Arduino-Framework, zwei WS2812-Panels mit zusammen 32 × 16 Pixeln und einen analogen Joystick. Die Klasse `Pixelboard` stellt die Panels als gemeinsame Fläche dar. `Joystick` liefert die Rohwerte der X-/Y-Achse und meldet kurze Tastendrücke. In Snake werden die Joystickwerte bereits in einem Taster-Task etwa alle 10 ms eingelesen; der Spiel-Task zeichnet die Anzeige.

| Funktion | Vorhandener Anschluss / Projektstand |
|---|---|
| Oberes Panel | GPIO 25 |
| Unteres Panel | GPIO 26 |
| Joystick-Taster | GPIO 14, `INPUT_PULLUP` |
| Joystick X | GPIO 34, ADC1 |
| Joystick Y | GPIO 35, ADC1 |
| Bildschirm | 32 × 16 Pixel, Koordinatenursprung oben links |
| Programmstruktur | PlatformIO, getrennte Umgebungen für Aufgabe 1–3; FreeRTOS-Tasks in Snake |

Beim vorhandenen Joystick liegt die Ruhelage laut bisheriger Projektdokumentation ungefähr bei 1800–2000 von 0–4095. Die Werte hängen vom konkreten Modul ab. Vor einer Spielsteuerung müssen sie am eigenen Aufbau gemessen und die Totzone angepasst werden. GPIO 34 und 35 sind beim klassischen ESP32 Eingänge ohne interne Pull-up-/Pull-down-Widerstände; sie passen für die analogen Achsen, aber nicht für zusätzliche Taster. [Espressif ESP32-Datenblatt](https://documentation.espressif.com/esp32_datasheet_en.pdf)

## 2. Spielideen im Vergleich

| Idee | Joystick-Steuerung | Zusatzhardware | Aufwand | Einschätzung |
|---|---|---|---|---|
| **Pixel-Kegeln / Bowling** | X zielt auf eine Bahnposition; Y bestimmt Wurfstärke; Druck löst den Wurf aus | Keine | Mittel | Bester erster Prototyp: alle Eingaben sind mit dem vorhandenen Joystick möglich, und die Wurf- und Trefferanimation ist auf 32 × 16 gut sichtbar. |
| **Schlag- oder Slap-Animation** | X/Y wählen Richtung; schnelle Stickbewegung oder Tastendruck löst Schlag aus | Optional Beschleunigungssensor | Mittel bis hoch | Gute Motion-Demo. Nur mit Joystick-Tastensteuerung ist es ein Richtungs-/Aktionsspiel, noch keine echte Bewegungserkennung. |
| **Reaktionsspiel „Ziel treffen“** | Stick schnell zum aufleuchtenden Ziel bewegen, Druck bestätigt | Keine | Niedrig bis mittel | Sehr geeignet, um Joystick-Totzone, Reaktionszeit und Punktestand zuerst zu testen. |
| **Pixel-Pong** | X/Y verschieben Schläger; Taster startet Runde | Keine | Mittel | Bekanntes Spiel, aber die freie Bewegung der zwei Schläger ist mit einem Joystick schwieriger; ein zweiter Spieler braucht weitere Eingabe. |
| **Basketball-/Zielwurf** | X zielt, Y lädt Wurfstärke, Druck wirft | Keine; optional Summer | Mittel | Ähnliche Eingaben wie Bowling, mit Bogenflug statt rollendem Ball. |
| **Neigungs-Labyrinth** | Board oder Handgerät kippen, Kugel folgt Beschleunigung | 3-Achsen-Beschleunigungssensor | Hoch | Echte Bewegungssteuerung, benötigt Sensor, Filterung und Kalibrierung. |

### Empfehlung

Zuerst **Pixel-Kegeln mit dem vorhandenen Joystick** umsetzen. Das ist eine Bewertung für den Umfang dieses Projekts: Damit lässt sich die komplette Spielschleife ohne Einkauf und ohne Änderungen an der Verdrahtung erproben: zielen, Stärke einstellen, werfen, Pins umstoßen, Treffer anzeigen und nächste Runde starten. Danach kann man eine Beschleunigungssteuerung als eigene Erweiterung untersuchen.

Ein erster Software-Prototyp liegt in [`src/aufgabe4/main.cpp`](../src/aufgabe4/main.cpp) und wird mit `env:aufgabe4` ausgewählt. X stellt die Zielzeile ein, Y wählt eine von vier Wurfstärken, ein kurzer Druck wirft. Der Code zeichnet Bahn, Zielmarkierung, Ball, zehn Kegel, Trefferblinken, Frame-/Wurfmarker und einen Gesamtpunktestand. Eine Partie hat fünf Frames und bis zu zwei Würfe pro Frame; umgeworfene Kegel bleiben für den zweiten Wurf liegen. Die Trefferregel ist deterministisch und absichtlich einfach. Der Punktestand zählt getroffene Kegel ohne die offiziellen Strike-/Spare-Boni, damit sich Steuerung und Anzeige zunächst unabhängig von Zufall und komplexer Wertung untersuchen lassen. Die LED-Leiste zeigt bis zu 32 Punkte; die genaue Summe steht im Serial Monitor.

Für eine Schlaganimation sollte der erste Schritt eine reine Bildschirmanimation sein: Der Joystick wählt die Richtung, der Taster löst eine kurze Folge aus Vorbewegung, Trefferblitz und Rückkehr in die Ausgangslage aus. Erst wenn das Spiel damit funktioniert, lohnt ein Beschleunigungssensor, der eine tatsächliche Wisch- oder Schlagbewegung erkennt.

## 3. Bedienkonzept für Pixel-Kegeln

Das Spielfeld wird quer gezeichnet: Der Spieler startet links, die Kegel stehen rechts. Die 32 × 16 Fläche reicht für eine kurze Bahn und eine kleine Kegelpyramide; sie bildet keine maßstabgetreue Bowlingbahn ab. Das Spiel soll eine gut erkennbare Pixel-Animation liefern, keine realistische Simulation.

1. **Zielen:** X verschiebt die Zielzeile auf der Bahn. Eine Markierung zeigt den Zielpunkt.
2. **Stärke einstellen:** Y wird nach Kalibrierung auf eine begrenzte Wurfgeschwindigkeit abgebildet. Eine kleine Anzeige zeigt die Stärke.
3. **Werfen:** Ein kurzer Druck auf den Joystick-Taster startet den Wurf.
4. **Animation:** Der Ball bewegt sich in mehreren zeitgesteuerten Schritten nach rechts. Bei den Kegeln wird anhand der Abweichung vom Ziel bestimmt, wie viele umfallen.
5. **Ergebnis:** Getroffene Kegel blinken oder kippen in einer kurzen Animation um; anschließend werden Punkte und verbleibende Kegel angezeigt.
6. **Frame und Neustart:** Nach dem ersten Wurf bleiben umgeworfene Kegel liegen. Ein kurzer Druck startet den zweiten Wurf; nach zwei Würfen oder einem Strike beginnt der nächste Frame. Der Prototyp spielt fünf Frames und zählt nur die getroffenen Kegel, ohne offizielle Bonuswertung. Nach dem letzten Frame startet ein kurzer Druck eine neue Partie.

Eine einfache Trefferregel für den ersten Prototyp: Jeder Kegel hat eine feste Koordinate. Je näher der Zielpunkt an der Mitte der Kegelpyramide liegt und je höher die Stärke ist, desto größer wird der Trefferbereich. Ein Zufallsfaktor kann später ergänzt werden, sollte aber anfangs ausgeschaltet bleiben, damit Fehler reproduzierbar sind.

## 4. Hardwarebedarf

### Für den empfohlenen ersten Prototyp

Es wird **keine neue Hardware** benötigt:

- ESP32 und vorhandene USB-Verbindung zum Programmieren
- vorhandene zwei LED-Panels und Joystick
- vorhandene 5-V-Versorgung für die Panels, gemeinsamer GND zwischen ESP32 und LED-Versorgung
- vorhandene Strombegrenzung des Projekts beibehalten

Die Projekt-Hardwaredokumentation schätzt für 256 WS2812-LEDs bei vollem Weiß bis zu etwa 15 A. Die aktuelle Pixelboard-Klasse begrenzt die Helligkeit und FastLED auf 500 mA. Diese Stromgrenze nicht für eine Animation entfernen; eine Schlag-/Trefferanimation kann Farben wechseln, ohne die Helligkeit hochzusetzen. [Projekt-Hardwaredokumentation](hardware.md)

### Optionale Erweiterung: echte Bewegungssteuerung

Für Wischbewegungen, Neigung oder einen „Schlag“ in der Hand ist ein **LIS3DH-Beschleunigungssensor-Breakout** eine passende Erweiterung. Der Sensor misst Beschleunigung auf drei Achsen und unterstützt I²C oder SPI. Das Breakout ist als Modul einfacher anzuschließen als der nackte LGA-Sensor. [ST LIS3DH-Produktseite](https://www.st.com/content/st_com/en/products/mems-and-sensors/accelerometers/lis3dh.html), [ST-Datenblatt](https://www.st.com/resource/en/datasheet/lis3dh.pdf)

| LIS3DH-Modul | ESP32 Generic (klassischer ESP32) | Hinweis |
|---|---|---|
| VIN / VCC | 3,3 V | Modulbeschriftung und zulässige Spannung des konkreten Breakouts prüfen. Für den ESP32 keine 5-V-Signale auf SDA/SCL geben. |
| GND | GND | Gemeinsame Masse ist nötig. |
| SDA | GPIO 21 | Standard-SDA der Arduino-ESP32-Konfiguration. |
| SCL | GPIO 22 | Standard-SCL der Arduino-ESP32-Konfiguration. |
| INT (optional) | freier digitaler GPIO | Für den ersten Polling-Prototyp nicht erforderlich. |

Espressif dokumentiert GPIO 21/22 als Standard-I²C-Pins für den Generic ESP32. Die I²C-Leitungen benötigen Pull-up-Widerstände; viele Breakout-Module bringen diese bereits mit, daher vor dem Ergänzen externer Widerstände die Modulschaltung prüfen. [Arduino-ESP32-I²C-Dokumentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/i2c.html), [Espressif I/O-Mapping](https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/io_mux.html)

Ein MPU-6050-Breakout wäre eine Alternative, wenn neben Beschleunigung auch Drehgeschwindigkeit gemessen werden soll. **Projektbewertung:** Für den einfachen Wisch- oder Neigungstest bringt der zusätzliche Gyroskopkanal zunächst keinen nötigen Vorteil; ein einzelner Beschleunigungssensor ist deshalb der kleinere erste Versuch. Das ist eine Einschätzung aus dem beschriebenen Spielumfang und den Sensordatenblättern, kein Messergebnis am Pixelboard. [TDK/InvenSense MPU-6050-Datenblatt](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Datasheet.pdf)

### Optional: Tonfeedback

Ein kleiner aktiver 3,3-V-Summer könnte bei Treffer oder Spielende einen Ton ausgeben. Das ist nicht für die Spielmechanik nötig. Vor dem Anschluss sind die Stromaufnahme des Summers und die zulässige GPIO-Belastung des konkreten ESP32-Boards zu prüfen; bei höherem Strom einen Transistor als Treiber verwenden und den Summer nicht direkt aus dem GPIO speisen.

## 5. Softwareaufbau

Für die erste Version empfiehlt sich eine Zustandsmaschine statt verschachtelter `delay()`-Aufrufe:

```mermaid
stateDiagram-v2
    [*] --> Zielen
    Zielen --> Wurf: kurzer Tastendruck
    Wurf --> Trefferbild: Ball erreicht Kegel
    Trefferbild --> Ergebnis: Animation fertig
    Ergebnis --> Zielen: kurze Taste / neue Runde
```

- **Zielen:** alle 10–20 ms Joystick einlesen; Anzeige nur etwa alle 40–80 ms neu zeichnen.
- **Wurf:** Ballposition aus `millis()` und Wurfstärke berechnen. Keine blockierenden Wartezeiten verwenden.
- **Trefferbild:** Kegelstatus ändern und einen kurzen, zeitgesteuerten Blink-/Fall-Effekt zeichnen.
- **Ergebnis:** Punktestand und verbleibende Kegel anzeigen; Eingabe für Neustart annehmen.
- **Display-Eigentümer:** Wie bei Snake soll nur der Spiel-Task `Pixelboard` ändern und `anzeigen()` aufrufen. Ein Eingabe-Task liefert Werte bzw. Ereignisse. So greifen zwei Tasks nicht gleichzeitig auf FastLED zu.

Für den Beschleunigungssensor gilt zusätzlich: Rohwerte filtern, Ruhelage beim Start als Nullpunkt speichern und eine Bewegung erst oberhalb einer Schwelle annehmen. Nach dem Wurf eine Sperrzeit einbauen, sonst wird derselbe Armschwung mehrfach ausgelöst. Diese Filterparameter müssen am realen Sensor eingestellt werden; die Datenblatt-Spezifikationen ersetzen keine Messung am montierten Gerät.

## 6. Joystick-Vorabtest

Vor dem Spiel werden die tatsächlichen Achsenwerte und die Tastermeldung im Serial Monitor aufgenommen. Dafür gibt es das getrennte Testprogramm [`src/motiontest/main.cpp`](../src/motiontest/main.cpp) mit eigener PlatformIO-Umgebung `env:motiontest`. Es überschreibt weder Snake noch eines der Aufgabenprogramme.

**Erwartete Beobachtung:** In Ruhestellung bleiben X und Y in einem engen Wertebereich; beim Bewegen ändert sich jeweils die passende Achse; ein kurzer Druck erzeugt genau eine Meldung. Die tatsächlichen Grenzwerte notieren und daraus die Totzone ableiten. Für den Bowling-Prototyp zuerst nur Joystickwerte verwenden; Sensorhardware erst danach ergänzen. Das Programm wurde noch nicht auf dem ESP32 ausgeführt.

## 7. Testplan für den nächsten Arbeitsschritt

| Schritt | Prüfung | Bestehenskriterium |
|---|---|---|
| A. Eingabe messen | X/Y in Ruhelage, an beiden Anschlägen und bei diagonaler Bewegung notieren | Achsen sind unterscheidbar; Ruhelage wird nicht als Eingabe erkannt. |
| B. Zielanzeige | X bewegt die Zielmarkierung über die Bahn | Markierung bleibt innerhalb der Spielfeldgrenzen und zittert in Ruhe nicht. |
| C. Stärkeskala | Y verändert eine sichtbare Stärkeanzeige | Werte laufen in erwarteter Richtung, ohne Sprünge oder dauerhaftes Maximum. |
| D. Tastendruck | kurzer Druck startet genau einen Wurf | Prellen oder Halten startet nicht mehrere Würfe. |
| E. Wurfanimation | Ball bewegt sich über mehrere Frames | Anzeige bleibt flüssig; Eingabelesen blockiert nicht. |
| F. Trefferlogik | Zielpunkt absichtlich auf Mitte und Rand stellen | Mitte trifft mehr Kegel als ein deutlich verfehlter Wurf; Ergebnis bleibt reproduzierbar. |
| G. Frame-Fortschritt | nach dem ersten Wurf einen zweiten ausführen; danach bis zu fünf Frames spielen | Kegel bleiben für den zweiten Wurf liegen; nach zwei Würfen oder einem Strike startet der nächste Frame; nach fünf Frames endet das Spiel. |
| H. Neustart | nach Spielende kurz drücken | Frame, Kegel und Punktestand kehren in den Startzustand zurück. |
| I. Optionaler Sensor | LIS3DH zuerst im Ruhezustand, dann kippen/wischen | Ruhelage ist stabil; ein einzelner Wisch löst genau ein Ereignis aus. |

## 8. Sinnvolle Reihenfolge der Erprobung und Weiterarbeit

1. T18 durchführen und Ruhe-/Anschlagwerte notieren; falls die X- oder Y-Richtung verkehrt ist, Richtung in `joystickAuswerten()` anpassen.
2. `env:aufgabe4` wählen und T19 durchführen: zuerst Orientierung, Zielmarkierung, Wurf und Neustart prüfen.
3. Die Abbildung von X auf Zielzeile und Y auf Stärke anhand der real gemessenen Joystickwerte kalibrieren.
4. Trefferkorridor und Kegelkoordinaten nach dem Bildschirmtest feinjustieren.
5. Erst nach einem stabilen Joystick-Spiel Beschleunigungssensor anschließen und eine separate Wischsteuerung testen.

Das trennt Softwareprobleme von Verdrahtungs- und Sensorproblemen. Build und Upload für `env:aufgabe4` waren am 2026-12-01 erfolgreich (RAM 7,5 %, Flash 25,1 %); der serielle Monitor zeigte die Startmeldung des Spiels. Die physische LED-Ausgabe und Joystick-Spielrunde müssen noch am Panel angesehen und bestätigt werden.

## Quellen

- [Espressif ESP32 Series Datasheet](https://documentation.espressif.com/esp32_datasheet_en.pdf) – GPIO-Eigenschaften, unter anderem Eingangs-only GPIO 34–39.
- [Arduino-ESP32 I²C API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/i2c.html) – I²C-Initialisierung und Pull-up-Hinweis.
- [Arduino-ESP32 GPIO Matrix and Pin Mux](https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/io_mux.html) – Standard-I²C-Pins GPIO 21/22 für Generic ESP32.
- [ST LIS3DH Produktseite](https://www.st.com/content/st_com/en/products/mems-and-sensors/accelerometers/lis3dh.html) und [Datenblatt](https://www.st.com/resource/en/datasheet/lis3dh.pdf) – drei Achsen, I²C/SPI und Sensoreigenschaften.
- [TDK/InvenSense MPU-6050 Product Specification](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Datasheet.pdf) – Referenz für die alternative Kombination aus Beschleunigungs- und Gyroskopmessung.
- [Projekt-Hardwaredokumentation](hardware.md) und [Joystick-Klasse](../src/Joystick.h) – vorhandene Anschlüsse und Programm-API.

# UML-Klassendiagramme

Zurück zur [Übersicht](index.md).

## Klasse `Taster` (Vorjahr, Code gelöscht – nur noch als Referenz für den Umbau)

```mermaid
classDiagram
  class Taster {
    -uint8_t pin
    -bool aktuellerZustand
    -bool letzterZustand
    -unsigned long letzteAenderungZeit
    -unsigned long gedruecktZeit
    -bool wurdeKurz
    -bool wurdeLang
    -bool langMeldungSchonGesendet
    -const unsigned long entprellZeit = 50
    -const unsigned long langDruckZeit = 1000
    +Taster(uint8_t pinNr)
    +check() void
    +tasterGedrueckt() bool
    +tasterWurdeKurzGedrueckt() bool
    +tasterWurdeLangeGedrueckt() bool
  }
```

## Klasse `Joystick` (`src/Joystick.h`, `src/Joystick.cpp`)

Umbau der Klasse `Taster`: Tasterlogik übernommen (Pin heißt jetzt `pinSw`, Einlesen in private
Methode `tasterPruefen()` ausgelagert), ergänzt um zwei Achsen. Keine Vererbung, keine Komposition.

```mermaid
classDiagram
  class Joystick {
    -uint8_t pinSw
    -uint8_t pinX
    -uint8_t pinY
    -bool aktuellerZustand
    -bool letzterZustand
    -unsigned long letzteAenderungZeit
    -unsigned long gedruecktZeit
    -bool wurdeKurz
    -bool wurdeLang
    -bool langMeldungSchonGesendet
    -static const unsigned long ENTPRELL_ZEIT = 50
    -static const unsigned long LANG_DRUCK_ZEIT = 1000
    -int xWert
    -int yWert
    -tasterPruefen() void
    -achsenLesen() void
    +Joystick(uint8_t pinSwNr, uint8_t pinXNr, uint8_t pinYNr)
    +begin() void
    +check() void
    +tasterGedrueckt() bool
    +tasterWurdeKurzGedrueckt() bool
    +tasterWurdeLangeGedrueckt() bool
    +getX() int
    +getY() int
  }
```

Objekt im Testprogramm: `joystick(14, 34, 35)`.

## Klasse `LedPanel` (`src/LedPanel.h`, `src/LedPanel.cpp`)

**Ein** LED-Panel 32×8 (WS2812, Vertical Zig-Zag) mit x/y-Koordinatensystem: (0,0) = links oben, x nach rechts, y nach unten –
so, wie man das Panel eingebaut von vorne sieht. Ein um 180° gedrehtes Panel (`gedreht = true`) wird in `xyZuIndex` in x und y gespiegelt.

```mermaid
classDiagram
  class LedPanel {
    +static const int BREITE = 32
    +static const int HOEHE = 8
    +static const int ANZAHL = 256
    -CRGB leds[ANZAHL]
    -bool gedreht
    -xyZuIndex(int x, int y) int
    +LedPanel(bool gedreht180 = false)
    +begin~PIN~() void
    +setzePixel(int x, int y, CRGB farbe) void
    +loeschen() void
    +anzeigen() void
  }
```

Wird seit 2026-10-20 nicht mehr direkt im Testprogramm verwendet, sondern über `Pixelboard`.

## Klasse `Pixelboard` (`src/Pixelboard.h`, `src/Pixelboard.cpp`) – Aufgabe 2, 2 Panels

Zwei Panels übereinander als **eine** Fläche 32×16: (0,0) = links oben, x 0..31 nach rechts, y 0..15 nach unten.
y 0..7 → `oben`, y 8..15 → `unten` (lokal y − 8). Spiele brauchen nur diese Klasse.

```mermaid
classDiagram
  class Pixelboard {
    +static const int BREITE = 32
    +static const int HOEHE = 16
    +static const uint8_t PIN_OBEN_STANDARD = 25
    +static const uint8_t PIN_UNTEN_STANDARD = 26
    +static const uint8_t HELLIGKEIT_STANDARD = 20
    +static const uint32_t MAX_STROM_MA = 500
    -LedPanel oben
    -LedPanel unten
    +Pixelboard(bool obenGedreht = false, bool untenGedreht = true)
    +begin~PIN_OBEN = 25, PIN_UNTEN = 26~() void
    +setHelligkeit(uint8_t helligkeit) void
    +setzePixel(int x, int y, CRGB farbe) void
    +getBreite() int
    +getHoehe() int
    +loeschen() void
    +anzeigen() void
  }
  Pixelboard *-- "2" LedPanel : Komposition
  Zeichenflaeche <|-- Pixelboard : Vererbung
```

`begin()` meldet beide Panels an, setzt Strombegrenzung (500 mA) und Helligkeit (20) und löscht die Anzeige.

Benutzung (Objekt in Aufgabe 2):
```cpp
Pixelboard board;                    // Standard-Aufbau: oben nicht gedreht, unten gedreht
board.begin();                       // in setup(): Pins 25/26 (andere: board.begin<PIN_OBEN, PIN_UNTEN>())
board.setzePixel(5, 12, CRGB::Red);  // x 0..31, y 0..15
board.anzeigen();
```

## Klasse `Laufschrift` (`src/Laufschrift.h`, `src/Laufschrift.cpp`) – Aufgabe 1

Lässt einen Text über **1 oder 2 Panels** laufen. Nutzt **LEDText** (Laufschrift, Schrift `FontMatrise` 5×7) und
zeichnet in einen `PanelStreifen` (eigene Unterklasse von `cLEDMatrixBase` aus LEDMatrix). Unabhängig von `LedPanel`.
Bei 2 Panels läuft der Text **zuerst über das obere Panel und dann unten weiter** (Streifen 64×8).

```mermaid
classDiagram
  class cLEDMatrixBase {
    <<LEDMatrix-Library>>
    #int16_t m_Width
    #int16_t m_Height
    #CRGB* m_LED
    +mXY(uint16_t x, uint16_t y)* uint16_t
  }
  class PanelStreifen {
    +static const int PANEL_BREITE = 32
    +static const int PANEL_HOEHE = 8
    +static const int LEDS_PRO_PANEL = 256
    +static const uint8_t MAX_PANELS = 2
    -CRGB leds[512]
    -uint8_t anzahlPanels
    -bool gedreht[2]
    +PanelStreifen(uint8_t anzahl)
    +setGedreht(uint8_t panelNr, bool istGedreht) void
    +getLeds(uint8_t panelNr) CRGB*
    +getAnzahlPanels() uint8_t
    +mXY(uint16_t x, uint16_t y) uint16_t
  }
  class Laufschrift {
    -PanelStreifen streifen
    -cLEDText text
    -static const uint16_t MAX_TEXT_LAENGE = 64
    -unsigned char textPuffer[65]
    -uint16_t textLaenge
    -uint8_t fuehrendeLeerzeichen
    -bool textGesetzt
    -unsigned long schrittZeit
    -unsigned long letzterSchrittZeit
    -bool durchlaufFertig
    +Laufschrift(unsigned long schrittZeitMs, uint8_t anzahlPanels)
    +getLeds(uint8_t panelNr) CRGB*
    +setGedreht(uint8_t panelNr, bool istGedreht) void
    +begin(uint8_t rot, uint8_t gruen, uint8_t blau) void
    +setText(const char* neuerText) void
    +aendereText(const char* neuerText) void
    +update() void
    +wurdeDurchlaufBeendet() bool
  }
  cLEDMatrixBase <|-- PanelStreifen : Vererbung
  Laufschrift *-- PanelStreifen : Komposition
```

### `PanelStreifen` (`src/PanelStreifen.h`, `src/PanelStreifen.cpp`)

Fasst die Panels zu einem Streifen zusammen. Koordinaten wie bei LEDMatrix/LEDText: x nach rechts, **y = 0 unten**.

| Streifen-x | Panel | Data-Pin (Aufgabe 1) |
|---|---|---|
| 0..31 | Panel 0 = **unten** | GPIO 26 |
| 32..63 | Panel 1 = **oben** (180° gedreht) | GPIO 25 |

`mXY(x, y)` – Umrechnung Streifen-Koordinate → Index im LED-Speicher:
1. Panel = x / 32, lokales x = x % 32
2. `yOben = 7 − y` (LEDText zählt von unten, die Verdrahtung von oben)
3. Panel gedreht (180°): `lokalX = 31 − lokalX`, `yOben = 7 − yOben`
4. Zick-Zack wie `LedPanel::xyZuIndex` (T7): gerade Spalte `x·8 + yOben`, ungerade `x·8 + (7 − yOben)`
5. Index = Panel · 256 + Ergebnis

Ungedreht ergibt das für jedes Pixel denselben Index wie vorher `cLEDMatrix<32, −8, VERTICAL_ZIGZAG_MATRIX>`.

### Methoden `Laufschrift`

| Methode | Beschreibung |
|---|---|
| `Laufschrift(schrittZeitMs, anzahlPanels)` | Speichert Geschwindigkeit (ms pro Spalte) und legt den Streifen an (1 oder 2 Panels). Kein Hardwarezugriff. |
| `getLeds(panelNr)` | LED-Speicher von Panel 0 (unten) bzw. 1 (oben) für `FastLED.addLeds<WS2812B, PIN, GRB>(…, 256)`. |
| `setGedreht(panelNr, gedreht)` | Panel als um 180° gedreht markieren. |
| `begin(rot, gruen, blau)` | Schriftart, Textbereich (ganzer Streifen, 32 oder 64 breit) und Textfarbe setzen. Einmal nach `addLeds`. |
| `setText(text)` | Kopiert den Text (mit führenden Leerzeichen: 6 bei 1 Panel, 11 bei 2 Panels; max. 64 Zeichen) in den Puffer, startet neu. |
| `aendereText(text)` | Tauscht den Text **während** des Durchlaufs aus (kein Neustart). Länge bleibt gleich: kürzer → mit Leerzeichen aufgefüllt, länger → abgeschnitten. |
| `update()` | Alle `schrittZeit` ms eine Spalte weiter + `FastLED.show()` (sendet an alle Panels). Nicht blockierend. |
| `wurdeDurchlaufBeendet()` | Einmalig `true`, wenn der Text komplett durchgelaufen ist. |

Objekt in Aufgabe 1: `laufschrift(50, ANZAHL_PANELS)`; unten GPIO 26, oben GPIO 25 (gedreht).

## Klasse `Snake` (`src/Snake.h`, `src/Snake.cpp`) – Aufgabe 3

Snake-Spiel auf dem **Pixelboard 32×16**. Spielfeld = ganzes Pixelboard, kein eigener LED-Speicher:
`zeichnen()` bekommt das `Pixelboard&` übergeben. Hilfsstruktur `Punkt` (x, y), Richtungen als `enum Snake::Richtung`
(`RECHTS`, `UNTEN`, `LINKS`, `OBEN`).

```mermaid
classDiagram
  class Punkt {
    +int x
    +int y
  }

  class Snake {
    +static const int BREITE = 32
    +static const int HOEHE = 16
    +static const int MAX_LAENGE = 512
    +static const int START_LAENGE = 3
    +static const unsigned long START_TEMPO_MS = 150
    +static const unsigned long MIN_TEMPO_MS = 80
    +static const unsigned long BESCHLEUNIGUNG_MS = 2
    -Punkt koerper[512]
    -int laenge
    -Richtung richtung
    -Richtung naechsteRichtung
    -Punkt futter
    -bool gameOver
    -unsigned long tempoMs
    -unsigned long letzterSchritt
    -neuesFutter() void
    -istAufSchlange(int x, int y) bool
    +Snake()
    +neustart() void
    +setzeRichtung(Richtung neueRichtung) void
    +bewegen() void
    +zeichnen(Pixelboard& board, CRGB schlangeFarbe, CRGB futterFarbe) void
    +istGameOver() bool
    +getLaenge() int
  }

  Snake --> Pixelboard : zeichnet auf
  Snake *-- Punkt : Koerper und Futter
```

| Methode | Beschreibung |
|---|---|
| `Snake()` | Legt das Spiel an, ohne es zu starten (`istGameOver()` ist bis `neustart()` true). |
| `neustart()` | 3 Glieder waagerecht in der Mitte (16/8), fährt nach rechts, neues Futter, Tempo 150 ms. |
| `setzeRichtung(r)` | Merkt sich die nächste Richtung. Umkehr gegenüber der **aktuellen** Richtung wird ignoriert. |
| `bewegen()` | Nicht blockierend: alle `tempoMs` ein Feld. Wand/Selbstkollision → Game Over; Futter → +1 Glied, 2 ms schneller (bis 80 ms). |
| `zeichnen(board, …)` | Zeichnet Schlange und Futter über `setzePixel()`; sichtbar nach `board.anzeigen()`. |
| `istGameOver()` / `getLaenge()` | Spielende bzw. Länge (Punktestand). |

Aufgabe 3 (`src/aufgabe3/main.cpp`): `Pixelboard board`, `Joystick joystick(14, 34, 35)`, `Snake snake`.
Steuerung: stärker ausgelenkte Achse zählt (Totzone 1500–2500), kurzer Tastendruck = Neustart nach Game Over.

## FreeRTOS-Tasks in Aufgabe 3 (`src/aufgabe3/main.cpp`)

Aufgabe 3 läuft mit **zwei Tasks** statt im Arduino-`loop()`:

| Task | Priorität | Stack | Aufgabe |
|---|---|---|---|
| `tasterTask` | 2 | 2048 Byte | liest alle 10 ms Taster und Achsen (`joystick.check()`), schreibt den neuesten Achsensnapshot in `joystickQueue` und kurze Tastendrücke als Ereignisse in `tasterQueue` |
| `spielTask` | 1 | 4096 Byte | liest Achsensnapshot und Tasterereignisse, bewegt die Schlange und zeichnet auf das `Pixelboard`; startet nach Game Over neu. Die Bildausgabe läuft höchstens alle 30 ms. |

Kommunikation erfolgt über zwei FreeRTOS-Queues: `joystickQueue` hat Länge 1 und hält stets den neuesten `JoystickWerte`-Snapshot; `tasterQueue` puffert bis zu vier kurze Tastendrücke. Es gibt keine direkt gemeinsam gelesenen oder geschriebenen Joystickfelder und keine `volatile`-Neustart-Flagge mehr.
`Snake` und `Pixelboard` werden ausschließlich vom Spiel-Task benutzt, daher ist kein Mutex nötig.
`setup()` startet beide Tasks; `loop()` beendet den Arduino-Task mit `vTaskDelete(NULL)`.
FreeRTOS gehört beim ESP32-Arduino-Framework dazu (keine zusätzliche Bibliothek).

## Spielesammlung (Aufgabe 5): `Zeichenflaeche`, `Hochformat`, `PixelSchrift`, `Hauptmenue`, `Tetris`

`Zeichenflaeche` (`src/Zeichenflaeche.h`) ist eine **abstrakte Basisklasse** (nur rein virtuelle Methoden). `Pixelboard`
(Querformat 32×16) und `Hochformat` (dasselbe Board um 90° gedreht, 16×32) erben davon. `PixelSchrift`, `Hauptmenue`
und `Tetris` zeichnen nur auf eine `Zeichenflaeche&` und wissen daher nicht, wie das Board gehalten wird (Polymorphie).

```mermaid
classDiagram
  class Zeichenflaeche {
    <<abstract>>
    +getBreite()* int
    +getHoehe()* int
    +setzePixel(int x, int y, CRGB farbe)* void
  }
  class Hochformat {
    +static const int BREITE = 16
    +static const int HOEHE = 32
    -Pixelboard& board
    -bool imUhrzeigersinn
    +Hochformat(Pixelboard& pixelboard, bool uhrzeigersinn = true)
    +getBreite() int
    +getHoehe() int
    +setzePixel(int x, int y, CRGB farbe) void
  }
  class PixelSchrift {
    +static const int ZEICHEN_BREITE = 3
    +static const int ZEICHEN_HOEHE = 5
    +static const int ABSTAND = 1
    -muster(char zeichen)$ const uint8_t*
    +zeichneZeichen(Zeichenflaeche& f, int x, int y, char zeichen, CRGB farbe)$ void
    +textBreite(const char* text)$ int
    +zeichneText(Zeichenflaeche& f, int x, int y, const char* text, CRGB farbe)$ void
    +zeichneTextZentriert(Zeichenflaeche& f, int y, const char* text, CRGB farbe)$ void
    +zeichneZahlRechtsbuendig(Zeichenflaeche& f, int rechtsX, int y, long zahl, CRGB farbe)$ void
  }
  class Hauptmenue {
    +static const int TEXT_Y = 1
    +static const int VORSCHAU_Y_START = 8
    +static const int VORSCHAU_Y_ENDE = 13
    -const char* const* namen
    -int anzahl
    -int auswahl
    +Hauptmenue(const char* const* eintraege, int anzahlEintraege)
    +naechster() void
    +vorheriger() void
    +getAuswahl() int
    +getName() const char*
    +zeichnen(Zeichenflaeche& f, CRGB textFarbe) void
  }
  class Tetris {
    +static const int FELD_BREITE = 10
    +static const int FELD_HOEHE = 20
    +static const int ANZAHL_STEINE = 7
    +static const int REIHEN_PRO_LEVEL = 10
    +static const unsigned long START_FALLZEIT_MS = 800
    +static const unsigned long FALLZEIT_PRO_LEVEL_MS = 70
    +static const unsigned long MIN_FALLZEIT_MS = 100
    +static const unsigned long SCHNELLFALL_MS = 40
    +static const unsigned long ANIMATION_MS = 350
    +static const unsigned long NEUSTART_SPERRE_MS = 1000
    +static const int FELD_X = 1
    +static const int FELD_Y = 12
    -static const uint16_t FORMEN[7][4]
    -static const uint32_t FARBEN[7]
    -uint8_t feld[20][10]
    -int steinArt
    -int drehung
    -int steinX
    -int steinY
    -int naechsterStein
    -uint8_t beutel[7]
    -int beutelPosition
    -Zustand zustand
    -bool schnellFall
    -bool volleReihe[20]
    -unsigned long letzterFall
    -unsigned long animationStart
    -unsigned long gameOverZeit
    -unsigned long punkte
    -int reihen
    -int level
    -zelleBelegt(int art, int dreh, int zeile, int spalte)$ bool
    -passt(int art, int dreh, int x, int y) bool
    -ausBeutelZiehen() int
    -neuerStein() void
    -steinFestsetzen() void
    -reihenEntfernen() void
    -fallzeit() unsigned long
    -spielBeenden() void
    +Tetris()
    +neustart() void
    +links() void
    +rechts() void
    +drehen() void
    +harterFall() void
    +setzeSchnellFall(bool aktiv) void
    +aktualisieren() void
    +zeichnen(Zeichenflaeche& f) void
    +istGameOver() bool
    +kannNeustarten() bool
    +getPunkte() unsigned long
    +getReihen() int
    +getLevel() int
  }
  Zeichenflaeche <|-- Pixelboard : Vererbung
  Zeichenflaeche <|-- Hochformat : Vererbung
  Hochformat o-- Pixelboard : Aggregation (Referenz)
  PixelSchrift ..> Zeichenflaeche : zeichnet auf
  Hauptmenue ..> PixelSchrift : benutzt
  Hauptmenue ..> Zeichenflaeche : zeichnet auf
  Tetris ..> PixelSchrift : benutzt
  Tetris ..> Zeichenflaeche : zeichnet auf
```

`Tetris::Zustand` ist ein privates `enum` (`FALLEN`, `REIHEN_ANIMATION`, `GAME_OVER`). Steinformen als 4×4-Bitmasken
(Bit 15 = Zeile 0/Spalte 0), Reihenfolge I, O, T, S, Z, J, L. Steine kommen aus einem gemischten 7er-Beutel.

| Methode `Tetris` | Beschreibung |
|---|---|
| `neustart()` | Leeres Feld, Punkte/Reihen 0, Level 1, neuer Beutel, erster Stein. |
| `links()` / `rechts()` | Ein Feld seitwärts, wenn Platz ist. |
| `drehen()` | 90° im Uhrzeigersinn, bei Bedarf 1–2 Felder seitlich verschoben („Wall Kick“). |
| `harterFall()` | Sofort ganz nach unten und festsetzen (2 Punkte/Zeile). |
| `setzeSchnellFall(aktiv)` | Fallzeit 40 ms solange aktiv (1 Punkt/Zeile). |
| `aktualisieren()` | Nicht blockierend: Fall im Takt (800 ms, −70 ms/Level, min. 100 ms), festsetzen, Reihen-Animation 350 ms, danach Reihen entfernen (100/300/500/800 × Level). |
| `zeichnen(f)` | Hochformat 16×32: Reihenzahl (y 0–4), Vorschau (y 6–9), Spielfeld x 1–10 / y 12–31 mit Wänden, Geisterstein, Level-Balken x 13–14. |
| `istGameOver()` / `kannNeustarten()` | Spielende bzw. Spielende + 1 s Sperre vorbei. |

### FreeRTOS-Tasks in Aufgabe 5 (`src/aufgabe5/main.cpp`)

Gleiches Muster wie Aufgabe 3: `eingabeTask` (Priorität 2, 2048 Byte) liest alle 10 ms den Joystick, schreibt den
neuesten Achsenwert in `joystickQueue` (Länge 1) und Tasterereignisse (`KURZ_GEDRUECKT`, `LANG_GEDRUECKT`) in
`tasterQueue`. `spielTask` (Priorität 1, 4096 Byte) ist eine Zustandsmaschine `Modus` (`MENUE`, `SNAKE_SPIEL`,
`TETRIS_SPIEL`): langer Tastendruck → `MENUE`; sonst steuert er Menü, Snake oder Tetris und zeichnet höchstens alle 30 ms
(Menü und Snake auf `board`, Tetris auf `hochformat`). Objekte: `Pixelboard board`, `Hochformat hochformat(board, …)`,
`Joystick joystick(14, 34, 35)`, `Hauptmenue menue`, `Snake snake`, `Tetris tetris`.

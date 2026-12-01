//////////////////////////////////////////////
// ---- Aufgabe 5: Spielesammlung mit Hauptmenue (Snake + Tetris) ----
// Umgebung in PlatformIO: env:aufgabe5 (siehe documentation/platformio.md)
// Pixelboard 32x16 (oben GPIO 25, unten GPIO 26), Joystick SW 14, X 34, Y 35.
//
// Bedienung:
//   Hauptmenue (Querformat):  Stick links/rechts = Spiel waehlen, kurz druecken = starten
//   In jedem Spiel:           Taster 1 s gedrueckt halten = zurueck ins Hauptmenue
//   Snake (Querformat):       Stick lenkt, kurz druecken = Neustart nach Game Over
//   Tetris (HOCHFORMAT, Board um 90° drehen, siehe HOCHFORMAT_IM_UHRZEIGERSINN):
//     Stick links/rechts = schieben (gehalten: wiederholt), Stick unten = schneller fallen,
//     Stick oben = sofort fallen lassen, kurz druecken = drehen bzw. Neustart nach Game Over
//
// FreeRTOS: zwei Tasks wie in Aufgabe 3
//   Eingabe-Task: liest Joystick alle 10 ms, Achsen -> joystickQueue (nur neuester Wert),
//                 kurze/lange Tastendruecke -> tasterQueue (Ereignisse gehen nicht verloren)
//   Spiel-Task:   Menue/Spiele steuern und zeichnen; einziger Task, der Board und Spiele benutzt
//////////////////////////////////////////////

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "Pixelboard.h"
#include "Hochformat.h"
#include "Joystick.h"
#include "PixelSchrift.h"
#include "Hauptmenue.h"
#include "Snake.h"
#include "Tetris.h"

// ---- Joystick (siehe documentation/hardware.md) ----
#define JOY_SW 14
#define JOY_X  34
#define JOY_Y  35

// ---- Einstellungen Hochformat (Tetris) ----
// true: Board im Uhrzeigersinn gedreht (bisherige linke Kante oben), false: gegen den Uhrzeigersinn.
const bool HOCHFORMAT_IM_UHRZEIGERSINN = true;
// true, wenn der Joystick fest am Board montiert ist und sich beim Drehen mitdreht.
// false, wenn der Joystick lose ist und weiterhin "normal" in der Hand gehalten wird.
const bool JOYSTICK_DREHT_SICH_MIT = false;

// Totzone um die Ruhestellung (ca. 1800..2000), wie bei Snake
const int SCHWELLE_KLEIN = 1500;
const int SCHWELLE_GROSS = 2500;
const int ACHSE_MAX = 4095;
const unsigned long BILDINTERVALL_MS = 30;
const unsigned long WIEDERHOLUNG_START_MS = 220;   // Tetris: Stick gehalten -> erste Wiederholung
const unsigned long WIEDERHOLUNG_MS = 80;          // danach alle 80 ms ein Feld
const uint8_t TASTER_QUEUE_LAENGE = 4;

struct JoystickWerte {
  int x;
  int y;
};

enum TasterEreignis : uint8_t { KURZ_GEDRUECKT = 1, LANG_GEDRUECKT = 2 };
enum StickRichtung { MITTE, LINKS, RECHTS, OBEN, UNTEN };
enum Modus { MENUE, SNAKE_SPIEL, TETRIS_SPIEL };

// Menueeintraege: Reihenfolge = Nummer in menue.getAuswahl()
enum Eintrag { EINTRAG_SNAKE = 0, EINTRAG_TETRIS = 1, ANZAHL_EINTRAEGE = 2 };
const char *const MENUE_NAMEN[ANZAHL_EINTRAEGE] = { "SNAKE", "TETRIS" };
const CRGB MENUE_FARBEN[ANZAHL_EINTRAEGE] = { CRGB::Green, CRGB(0, 200, 255) };

Pixelboard board;
Hochformat hochformat(board, HOCHFORMAT_IM_UHRZEIGERSINN);
Joystick joystick(JOY_SW, JOY_X, JOY_Y);
Hauptmenue menue(MENUE_NAMEN, ANZAHL_EINTRAEGE);
Snake snake;
Tetris tetris;

QueueHandle_t joystickQueue = nullptr;
QueueHandle_t tasterQueue = nullptr;

// ---- Zustand des Spiel-Tasks (nur dort benutzt) ----
Modus modus = MENUE;
StickRichtung letzteRichtung = MITTE;    // fuer Flanken (Menue blaettern, Tetris sofort fallen)
unsigned long letzteWiederholung = 0;    // Tetris: Zeitpunkt der letzten Seitwaertsbewegung
unsigned long wiederholIntervall = 0;    // Tetris: Wartezeit bis zur naechsten Wiederholung
bool tetrisErgebnisGemeldet = false;

// Wertet die Achsen als eine von 5 Richtungen aus. Gewertet wird die Achse, die weiter aus der
// Mitte ausgelenkt ist (schraeges Druecken), in der Totzone liefert die Funktion MITTE.
StickRichtung richtungAuswerten(int x, int y) {
  const int MITTE_WERT = 2048;
  bool xAusgelenkt = (x < SCHWELLE_KLEIN || x > SCHWELLE_GROSS);
  bool yAusgelenkt = (y < SCHWELLE_KLEIN || y > SCHWELLE_GROSS);

  if (xAusgelenkt && (!yAusgelenkt || abs(x - MITTE_WERT) >= abs(y - MITTE_WERT))) {
    return x > SCHWELLE_GROSS ? RECHTS : LINKS;
  }
  if (yAusgelenkt) {
    return y > SCHWELLE_GROSS ? UNTEN : OBEN;
  }
  return MITTE;
}

// Liefert die Stick-Richtung aus Sicht des Spielers im Hochformat.
// Dreht sich der Joystick mit dem Board mit, muessen die Achsen ebenfalls um 90° gedreht werden.
StickRichtung richtungImHochformat(const JoystickWerte &werte) {
  if (!JOYSTICK_DREHT_SICH_MIT) return richtungAuswerten(werte.x, werte.y);

  if (HOCHFORMAT_IM_UHRZEIGERSINN) {
    // Stick-X zeigt jetzt nach unten, Stick-Y nach links
    return richtungAuswerten(ACHSE_MAX - werte.y, werte.x);
  }
  // Stick-X zeigt jetzt nach oben, Stick-Y nach rechts
  return richtungAuswerten(werte.y, ACHSE_MAX - werte.x);
}

// ---- Menue ----

// Zeichnet ein kleines Vorschaubild fuer den gewaehlten Eintrag in Zeile 8..13 (Querformat).
void vorschauZeichnen(int eintrag) {
  if (eintrag == EINTRAG_SNAKE) {
    for (int x = 9; x <= 17; x++) board.setzePixel(x, 12, CRGB::Green);
    board.setzePixel(17, 11, CRGB::Green);
    board.setzePixel(17, 10, CRGB::Green);
    board.setzePixel(18, 10, CRGB::Green);
    board.setzePixel(19, 10, CRGB(150, 255, 150));            // Kopf
    if ((millis() / 400) % 2 == 0) board.setzePixel(22, 10, CRGB::Orange);  // Futter blinkt
  } else if (eintrag == EINTRAG_TETRIS) {
    // liegende Steine
    for (int x = 11; x <= 14; x++) board.setzePixel(x, 13, CRGB(0, 255, 255));   // I
    board.setzePixel(15, 12, CRGB(255, 208, 0));                                  // O
    board.setzePixel(16, 12, CRGB(255, 208, 0));
    board.setzePixel(15, 13, CRGB(255, 208, 0));
    board.setzePixel(16, 13, CRGB(255, 208, 0));
    for (int x = 17; x <= 19; x++) board.setzePixel(x, 13, CRGB(255, 96, 0));     // L
    board.setzePixel(19, 12, CRGB(255, 96, 0));
    board.setzePixel(12, 11, CRGB::Green);                                        // S
    board.setzePixel(13, 11, CRGB::Green);
    board.setzePixel(11, 12, CRGB::Green);
    board.setzePixel(12, 12, CRGB::Green);
    // fallendes T (Animation)
    const int y = Hauptmenue::VORSCHAU_Y_START + (millis() / 400) % 3;
    board.setzePixel(17, y, CRGB(160, 0, 255));
    board.setzePixel(18, y, CRGB(160, 0, 255));
    board.setzePixel(19, y, CRGB(160, 0, 255));
    board.setzePixel(18, y + 1, CRGB(160, 0, 255));
  }
}

// Startet das im Menue gewaehlte Spiel.
void spielStarten() {
  if (menue.getAuswahl() == EINTRAG_SNAKE) {
    snake.neustart();
    modus = SNAKE_SPIEL;
  } else {
    tetris.neustart();
    tetrisErgebnisGemeldet = false;
    modus = TETRIS_SPIEL;
  }
  letzteRichtung = MITTE;
  Serial.print("Spiel gestartet: ");
  Serial.println(menue.getName());
}

// Zurueck ins Hauptmenue (langer Tastendruck in einem Spiel).
void zumMenue() {
  modus = MENUE;
  letzteRichtung = MITTE;
  Serial.println("Zurueck im Hauptmenue.");
}

// Menue: Stick links/rechts blaettert (nur beim Auslenken, nicht dauernd), kurz druecken startet.
void menueSteuern(const JoystickWerte &werte, bool kurz) {
  const StickRichtung richtung = richtungAuswerten(werte.x, werte.y);
  if (richtung != letzteRichtung) {
    if (richtung == RECHTS) menue.naechster();
    if (richtung == LINKS) menue.vorheriger();
  }
  letzteRichtung = richtung;

  if (kurz) spielStarten();
}

// ---- Snake ----

// Snake: Stick lenkt, kurz druecken startet nach Game Over neu.
void snakeSteuern(const JoystickWerte &werte, bool kurz) {
  if (snake.istGameOver()) {
    if (kurz) snake.neustart();
    return;
  }

  switch (richtungAuswerten(werte.x, werte.y)) {
    case LINKS:  snake.setzeRichtung(Snake::LINKS); break;
    case RECHTS: snake.setzeRichtung(Snake::RECHTS); break;
    case OBEN:   snake.setzeRichtung(Snake::OBEN); break;
    case UNTEN:  snake.setzeRichtung(Snake::UNTEN); break;
    default: break;
  }
  snake.bewegen();
  if (snake.istGameOver()) {
    Serial.print("Snake Game Over – Laenge ");
    Serial.println(snake.getLaenge());
  }
}

// ---- Tetris ----

// Tetris: links/rechts sofort ein Feld, gehalten nach kurzer Pause wiederholt ("Auto-Repeat"),
// unten = schneller Fall, oben (nur beim Auslenken) = sofort fallen, kurz druecken = drehen.
void tetrisSteuern(const JoystickWerte &werte, bool kurz) {
  if (tetris.istGameOver()) {
    if (!tetrisErgebnisGemeldet) {
      tetrisErgebnisGemeldet = true;
      Serial.print("Tetris Game Over – Reihen ");
      Serial.print(tetris.getReihen());
      Serial.print(", Punkte ");
      Serial.print(tetris.getPunkte());
      Serial.print(", Level ");
      Serial.println(tetris.getLevel());
    }
    if (kurz && tetris.kannNeustarten()) {
      tetris.neustart();
      tetrisErgebnisGemeldet = false;
    }
    return;
  }

  const StickRichtung richtung = richtungImHochformat(werte);
  const unsigned long jetzt = millis();

  if (richtung == LINKS || richtung == RECHTS) {
    bool bewegen = false;
    if (richtung != letzteRichtung) {
      bewegen = true;
      wiederholIntervall = WIEDERHOLUNG_START_MS;
    } else if (jetzt - letzteWiederholung >= wiederholIntervall) {
      bewegen = true;
      wiederholIntervall = WIEDERHOLUNG_MS;
    }
    if (bewegen) {
      letzteWiederholung = jetzt;
      if (richtung == LINKS) tetris.links(); else tetris.rechts();
    }
  }

  tetris.setzeSchnellFall(richtung == UNTEN);
  if (richtung == OBEN && letzteRichtung != OBEN) tetris.harterFall();
  if (kurz) tetris.drehen();
  letzteRichtung = richtung;

  tetris.aktualisieren();
}

// ---- Zeichnen ----

// Zeichnet je nach Modus Menue, Snake oder Tetris neu.
void bildZeichnen() {
  board.loeschen();
  if (modus == MENUE) {
    menue.zeichnen(board, MENUE_FARBEN[menue.getAuswahl()]);
    vorschauZeichnen(menue.getAuswahl());
  } else if (modus == SNAKE_SPIEL) {
    if (snake.istGameOver()) {
      snake.zeichnen(board, CRGB::Red, CRGB::Red);
    } else {
      snake.zeichnen(board, CRGB::Green, CRGB::Orange);
    }
  } else {
    tetris.zeichnen(hochformat);
  }
  board.anzeigen();
}

// ---- Eingabe-Task ----
// Liest den Joystick alle 10 ms; Achsen und Tasterereignisse gehen ueber Queues an den Spiel-Task.
void eingabeTask(void *parameter) {
  for (;;) {
    joystick.check();
    JoystickWerte werte = { joystick.getX(), joystick.getY() };
    xQueueOverwrite(joystickQueue, &werte);

    uint8_t ereignis = 0;
    if (joystick.tasterWurdeKurzGedrueckt()) ereignis = KURZ_GEDRUECKT;
    if (joystick.tasterWurdeLangeGedrueckt()) ereignis = LANG_GEDRUECKT;
    if (ereignis != 0 && xQueueSend(tasterQueue, &ereignis, 0) != pdTRUE) {
      Serial.println("Warnung: Tasterereignis-Queue voll.");
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ---- Spiel-Task ----
// Holt die neuesten Eingaben, steuert den aktuellen Modus und zeichnet hoechstens alle 30 ms.
void spielTask(void *parameter) {
  JoystickWerte werte = { 2048, 2048 };
  unsigned long letzterBildaufbau = 0;

  for (;;) {
    xQueueReceive(joystickQueue, &werte, 0);

    bool kurz = false;
    bool lang = false;
    uint8_t ereignis;
    while (xQueueReceive(tasterQueue, &ereignis, 0) == pdTRUE) {
      if (ereignis == KURZ_GEDRUECKT) kurz = true;
      if (ereignis == LANG_GEDRUECKT) lang = true;
    }

    if (lang && modus != MENUE) {
      zumMenue();
    } else if (modus == MENUE) {
      menueSteuern(werte, kurz);
    } else if (modus == SNAKE_SPIEL) {
      snakeSteuern(werte, kurz);
    } else {
      tetrisSteuern(werte, kurz);
    }

    if (millis() - letzterBildaufbau >= BILDINTERVALL_MS) {
      letzterBildaufbau = millis();
      bildZeichnen();
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// Initialisiert Pixelboard, Joystick und Queues und startet beide FreeRTOS-Tasks mit Fehlerpruefung.
void setup() {
  Serial.begin(115200);
  randomSeed(esp_random());   // echter Zufall vom ESP32 (fuer Futter und Tetris-Steine)
  board.begin();
  joystick.begin();

  joystickQueue = xQueueCreate(1, sizeof(JoystickWerte));
  tasterQueue = xQueueCreate(TASTER_QUEUE_LAENGE, sizeof(uint8_t));
  if (joystickQueue == nullptr || tasterQueue == nullptr) {
    Serial.println("Fehler: FreeRTOS-Queues konnten nicht angelegt werden.");
    while (true) vTaskDelay(pdMS_TO_TICKS(1000));
  }

  // Eingabe hat die hoehere Prioritaet, damit sie nicht von der Anzeige blockiert wird.
  TaskHandle_t eingabeTaskHandle = nullptr;
  if (xTaskCreate(eingabeTask, "Eingabe", 2048, NULL, 2, &eingabeTaskHandle) != pdPASS) {
    Serial.println("Fehler: Eingabe-Task konnte nicht gestartet werden.");
    while (true) vTaskDelay(pdMS_TO_TICKS(1000));
  }

  if (xTaskCreate(spielTask, "Spiel", 4096, NULL, 1, NULL) != pdPASS) {
    vTaskDelete(eingabeTaskHandle);
    Serial.println("Fehler: Spiel-Task konnte nicht gestartet werden.");
    while (true) vTaskDelay(pdMS_TO_TICKS(1000));
  }

  Serial.println("Spielesammlung gestartet: Stick links/rechts = Spiel waehlen, kurz druecken = starten,");
  Serial.println("im Spiel 1 s druecken = zurueck ins Menue. Tetris im Hochformat spielen.");
}

// Beendet den nicht mehr benoetigten Arduino-loop-Task; die Arbeit laeuft in den FreeRTOS-Tasks.
void loop() {
  vTaskDelete(NULL);
}

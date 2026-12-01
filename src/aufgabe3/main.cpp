//////////////////////////////////////////////
// ---- Aufgabe 3: Snake auf dem Pixelboard 32x16 (2 Panels, oben GPIO 25, unten GPIO 26) ----
// Umgebung in PlatformIO: env:aufgabe3 (siehe documentation/platformio.md)
// Steuerung mit Joystick (SW 14, X 34, Y 35, siehe documentation/hardware.md):
//   Stick links/rechts/oben/unten -> Richtung der Schlange
//   Stick kurz druecken           -> Neustart nach Game Over
// Die Schlange faehrt von selbst; Futter (orange) macht sie laenger und schneller.
//
// FreeRTOS: zwei Tasks (siehe documentation/uml.md)
//   Taster-Task: liest Taster/Achsen alle 10 ms und uebergibt sie ueber FreeRTOS-Queues
//   Spiel-Task:  liest Queue-Daten, bewegt die Schlange und aktualisiert das Bild alle 30 ms
// Der Spiel-Task ist der einzige, der Snake und Pixelboard benutzt (kein Mutex noetig).
//////////////////////////////////////////////

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "Pixelboard.h"
#include "Joystick.h"
#include "Snake.h"

// ---- Joystick (siehe documentation/hardware.md) ----
#define JOY_SW 14
#define JOY_X  34
#define JOY_Y  35

// Totzone um die Ruhestellung (ca. 1800..2000): erst ausserhalb davon zaehlt eine Auslenkung
const int SCHWELLE_KLEIN = 1500;   // darunter: links bzw. oben
const int SCHWELLE_GROSS = 2500;   // darueber: rechts bzw. unten
const unsigned long BILDINTERVALL_MS = 30;
const uint8_t TASTER_QUEUE_LAENGE = 4;

struct JoystickWerte {
  int x;
  int y;
};

Pixelboard board;
Joystick joystick(JOY_SW, JOY_X, JOY_Y);
Snake snake;

// Die Achsen-Queue enthaelt immer nur den neuesten Messwert; Tastendruecke bleiben als Ereignisse erhalten.
QueueHandle_t joystickQueue = nullptr;
QueueHandle_t tasterQueue = nullptr;

// Liest den Joystick und gibt die Richtung an die Schlange weiter.
// Gewertet wird die Achse, die weiter aus der Mitte ausgelenkt ist – so funktioniert auch schraeges Druecken.
// In der Totzone passiert nichts (Schlange faehrt geradeaus weiter).
void richtungVomJoystick(const JoystickWerte &werte) {
  const int MITTE = 2048;
  int x = werte.x;
  int y = werte.y;
  bool xAusgelenkt = (x < SCHWELLE_KLEIN || x > SCHWELLE_GROSS);
  bool yAusgelenkt = (y < SCHWELLE_KLEIN || y > SCHWELLE_GROSS);

  if (xAusgelenkt && (!yAusgelenkt || abs(x - MITTE) >= abs(y - MITTE))) {
    snake.setzeRichtung(x > SCHWELLE_GROSS ? Snake::RECHTS : Snake::LINKS);
  } else if (yAusgelenkt) {
    snake.setzeRichtung(y > SCHWELLE_GROSS ? Snake::UNTEN : Snake::OBEN);
  }
}

// ---- Taster-Task ----
// Liest Taster und Achsen; Messwerte und Tastendruck werden thread-sicher an den Spiel-Task uebergeben.
void tasterTask(void *parameter) {
  for (;;) {
    joystick.check();
    JoystickWerte werte = { joystick.getX(), joystick.getY() };
    xQueueOverwrite(joystickQueue, &werte);

    if (joystick.tasterWurdeKurzGedrueckt()) {
      const uint8_t tastendruck = 1;
      if (xQueueSend(tasterQueue, &tastendruck, 0) != pdTRUE) {
        Serial.println("Warnung: Tasterereignis-Queue voll.");
      }
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ---- Spiel-Task ----
// Liest Queue-Snapshots, steuert die Schlange und aktualisiert das LED-Bild hoechstens alle 30 ms.
void spielTask(void *parameter) {
  JoystickWerte aktuelleWerte = { 2048, 2048 };
  uint8_t tastendruck;
  unsigned long letzterBildaufbau = 0;

  for (;;) {
    xQueueReceive(joystickQueue, &aktuelleWerte, 0);
    const bool kurzerTastendruck = xQueueReceive(tasterQueue, &tastendruck, 0) == pdTRUE;

    if (kurzerTastendruck) {
      if (snake.istGameOver()) {
        snake.neustart();
        Serial.println("Neustart");
      }
    }

    if (!snake.istGameOver()) {
      richtungVomJoystick(aktuelleWerte);
      snake.bewegen();
      if (snake.istGameOver()) {
        Serial.print("Game Over – Laenge ");
        Serial.println(snake.getLaenge());
      }
    }

    if (millis() - letzterBildaufbau >= BILDINTERVALL_MS) {
      letzterBildaufbau = millis();
      board.loeschen();
      if (snake.istGameOver()) {
        snake.zeichnen(board, CRGB::Red, CRGB::Red);
      } else {
        snake.zeichnen(board, CRGB::Green, CRGB::Orange);
      }
      board.anzeigen();
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// Initialisiert Pixelboard, Joystick und Queues und startet beide FreeRTOS-Tasks mit Fehlerpruefung.
void setup() {
  Serial.begin(115200);
  randomSeed(micros());
  board.begin();
  joystick.begin();
  snake.neustart();

  joystickQueue = xQueueCreate(1, sizeof(JoystickWerte));
  tasterQueue = xQueueCreate(TASTER_QUEUE_LAENGE, sizeof(uint8_t));
  if (joystickQueue == nullptr || tasterQueue == nullptr) {
    Serial.println("Fehler: FreeRTOS-Queues konnten nicht angelegt werden.");
    while (true) vTaskDelay(pdMS_TO_TICKS(1000));
  }

  // xTaskCreate(Funktion, Name, Stackgroesse in Byte, Parameter, Prioritaet, Handle)
  // Taster hat die hoehere Prioritaet, damit er nicht von der Anzeige blockiert wird.
  TaskHandle_t tasterTaskHandle = nullptr;
  if (xTaskCreate(tasterTask, "Taster", 2048, NULL, 2, &tasterTaskHandle) != pdPASS) {
    Serial.println("Fehler: Taster-Task konnte nicht gestartet werden.");
    while (true) vTaskDelay(pdMS_TO_TICKS(1000));
  }

  if (xTaskCreate(spielTask, "Spiel", 4096, NULL, 1, NULL) != pdPASS) {
    vTaskDelete(tasterTaskHandle);
    Serial.println("Fehler: Spiel-Task konnte nicht gestartet werden.");
    while (true) vTaskDelay(pdMS_TO_TICKS(1000));
  }

  Serial.println("Snake gestartet (FreeRTOS-Queues): Stick lenkt, kurz druecken = Neustart nach Game Over.");
}

// Beendet den nicht mehr benoetigten Arduino-loop-Task; die Arbeit laeuft in den FreeRTOS-Tasks.
void loop() {
  // Die Arbeit erledigen die beiden Tasks – der Arduino-loop-Task wird nicht gebraucht.
  vTaskDelete(NULL);
}

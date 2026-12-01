// Aufgabe 4: Pixel-Kegeln als erster Spielprototyp fuer Motion-Spielideen.
// Umgebung: env:aufgabe4 (siehe platformio.ini).
// Joystick: SW 14, X 34, Y 35; Pixelboard: oben GPIO 25, unten GPIO 26.

#include <Arduino.h>
#include "Pixelboard.h"
#include "Joystick.h"

const uint8_t JOY_SW = 14;
const uint8_t JOY_X = 34;
const uint8_t JOY_Y = 35;
const unsigned long BILDINTERVALL_MS = 50;
const unsigned long BLINKINTERVALL_MS = 120;
const unsigned long TREFFERANZEIGE_MS = 900;
const int ANZAHL_FRAMES = 5;

struct Kegel {
  int x;
  int y;
  bool umgeworfen;
};

enum Spielzustand {
  ZIELEN,
  BALL_ROLLT,
  TREFFER_ANZEIGEN,
  RUNDE_FERTIG,
  SPIEL_FERTIG
};

Pixelboard board;
Joystick joystick(JOY_SW, JOY_X, JOY_Y);

Kegel kegel[10] = {
  {26, 8, false},
  {27, 7, false}, {27, 9, false},
  {28, 6, false}, {28, 8, false}, {28, 10, false},
  {29, 5, false}, {29, 7, false}, {29, 9, false}, {29, 11, false}
};

Spielzustand zustand = ZIELEN;
int zielY = 8;
int wurfstaerke = 2;
int ballX = 2;
int wurfEndeX = 28;
int trefferDieseRunde = 0;
int punktestand = 0;
int frameNummer = 1;
int wurfNummer = 1;
bool trefferBerechnet = false;
unsigned long letzterBildaufbau = 0;
unsigned long letzterBallSchritt = 0;
unsigned long trefferStart = 0;

// Liest X als Zielzeile und Y als Wurfstaerke ein.
void joystickAuswerten() {
  zielY = map(joystick.getX(), 0, 4095, 11, 4);
  zielY = constrain(zielY, 4, 11);

  wurfstaerke = map(joystick.getY(), 0, 4095, 1, 4);
  wurfstaerke = constrain(wurfstaerke, 1, 4);
}

// Setzt alle zehn Kegel fuer einen neuen Frame aufrecht.
void kegelZuruecksetzen() {
  for (int i = 0; i < 10; i++) {
    kegel[i].umgeworfen = false;
  }
  trefferDieseRunde = 0;
  trefferBerechnet = false;
}

// Startet den Ballwurf mit dem zuletzt eingelesenen Ziel und der Wurfstaerke.
void wurfStarten() {
  ballX = 2;
  wurfEndeX = 26 + wurfstaerke;
  trefferBerechnet = false;
  letzterBallSchritt = millis();
  zustand = BALL_ROLLT;

  Serial.print("Frame ");
  Serial.print(frameNummer);
  Serial.print(", Wurf ");
  Serial.print(wurfNummer);
  Serial.print(": Zielzeile ");
  Serial.print(zielY);
  Serial.print(", Staerke ");
  Serial.println(wurfstaerke);
}

// Bewegt den Ball zeitgesteuert und startet am Ende die Trefferanimation.
void ballBewegen() {
  const unsigned long schrittIntervall = 190 - (wurfstaerke * 30);
  if (millis() - letzterBallSchritt < schrittIntervall) return;

  letzterBallSchritt = millis();
  ballX++;

  if (ballX >= wurfEndeX) {
    zustand = TREFFER_ANZEIGEN;
    trefferStart = millis();
  }
}

// Wertet den Wurf reproduzierbar aus: Staerke vergroessert Reichweite und Trefferkorridor.
void trefferBerechnen() {
  const int trefferRadius = wurfstaerke - 1;
  trefferDieseRunde = 0;

  for (int i = 0; i < 10; i++) {
    if (kegel[i].umgeworfen) continue;
    const bool imKorridor = abs(kegel[i].y - zielY) <= trefferRadius;
    const bool inReichweite = kegel[i].x <= wurfEndeX;
    if (imKorridor && inReichweite) {
      kegel[i].umgeworfen = true;
      trefferDieseRunde++;
    }
  }

  punktestand += trefferDieseRunde;
  Serial.print("Getroffene Kegel: ");
  Serial.print(trefferDieseRunde);
  Serial.print("; Punktestand: ");
  Serial.println(punktestand);
}

// Zaehlt, wie viele Kegel im aktuellen Frame bereits umgeworfen wurden.
int umgeworfeneKegelZaehlen() {
  int anzahl = 0;
  for (int i = 0; i < 10; i++) {
    if (kegel[i].umgeworfen) anzahl++;
  }
  return anzahl;
}

// Waehlt den zweiten Wurf, den naechsten Frame oder den Spielabschluss aus.
void nachErgebnisWeiter() {
  const int umgeworfeneKegel = umgeworfeneKegelZaehlen();

  if (wurfNummer == 1 && umgeworfeneKegel < 10) {
    wurfNummer = 2;
    zustand = ZIELEN;
    Serial.println("Zweiter Wurf: X/Y einstellen und kurz druecken.");
    return;
  }

  frameNummer++;
  if (frameNummer > ANZAHL_FRAMES) {
    zustand = SPIEL_FERTIG;
    Serial.print("Spiel beendet. Gesamtpunktestand: ");
    Serial.println(punktestand);
    return;
  }

  wurfNummer = 1;
  kegelZuruecksetzen();
  zustand = ZIELEN;
  Serial.print("Neuer Frame: ");
  Serial.println(frameNummer);
}

// Setzt Frame, Wurf, Punktestand und Kegel fuer ein neues Spiel zurueck.
void spielNeustarten() {
  frameNummer = 1;
  wurfNummer = 1;
  punktestand = 0;
  kegelZuruecksetzen();
  zustand = ZIELEN;
  Serial.println("Neues Spiel gestartet.");
}

// Zeichnet Bahn, Zielmarkierung, Staerke, Kegel und Ball auf das Pixelboard.
void spielZeichnen() {
  board.loeschen();

  for (int x = 0; x < Pixelboard::BREITE; x += 2) {
    board.setzePixel(x, 3, CRGB(0, 18, 0));
    board.setzePixel(x, 12, CRGB(0, 18, 0));
  }

  for (int i = 0; i < wurfstaerke; i++) {
    board.setzePixel(i, 0, CRGB::Orange);
  }
  for (int i = 0; i < frameNummer && i < ANZAHL_FRAMES; i++) {
    board.setzePixel(7 + i, 0, CRGB::Blue);
  }
  for (int i = 0; i < wurfNummer; i++) {
    board.setzePixel(14 + i, 0, CRGB::Purple);
  }
  for (int i = 0; i < punktestand && i < Pixelboard::BREITE; i++) {
    board.setzePixel(i, 15, CRGB::Green);
  }

  if (zustand == ZIELEN) {
    board.setzePixel(23, zielY, CRGB::Yellow);
    board.setzePixel(2, zielY, CRGB::Blue);
  } else if (zustand == BALL_ROLLT) {
    board.setzePixel(ballX, zielY, CRGB::Blue);
  }

  const bool trefferBlinkt = zustand == TREFFER_ANZEIGEN &&
      ((millis() / BLINKINTERVALL_MS) % 2 == 0);

  for (int i = 0; i < 10; i++) {
    if (!kegel[i].umgeworfen) {
      board.setzePixel(kegel[i].x, kegel[i].y, CRGB::White);
    } else if (trefferBlinkt || zustand == RUNDE_FERTIG || zustand == SPIEL_FERTIG) {
      board.setzePixel(kegel[i].x, kegel[i].y, CRGB::Red);
    }
  }

  board.anzeigen();
}

// Initialisiert Joystick und Pixelboard und startet die erste Runde.
void setup() {
  Serial.begin(115200);
  board.begin();
  joystick.begin();
  kegelZuruecksetzen();
  Serial.println("Pixel-Kegeln: 5 Frames, bis zu 2 Wuerfe je Frame.");
  Serial.println("X zielt, Y waehlt Staerke, kurz druecken wirft.");
}

// Liest Eingaben, steuert die Zustandsmaschine und zeichnet ohne blockierende Wartezeit.
void loop() {
  joystick.check();
  const bool kurzerDruck = joystick.tasterWurdeKurzGedrueckt();

  if (zustand == ZIELEN) {
    joystickAuswerten();
    if (kurzerDruck) wurfStarten();
  } else if (zustand == BALL_ROLLT) {
    ballBewegen();
  } else if (zustand == TREFFER_ANZEIGEN) {
    if (!trefferBerechnet) {
      trefferBerechnen();
      trefferBerechnet = true;
    }
    if (millis() - trefferStart >= TREFFERANZEIGE_MS) {
      zustand = RUNDE_FERTIG;
    }
  } else if (zustand == RUNDE_FERTIG && kurzerDruck) {
    nachErgebnisWeiter();
  } else if (zustand == SPIEL_FERTIG && kurzerDruck) {
    spielNeustarten();
  }

  if (millis() - letzterBildaufbau >= BILDINTERVALL_MS) {
    letzterBildaufbau = millis();
    spielZeichnen();
  }
}

//////////////////////////////////////////////
// ---- Hauptmenue-Klasse (Deklaration) ----
// Auswahlmenue im Querformat (32x16): zeigt den Namen des gewaehlten Eintrags (PixelSchrift),
// Pfeile links/rechts und unten einen Punkt pro Eintrag (der gewaehlte leuchtet hell).
// Die Liste laeuft im Kreis (nach dem letzten Eintrag kommt wieder der erste).
// Zeilen 8..13 bleiben frei fuer ein Vorschaubild, das das Hauptprogramm selbst zeichnet.
//
// Benutzung (siehe src/aufgabe5/main.cpp):
//   const char *const NAMEN[] = { "SNAKE", "TETRIS" };
//   Hauptmenue menue(NAMEN, 2);
//   menue.naechster();                       // Stick rechts
//   menue.zeichnen(board, CRGB::Green);
//   if (menue.getAuswahl() == 1) ...         // Tetris gewaehlt
//
// Implementierung: Hauptmenue.cpp
//////////////////////////////////////////////

#pragma once

#include <Arduino.h>
#include <FastLED.h>
#include "Zeichenflaeche.h"

class Hauptmenue {
  public:
    static const int TEXT_Y = 1;              // Zeile, in der der Name beginnt (5 Zeilen hoch)
    static const int VORSCHAU_Y_START = 8;    // erste Zeile fuer das Vorschaubild
    static const int VORSCHAU_Y_ENDE = 13;    // letzte Zeile fuer das Vorschaubild

  private:
    const char *const *namen;   // Namen der Eintraege (werden nicht kopiert)
    int anzahl;                 // Anzahl der Eintraege
    int auswahl;                // aktuell gewaehlter Eintrag (0..anzahl-1)

  public:
    // Konstruktor: merkt sich die Namensliste; der erste Eintrag ist gewaehlt.
    Hauptmenue(const char *const *eintraege, int anzahlEintraege);

    // Waehlt den naechsten Eintrag (nach dem letzten wieder den ersten).
    void naechster();

    // Waehlt den vorherigen Eintrag (vor dem ersten wieder den letzten).
    void vorheriger();

    // Liefert die Nummer des gewaehlten Eintrags (0..anzahl-1).
    int getAuswahl();

    // Liefert den Namen des gewaehlten Eintrags.
    const char *getName();

    // Zeichnet Name (in textFarbe), Pfeile und Positionspunkte. Sichtbar erst nach board.anzeigen().
    void zeichnen(Zeichenflaeche &flaeche, CRGB textFarbe);
};

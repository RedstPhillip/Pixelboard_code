//////////////////////////////////////////////
// ---- PixelSchrift-Klasse (Deklaration) ----
// Winzige 3x5-Pixel-Schrift (A-Z, 0-9, Leerzeichen) fuer kurze Texte und Zahlen
// auf einer beliebigen Zeichenflaeche (Pixelboard quer oder Hochformat).
// Jedes Zeichen ist 3 Pixel breit und 5 hoch, dazwischen 1 Pixel Abstand
// -> auf 32 Pixel Breite passen 8 Zeichen, auf 16 Pixel 4 Ziffern.
// Nur statische Methoden (kein Objekt noetig): PixelSchrift::zeichneText(board, 0, 0, "SNAKE", CRGB::Green);
// Implementierung: PixelSchrift.cpp
//////////////////////////////////////////////

#pragma once

#include <Arduino.h>
#include <FastLED.h>
#include "Zeichenflaeche.h"

class PixelSchrift {
  public:
    static const int ZEICHEN_BREITE = 3;
    static const int ZEICHEN_HOEHE = 5;
    static const int ABSTAND = 1;

  private:
    // Liefert die 5 Zeilen (je 3 Bit, Bit 2 = linke Spalte) des Zeichens oder nullptr,
    // wenn das Zeichen nicht in der Schrift enthalten ist (wird dann leer gezeichnet).
    static const uint8_t* muster(char zeichen);

  public:
    // Zeichnet ein Zeichen mit der linken oberen Ecke bei (x, y). Kleinbuchstaben werden zu Grossbuchstaben.
    static void zeichneZeichen(Zeichenflaeche &flaeche, int x, int y, char zeichen, CRGB farbe);

    // Liefert die Breite eines Textes in Pixeln (ohne Abstand nach dem letzten Zeichen).
    static int textBreite(const char *text);

    // Zeichnet einen Text mit der linken oberen Ecke bei (x, y).
    static void zeichneText(Zeichenflaeche &flaeche, int x, int y, const char *text, CRGB farbe);

    // Zeichnet einen Text waagrecht zentriert in Zeile y.
    static void zeichneTextZentriert(Zeichenflaeche &flaeche, int y, const char *text, CRGB farbe);

    // Zeichnet eine Zahl (>= 0) rechtsbuendig: die rechte Kante der letzten Ziffer liegt bei rechtsX.
    static void zeichneZahlRechtsbuendig(Zeichenflaeche &flaeche, int rechtsX, int y, long zahl, CRGB farbe);
};

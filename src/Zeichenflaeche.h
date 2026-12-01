//////////////////////////////////////////////
// ---- Zeichenflaeche (abstrakte Basisklasse / Interface) ----
// Alles, worauf man Pixel zeichnen kann: das Pixelboard im Querformat (32x16)
// oder dasselbe Board um 90° gedreht im Hochformat (16x32, Klasse Hochformat).
// Spiele und die PixelSchrift zeichnen nur auf eine Zeichenflaeche und muessen
// daher nicht wissen, wie das Board gerade gehalten wird (Polymorphie).
//
// Koordinaten immer: (0,0) = links oben, x nach rechts, y nach unten.
//////////////////////////////////////////////

#pragma once

#include <Arduino.h>
#include <FastLED.h>

class Zeichenflaeche {
  public:
    // Virtueller Destruktor, damit abgeleitete Klassen korrekt aufgeraeumt werden.
    virtual ~Zeichenflaeche() {}

    // Liefert die Breite der Flaeche in Pixeln.
    virtual int getBreite() = 0;

    // Liefert die Hoehe der Flaeche in Pixeln.
    virtual int getHoehe() = 0;

    // Setzt das Pixel (x, y) auf die Farbe. Ausserhalb der Flaeche: wird ignoriert.
    virtual void setzePixel(int x, int y, CRGB farbe) = 0;
};

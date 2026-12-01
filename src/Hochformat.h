//////////////////////////////////////////////
// ---- Hochformat-Klasse (Deklaration) ----
// Das Pixelboard (32x16) um 90° gedreht als Flaeche 16 breit x 32 hoch – z. B. fuer Tetris.
// Ist eine Zeichenflaeche (Vererbung) und benutzt das Pixelboard (Aggregation: Referenz, kein eigenes Board).
// Koordinaten wie gewohnt: (0,0) = links oben im Hochformat, x nach rechts (0..15), y nach unten (0..31).
//
// Benutzung:
//   Hochformat hochformat(board, true);           // Board im Uhrzeigersinn gedreht
//   hochformat.setzePixel(3, 30, CRGB::Blue);     // danach board.anzeigen()
//
// Im Uhrzeigersinn  = die bisherige LINKE Kante des Boards ist jetzt oben.
// Gegen Uhrzeigersinn = die bisherige RECHTE Kante des Boards ist jetzt oben.
// Implementierung: Hochformat.cpp
//////////////////////////////////////////////

#pragma once

#include "Zeichenflaeche.h"
#include "Pixelboard.h"

class Hochformat : public Zeichenflaeche {
  public:
    static const int BREITE = Pixelboard::HOEHE;   // 16
    static const int HOEHE = Pixelboard::BREITE;   // 32

  private:
    Pixelboard &board;      // das eigentliche Board (Querformat)
    bool imUhrzeigersinn;   // Drehrichtung, siehe oben

  public:
    // Konstruktor: merkt sich das Board und die Drehrichtung (kein Hardwarezugriff).
    Hochformat(Pixelboard &pixelboard, bool uhrzeigersinn = true);

    // Liefert die Breite im Hochformat (16).
    int getBreite() override;

    // Liefert die Hoehe im Hochformat (32).
    int getHoehe() override;

    // Rechnet (x, y) im Hochformat in Board-Koordinaten um und setzt dort das Pixel.
    // Ausserhalb von 16x32: wird ignoriert. Sichtbar erst nach board.anzeigen().
    void setzePixel(int x, int y, CRGB farbe) override;
};

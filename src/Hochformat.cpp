//////////////////////////////////////////////
// ---- Hochformat-Klasse (Implementierung) ----
// Deklaration und Benutzung: Hochformat.h
//////////////////////////////////////////////

#include "Hochformat.h"

// Konstruktor: merkt sich das Board und die Drehrichtung (kein Hardwarezugriff).
Hochformat::Hochformat(Pixelboard &pixelboard, bool uhrzeigersinn)
  : board(pixelboard), imUhrzeigersinn(uhrzeigersinn) {
}

// Liefert die Breite im Hochformat (16).
int Hochformat::getBreite() {
  return BREITE;
}

// Liefert die Hoehe im Hochformat (32).
int Hochformat::getHoehe() {
  return HOEHE;
}

// Rechnet (x, y) im Hochformat in Board-Koordinaten (Querformat 32x16) um:
//   Im Uhrzeigersinn gedreht:      Board-x = y,      Board-y = 15 - x
//   Gegen den Uhrzeigersinn:       Board-x = 31 - y, Board-y = x
void Hochformat::setzePixel(int x, int y, CRGB farbe) {
  if (x < 0 || x >= BREITE || y < 0 || y >= HOEHE) return;

  if (imUhrzeigersinn) {
    board.setzePixel(y, (Pixelboard::HOEHE - 1) - x, farbe);
  } else {
    board.setzePixel((Pixelboard::BREITE - 1) - y, x, farbe);
  }
}

//////////////////////////////////////////////
// ---- PixelSchrift-Klasse (Implementierung) ----
// Deklaration und Benutzung: PixelSchrift.h
//////////////////////////////////////////////

#include "PixelSchrift.h"

// Muster der Ziffern 0-9: 5 Zeilen, je 3 Bit (0b100 = linke, 0b001 = rechte Spalte)
static const uint8_t ZIFFERN[10][5] = {
  {0b111, 0b101, 0b101, 0b101, 0b111},  // 0
  {0b010, 0b110, 0b010, 0b010, 0b111},  // 1
  {0b111, 0b001, 0b111, 0b100, 0b111},  // 2
  {0b111, 0b001, 0b111, 0b001, 0b111},  // 3
  {0b101, 0b101, 0b111, 0b001, 0b001},  // 4
  {0b111, 0b100, 0b111, 0b001, 0b111},  // 5
  {0b111, 0b100, 0b111, 0b101, 0b111},  // 6
  {0b111, 0b001, 0b010, 0b010, 0b010},  // 7
  {0b111, 0b101, 0b111, 0b101, 0b111},  // 8
  {0b111, 0b101, 0b111, 0b001, 0b111},  // 9
};

// Muster der Buchstaben A-Z
static const uint8_t BUCHSTABEN[26][5] = {
  {0b010, 0b101, 0b111, 0b101, 0b101},  // A
  {0b110, 0b101, 0b110, 0b101, 0b110},  // B
  {0b011, 0b100, 0b100, 0b100, 0b011},  // C
  {0b110, 0b101, 0b101, 0b101, 0b110},  // D
  {0b111, 0b100, 0b110, 0b100, 0b111},  // E
  {0b111, 0b100, 0b110, 0b100, 0b100},  // F
  {0b011, 0b100, 0b101, 0b101, 0b011},  // G
  {0b101, 0b101, 0b111, 0b101, 0b101},  // H
  {0b111, 0b010, 0b010, 0b010, 0b111},  // I
  {0b001, 0b001, 0b001, 0b101, 0b010},  // J
  {0b101, 0b101, 0b110, 0b101, 0b101},  // K
  {0b100, 0b100, 0b100, 0b100, 0b111},  // L
  {0b101, 0b111, 0b111, 0b101, 0b101},  // M
  {0b110, 0b101, 0b101, 0b101, 0b101},  // N
  {0b010, 0b101, 0b101, 0b101, 0b010},  // O
  {0b110, 0b101, 0b110, 0b100, 0b100},  // P
  {0b010, 0b101, 0b101, 0b110, 0b011},  // Q
  {0b110, 0b101, 0b110, 0b101, 0b101},  // R
  {0b011, 0b100, 0b010, 0b001, 0b110},  // S
  {0b111, 0b010, 0b010, 0b010, 0b010},  // T
  {0b101, 0b101, 0b101, 0b101, 0b111},  // U
  {0b101, 0b101, 0b101, 0b101, 0b010},  // V
  {0b101, 0b101, 0b111, 0b111, 0b101},  // W
  {0b101, 0b101, 0b010, 0b101, 0b101},  // X
  {0b101, 0b101, 0b010, 0b010, 0b010},  // Y
  {0b111, 0b001, 0b010, 0b100, 0b111},  // Z
};

// Liefert die 5 Zeilen des Zeichens oder nullptr (z. B. Leerzeichen oder unbekanntes Zeichen).
const uint8_t* PixelSchrift::muster(char zeichen) {
  if (zeichen >= '0' && zeichen <= '9') return ZIFFERN[zeichen - '0'];
  if (zeichen >= 'a' && zeichen <= 'z') zeichen = zeichen - 'a' + 'A';
  if (zeichen >= 'A' && zeichen <= 'Z') return BUCHSTABEN[zeichen - 'A'];
  return nullptr;
}

// Zeichnet ein Zeichen mit der linken oberen Ecke bei (x, y).
void PixelSchrift::zeichneZeichen(Zeichenflaeche &flaeche, int x, int y, char zeichen, CRGB farbe) {
  const uint8_t *zeilen = muster(zeichen);
  if (zeilen == nullptr) return;

  for (int zeile = 0; zeile < ZEICHEN_HOEHE; zeile++) {
    for (int spalte = 0; spalte < ZEICHEN_BREITE; spalte++) {
      // Bit 2 = linke Spalte, Bit 0 = rechte Spalte
      if (zeilen[zeile] & (0b100 >> spalte)) {
        flaeche.setzePixel(x + spalte, y + zeile, farbe);
      }
    }
  }
}

// Liefert die Breite eines Textes in Pixeln (ohne Abstand nach dem letzten Zeichen).
int PixelSchrift::textBreite(const char *text) {
  int anzahl = strlen(text);
  if (anzahl == 0) return 0;
  return anzahl * (ZEICHEN_BREITE + ABSTAND) - ABSTAND;
}

// Zeichnet einen Text mit der linken oberen Ecke bei (x, y).
void PixelSchrift::zeichneText(Zeichenflaeche &flaeche, int x, int y, const char *text, CRGB farbe) {
  for (int i = 0; text[i] != '\0'; i++) {
    zeichneZeichen(flaeche, x + i * (ZEICHEN_BREITE + ABSTAND), y, text[i], farbe);
  }
}

// Zeichnet einen Text waagrecht zentriert in Zeile y.
void PixelSchrift::zeichneTextZentriert(Zeichenflaeche &flaeche, int y, const char *text, CRGB farbe) {
  int x = (flaeche.getBreite() - textBreite(text)) / 2;
  zeichneText(flaeche, x, y, text, farbe);
}

// Zeichnet eine Zahl (>= 0) rechtsbuendig: die rechte Kante der letzten Ziffer liegt bei rechtsX.
void PixelSchrift::zeichneZahlRechtsbuendig(Zeichenflaeche &flaeche, int rechtsX, int y, long zahl, CRGB farbe) {
  char puffer[12];
  snprintf(puffer, sizeof(puffer), "%ld", zahl < 0 ? 0L : zahl);
  zeichneText(flaeche, rechtsX + 1 - textBreite(puffer), y, puffer, farbe);
}

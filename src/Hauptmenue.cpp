//////////////////////////////////////////////
// ---- Hauptmenue-Klasse (Implementierung) ----
// Deklaration und Benutzung: Hauptmenue.h
//////////////////////////////////////////////

#include "Hauptmenue.h"
#include "PixelSchrift.h"

// Konstruktor: merkt sich die Namensliste; der erste Eintrag ist gewaehlt.
Hauptmenue::Hauptmenue(const char *const *eintraege, int anzahlEintraege) {
  namen = eintraege;
  anzahl = anzahlEintraege;
  auswahl = 0;
}

// Waehlt den naechsten Eintrag (nach dem letzten wieder den ersten).
void Hauptmenue::naechster() {
  auswahl = (auswahl + 1) % anzahl;
}

// Waehlt den vorherigen Eintrag (vor dem ersten wieder den letzten).
void Hauptmenue::vorheriger() {
  auswahl = (auswahl + anzahl - 1) % anzahl;
}

// Liefert die Nummer des gewaehlten Eintrags (0..anzahl-1).
int Hauptmenue::getAuswahl() {
  return auswahl;
}

// Liefert den Namen des gewaehlten Eintrags.
const char *Hauptmenue::getName() {
  return namen[auswahl];
}

// Zeichnet Name, Pfeile (< >) neben dem Namen und unten einen Punkt pro Eintrag.
// Die Pfeile pulsieren langsam, damit man sieht, dass man blaettern kann.
void Hauptmenue::zeichnen(Zeichenflaeche &flaeche, CRGB textFarbe) {
  const int breite = flaeche.getBreite();

  PixelSchrift::zeichneTextZentriert(flaeche, TEXT_Y, namen[auswahl], textFarbe);

  // Pfeile: "<" ganz links, ">" ganz rechts, auf Hoehe der Textmitte
  const uint8_t helligkeit = 60 + (sin8(millis() / 8) / 2);
  const CRGB pfeilFarbe = CRGB(helligkeit, helligkeit, helligkeit);
  const int mitte = TEXT_Y + 2;
  flaeche.setzePixel(1, mitte - 1, pfeilFarbe);
  flaeche.setzePixel(0, mitte, pfeilFarbe);
  flaeche.setzePixel(1, mitte + 1, pfeilFarbe);
  flaeche.setzePixel(breite - 2, mitte - 1, pfeilFarbe);
  flaeche.setzePixel(breite - 1, mitte, pfeilFarbe);
  flaeche.setzePixel(breite - 2, mitte + 1, pfeilFarbe);

  // Positionspunkte in der untersten Zeile, je 2 Pixel Abstand, zentriert
  const int punkteBreite = anzahl * 2 - 1;
  const int startX = (breite - punkteBreite) / 2;
  const int y = flaeche.getHoehe() - 1;
  for (int i = 0; i < anzahl; i++) {
    flaeche.setzePixel(startX + i * 2, y, i == auswahl ? CRGB::White : CRGB(40, 40, 40));
  }
}

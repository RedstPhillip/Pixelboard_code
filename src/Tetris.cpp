//////////////////////////////////////////////
// ---- Tetris-Klasse (Implementierung) ----
// Deklaration, Bildaufteilung und Benutzung: Tetris.h
//////////////////////////////////////////////

#include "Tetris.h"
#include "PixelSchrift.h"

// 4x4-Masken je Stein und Drehung (im Uhrzeigersinn). Eine Hex-Ziffer = eine Zeile, 8 = linke Spalte.
// Beispiel T, Drehung 0: 0x4E00 -> Zeile 0 = 0100 (.X..), Zeile 1 = 1110 (XXX.)
const uint16_t Tetris::FORMEN[ANZAHL_STEINE][4] = {
  {0x0F00, 0x2222, 0x00F0, 0x4444},  // I
  {0x6600, 0x6600, 0x6600, 0x6600},  // O
  {0x4E00, 0x4640, 0x0E40, 0x4C40},  // T
  {0x6C00, 0x4620, 0x06C0, 0x8C40},  // S
  {0xC600, 0x2640, 0x0C60, 0x4C80},  // Z
  {0x8E00, 0x6440, 0x0E20, 0x44C0},  // J
  {0x2E00, 0x4460, 0x0E80, 0xC440},  // L
};

// Klassische Farben: I tuerkis, O gelb, T lila, S gruen, Z rot, J blau, L orange
const uint32_t Tetris::FARBEN[ANZAHL_STEINE] = {
  0x00FFFF, 0xFFD000, 0xA000FF, 0x00FF00, 0xFF0000, 0x0030FF, 0xFF6000
};

// Punkte fuer 0, 1, 2, 3 oder 4 gleichzeitig geloeschte Reihen (mal Level)
static const unsigned int PUNKTE_FUER_REIHEN[5] = {0, 100, 300, 500, 800};

// Konstruktor: legt das Spiel an, ohne es zu starten (noch kein Hardwarezugriff).
Tetris::Tetris() {
  memset(feld, 0, sizeof(feld));
  memset(volleReihe, 0, sizeof(volleReihe));
  steinArt = 0;
  drehung = 0;
  steinX = 0;
  steinY = 0;
  naechsterStein = 0;
  beutelPosition = ANZAHL_STEINE;
  zustand = GAME_OVER;   // bis neustart() aufgerufen wird
  schnellFall = false;
  letzterFall = 0;
  animationStart = 0;
  gameOverZeit = 0;
  punkte = 0;
  reihen = 0;
  level = 1;
}

// Startet ein neues Spiel: leeres Feld, Punkte 0, Level 1, neuer Beutel.
void Tetris::neustart() {
  memset(feld, 0, sizeof(feld));
  memset(volleReihe, 0, sizeof(volleReihe));
  punkte = 0;
  reihen = 0;
  level = 1;
  schnellFall = false;
  beutelPosition = ANZAHL_STEINE;   // Beutel leer -> wird beim Ziehen neu gemischt
  zustand = FALLEN;
  naechsterStein = ausBeutelZiehen();
  neuerStein();
}

// Liefert true, wenn die Maske von Stein art in Drehung dreh an Zeile/Spalte (0..3) belegt ist.
bool Tetris::zelleBelegt(int art, int dreh, int zeile, int spalte) {
  return FORMEN[art][dreh] & (0x8000 >> (zeile * 4 + spalte));
}

// Liefert true, wenn der Stein an dieser Position in das Feld passt.
// Zellen oberhalb des Feldes (y < 0) sind erlaubt, damit neue Steine "von oben" kommen koennen.
bool Tetris::passt(int art, int dreh, int x, int y) {
  for (int zeile = 0; zeile < 4; zeile++) {
    for (int spalte = 0; spalte < 4; spalte++) {
      if (!zelleBelegt(art, dreh, zeile, spalte)) continue;
      const int feldX = x + spalte;
      const int feldY = y + zeile;
      if (feldX < 0 || feldX >= FELD_BREITE || feldY >= FELD_HOEHE) return false;
      if (feldY >= 0 && feld[feldY][feldX] != 0) return false;
    }
  }
  return true;
}

// Nimmt den naechsten Stein aus dem 7er-Beutel; ist er leer, wird er neu befuellt und gemischt
// (Fisher-Yates). So kommt jeder Stein in 7 Zuegen genau einmal – keine langen "I-Duerren".
int Tetris::ausBeutelZiehen() {
  if (beutelPosition >= ANZAHL_STEINE) {
    for (int i = 0; i < ANZAHL_STEINE; i++) beutel[i] = i;
    for (int i = ANZAHL_STEINE - 1; i > 0; i--) {
      const int j = random(i + 1);
      const uint8_t tausch = beutel[i];
      beutel[i] = beutel[j];
      beutel[j] = tausch;
    }
    beutelPosition = 0;
  }
  return beutel[beutelPosition++];
}

// Macht den Vorschau-Stein zum fallenden Stein (oben in der Mitte) und zieht eine neue Vorschau.
void Tetris::neuerStein() {
  steinArt = naechsterStein;
  naechsterStein = ausBeutelZiehen();
  drehung = 0;
  steinX = (FELD_BREITE - 4) / 2;   // 4x4-Maske mittig -> Spalten 3..6
  steinY = 0;
  letzterFall = millis();
  if (!passt(steinArt, drehung, steinX, steinY)) spielBeenden();
}

// Setzt das Spiel auf Game Over und merkt sich den Zeitpunkt.
void Tetris::spielBeenden() {
  zustand = GAME_OVER;
  gameOverZeit = millis();
}

// Schreibt den fallenden Stein ins Feld. Ragt er noch ueber das Feld hinaus -> Game Over.
// Sonst: volle Reihen markieren (-> Animation) oder direkt den naechsten Stein holen.
void Tetris::steinFestsetzen() {
  bool ueberDemFeld = false;
  for (int zeile = 0; zeile < 4; zeile++) {
    for (int spalte = 0; spalte < 4; spalte++) {
      if (!zelleBelegt(steinArt, drehung, zeile, spalte)) continue;
      const int feldY = steinY + zeile;
      if (feldY < 0) {
        ueberDemFeld = true;
      } else {
        feld[feldY][steinX + spalte] = steinArt + 1;
      }
    }
  }
  if (ueberDemFeld) {
    spielBeenden();
    return;
  }

  bool irgendeineVoll = false;
  for (int y = 0; y < FELD_HOEHE; y++) {
    volleReihe[y] = true;
    for (int x = 0; x < FELD_BREITE; x++) {
      if (feld[y][x] == 0) {
        volleReihe[y] = false;
        break;
      }
    }
    if (volleReihe[y]) irgendeineVoll = true;
  }

  if (irgendeineVoll) {
    zustand = REIHEN_ANIMATION;
    animationStart = millis();
  } else {
    neuerStein();
  }
}

// Entfernt alle als voll markierten Reihen: von unten nach oben werden nur die nicht vollen
// Reihen nach unten kopiert, oben wird mit leeren Reihen aufgefuellt. Danach Punkte und Level.
void Tetris::reihenEntfernen() {
  int ziel = FELD_HOEHE - 1;
  int anzahl = 0;
  for (int y = FELD_HOEHE - 1; y >= 0; y--) {
    if (volleReihe[y]) {
      anzahl++;
      volleReihe[y] = false;
      continue;
    }
    if (ziel != y) memcpy(feld[ziel], feld[y], FELD_BREITE);
    ziel--;
  }
  for (int y = ziel; y >= 0; y--) {
    memset(feld[y], 0, FELD_BREITE);
  }

  punkte += (unsigned long)PUNKTE_FUER_REIHEN[anzahl > 4 ? 4 : anzahl] * level;
  reihen += anzahl;
  level = reihen / REIHEN_PRO_LEVEL + 1;
}

// Liefert die aktuelle Fallzeit in ms (abhaengig von Level und Schnellfall).
unsigned long Tetris::fallzeit() {
  unsigned long abzug = (unsigned long)(level - 1) * FALLZEIT_PRO_LEVEL_MS;
  unsigned long zeit = START_FALLZEIT_MS - min(abzug, START_FALLZEIT_MS - MIN_FALLZEIT_MS);
  if (schnellFall && zeit > SCHNELLFALL_MS) zeit = SCHNELLFALL_MS;
  return zeit;
}

// Schiebt den Stein um ein Feld nach links (wenn Platz ist).
void Tetris::links() {
  if (zustand != FALLEN) return;
  if (passt(steinArt, drehung, steinX - 1, steinY)) steinX--;
}

// Schiebt den Stein um ein Feld nach rechts (wenn Platz ist).
void Tetris::rechts() {
  if (zustand != FALLEN) return;
  if (passt(steinArt, drehung, steinX + 1, steinY)) steinX++;
}

// Dreht den Stein im Uhrzeigersinn. Passt er nicht, wird er probeweise 1 bzw. 2 Felder
// nach links/rechts geschoben ("Wall Kick"); geht nichts davon, bleibt er wie er war.
void Tetris::drehen() {
  if (zustand != FALLEN) return;
  const int neueDrehung = (drehung + 1) % 4;
  const int versuche[5] = {0, -1, 1, -2, 2};
  for (int i = 0; i < 5; i++) {
    if (passt(steinArt, neueDrehung, steinX + versuche[i], steinY)) {
      drehung = neueDrehung;
      steinX += versuche[i];
      return;
    }
  }
}

// Laesst den Stein sofort ganz nach unten fallen und setzt ihn fest (2 Punkte pro Zeile).
void Tetris::harterFall() {
  if (zustand != FALLEN) return;
  int zeilen = 0;
  while (passt(steinArt, drehung, steinX, steinY + 1)) {
    steinY++;
    zeilen++;
  }
  punkte += 2 * zeilen;
  steinFestsetzen();
}

// true: Stein faellt schnell (Stick nach unten gehalten), false: normal.
void Tetris::setzeSchnellFall(bool aktiv) {
  schnellFall = aktiv;
}

// Laesst den Stein im Takt fallen und steuert die Reihen-Animation (nicht blockierend).
// Kann der Stein nicht weiter fallen, wird er beim naechsten Takt festgesetzt –
// bis dahin kann man ihn noch seitlich schieben.
void Tetris::aktualisieren() {
  if (zustand == GAME_OVER) return;

  if (zustand == REIHEN_ANIMATION) {
    if (millis() - animationStart >= ANIMATION_MS) {
      reihenEntfernen();
      zustand = FALLEN;
      neuerStein();
    }
    return;
  }

  if (millis() - letzterFall < fallzeit()) return;
  letzterFall = millis();

  if (passt(steinArt, drehung, steinX, steinY + 1)) {
    steinY++;
    if (schnellFall) punkte++;
  } else {
    steinFestsetzen();
  }
}

// Zeichnet alles auf die Flaeche (Hochformat 16x32, Aufteilung siehe Tetris.h).
void Tetris::zeichnen(Zeichenflaeche &flaeche) {
  // Waende links und rechts vom Spielfeld
  const CRGB wandFarbe = CRGB(40, 40, 90);
  for (int y = 0; y < FELD_HOEHE; y++) {
    flaeche.setzePixel(FELD_X - 1, FELD_Y + y, wandFarbe);
    flaeche.setzePixel(FELD_X + FELD_BREITE, FELD_Y + y, wandFarbe);
  }

  // Festgesetzte Steine; volle Reihen blinken weiss, bei Game Over alles dunkelrot
  const bool blinkAn = (millis() / 70) % 2 == 0;
  for (int y = 0; y < FELD_HOEHE; y++) {
    for (int x = 0; x < FELD_BREITE; x++) {
      if (feld[y][x] == 0) continue;
      CRGB farbe = CRGB(FARBEN[feld[y][x] - 1]);
      if (zustand == GAME_OVER) {
        farbe = CRGB(120, 0, 0);
      } else if (zustand == REIHEN_ANIMATION && volleReihe[y]) {
        farbe = blinkAn ? CRGB::White : CRGB::Black;
      }
      flaeche.setzePixel(FELD_X + x, FELD_Y + y, farbe);
    }
  }

  // Geisterstein (schwach) und fallender Stein
  if (zustand == FALLEN) {
    int geistY = steinY;
    while (passt(steinArt, drehung, steinX, geistY + 1)) geistY++;

    CRGB steinFarbe = CRGB(FARBEN[steinArt]);
    CRGB geistFarbe = steinFarbe;
    geistFarbe.nscale8(50);

    for (int zeile = 0; zeile < 4; zeile++) {
      for (int spalte = 0; spalte < 4; spalte++) {
        if (!zelleBelegt(steinArt, drehung, zeile, spalte)) continue;
        const int x = FELD_X + steinX + spalte;
        if (geistY + zeile >= 0) flaeche.setzePixel(x, FELD_Y + geistY + zeile, geistFarbe);
        if (steinY + zeile >= 0) flaeche.setzePixel(x, FELD_Y + steinY + zeile, steinFarbe);
      }
    }
  }

  // Oben: Anzahl der Reihen (bei Game Over blinkend)
  if (zustand != GAME_OVER || (millis() / 400) % 2 == 0) {
    PixelSchrift::zeichneZahlRechtsbuendig(flaeche, flaeche.getBreite() - 1, 0, reihen, CRGB::White);
  }

  // Vorschau auf den naechsten Stein, mittig in Zeile 6..9
  const int vorschauX = (flaeche.getBreite() - 4) / 2;
  for (int zeile = 0; zeile < 4; zeile++) {
    for (int spalte = 0; spalte < 4; spalte++) {
      if (zelleBelegt(naechsterStein, 0, zeile, spalte)) {
        flaeche.setzePixel(vorschauX + spalte, 6 + zeile, CRGB(FARBEN[naechsterStein]));
      }
    }
  }

  // Level-Balken rechts neben dem Spielfeld: 2 Zeilen pro Level, Farbe von gruen nach rot
  const int balkenX = FELD_X + FELD_BREITE + 2;
  const int maxStufen = FELD_HOEHE / 2;
  for (int i = 0; i < level && i < maxStufen; i++) {
    const CRGB farbe = CHSV(96 - i * 96 / maxStufen, 255, 255);
    const int y = FELD_Y + FELD_HOEHE - 1 - 2 * i;
    flaeche.setzePixel(balkenX, y, farbe);
    flaeche.setzePixel(balkenX + 1, y, farbe);
    flaeche.setzePixel(balkenX, y - 1, farbe);
    flaeche.setzePixel(balkenX + 1, y - 1, farbe);
  }
}

// Liefert true, wenn kein neuer Stein mehr ins Feld passt.
bool Tetris::istGameOver() {
  return zustand == GAME_OVER;
}

// Liefert true, wenn Game Over ist und die kurze Sperrzeit vorbei ist.
bool Tetris::kannNeustarten() {
  return zustand == GAME_OVER && millis() - gameOverZeit >= NEUSTART_SPERRE_MS;
}

// Liefert den Punktestand.
unsigned long Tetris::getPunkte() {
  return punkte;
}

// Liefert die Anzahl der geloeschten Reihen.
int Tetris::getReihen() {
  return reihen;
}

// Liefert das aktuelle Level (ab 1).
int Tetris::getLevel() {
  return level;
}

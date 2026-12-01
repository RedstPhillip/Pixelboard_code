//////////////////////////////////////////////
// ---- Tetris-Klasse (Deklaration) ----
// Tetris im Hochformat: Spielfeld 10 breit x 20 hoch auf einer Zeichenflaeche 16x32
// (Pixelboard um 90° gedreht, siehe Klasse Hochformat).
//
// Bildaufteilung im Hochformat (x 0..15, y 0..31):
//   y  0..4   Anzahl geloeschter Reihen (PixelSchrift, rechtsbuendig)
//   y  6..9   Vorschau auf den naechsten Stein (Mitte)
//   y 12..31  Spielfeld (x 1..10), links und rechts davon eine schwache Wand (x 0 und x 11)
//   x 13..14  Level-Balken neben dem Spielfeld (waechst von unten, 2 Pixel pro Level)
//
// Regeln: 7 Steine (I, O, T, S, Z, J, L) aus einem gemischten "7er-Beutel" (jeder Stein kommt
// in 7 Zuegen genau einmal). Volle Reihen blinken kurz und verschwinden. Punkte: 100/300/500/800
// fuer 1/2/3/4 Reihen mal Level. Alle 10 Reihen steigt das Level, der Stein faellt schneller.
// Ein "Geisterstein" zeigt schwach, wo der Stein landen wuerde.
//
// Benutzung (siehe src/aufgabe5/main.cpp):
//   tetris.neustart();
//   tetris.links(); tetris.rechts(); tetris.drehen(); tetris.harterFall();
//   tetris.setzeSchnellFall(stickUnten);
//   tetris.aktualisieren();            // in jedem Durchlauf, faellt selbst im Takt
//   tetris.zeichnen(hochformat);       // danach board.anzeigen()
//
// Implementierung: Tetris.cpp
//////////////////////////////////////////////

#pragma once

#include <Arduino.h>
#include <FastLED.h>
#include "Zeichenflaeche.h"

class Tetris {
  public:
    static const int FELD_BREITE = 10;
    static const int FELD_HOEHE = 20;
    static const int ANZAHL_STEINE = 7;
    static const int REIHEN_PRO_LEVEL = 10;
    static const unsigned long START_FALLZEIT_MS = 800;    // Level 1: alle 800 ms eine Zeile
    static const unsigned long FALLZEIT_PRO_LEVEL_MS = 70; // pro Level schneller
    static const unsigned long MIN_FALLZEIT_MS = 100;      // schneller wird es nicht
    static const unsigned long SCHNELLFALL_MS = 40;        // Stick nach unten gehalten
    static const unsigned long ANIMATION_MS = 350;         // volle Reihen blinken so lange
    static const unsigned long NEUSTART_SPERRE_MS = 1000;  // nach Game Over kurz kein Neustart

    // Position des Spielfelds auf der Zeichenflaeche (Hochformat 16x32)
    static const int FELD_X = 1;
    static const int FELD_Y = 12;

  private:
    enum Zustand { FALLEN, REIHEN_ANIMATION, GAME_OVER };

    // Formen: pro Stein 4 Drehungen als 4x4-Bitmaske (Bit 15 = Zeile 0/Spalte 0, Bit 0 = Zeile 3/Spalte 3)
    static const uint16_t FORMEN[ANZAHL_STEINE][4];
    static const uint32_t FARBEN[ANZAHL_STEINE];   // Farbe je Stein als 0xRRGGBB

    uint8_t feld[FELD_HOEHE][FELD_BREITE];  // 0 = leer, 1..7 = festgesetzter Stein (Steinart + 1)
    int steinArt;            // fallender Stein (0..6)
    int drehung;             // 0..3
    int steinX;              // Position der linken oberen Ecke der 4x4-Maske im Feld
    int steinY;              // (kann negativ sein = teilweise oberhalb des Feldes)
    int naechsterStein;      // Vorschau
    uint8_t beutel[ANZAHL_STEINE];
    int beutelPosition;      // naechster Stein im Beutel; ANZAHL_STEINE = Beutel leer
    Zustand zustand;
    bool schnellFall;
    bool volleReihe[FELD_HOEHE];
    unsigned long letzterFall;
    unsigned long animationStart;
    unsigned long gameOverZeit;
    unsigned long punkte;
    int reihen;
    int level;

    // Liefert true, wenn die Maske von Stein art in Drehung dreh an Zeile/Spalte (0..3) belegt ist.
    static bool zelleBelegt(int art, int dreh, int zeile, int spalte);

    // Liefert true, wenn der Stein an dieser Position in das Feld passt (keine Wand, kein Boden, kein Stein).
    bool passt(int art, int dreh, int x, int y);

    // Nimmt den naechsten Stein aus dem 7er-Beutel; ist er leer, wird neu gemischt.
    int ausBeutelZiehen();

    // Macht den Vorschau-Stein zum fallenden Stein und zieht eine neue Vorschau.
    // Passt der neue Stein nicht mehr hinein -> Game Over.
    void neuerStein();

    // Schreibt den fallenden Stein ins Feld, sucht volle Reihen bzw. holt den naechsten Stein.
    void steinFestsetzen();

    // Entfernt alle als voll markierten Reihen, laesst den Rest nachrutschen und vergibt Punkte.
    void reihenEntfernen();

    // Liefert die aktuelle Fallzeit in ms (abhaengig von Level und Schnellfall).
    unsigned long fallzeit();

    // Setzt das Spiel auf Game Over und merkt sich den Zeitpunkt.
    void spielBeenden();

  public:
    // Konstruktor: legt das Spiel an, ohne es zu starten (noch kein Hardwarezugriff).
    Tetris();

    // Startet ein neues Spiel: leeres Feld, Punkte 0, Level 1, neuer Beutel.
    void neustart();

    // Schiebt den Stein um ein Feld nach links (wenn Platz ist).
    void links();

    // Schiebt den Stein um ein Feld nach rechts (wenn Platz ist).
    void rechts();

    // Dreht den Stein im Uhrzeigersinn. An der Wand wird er dafuer bis zu 2 Felder verschoben ("Wall Kick").
    void drehen();

    // Laesst den Stein sofort ganz nach unten fallen und setzt ihn fest (2 Punkte pro Zeile).
    void harterFall();

    // true: Stein faellt schnell (Stick nach unten gehalten, 1 Punkt pro Zeile), false: normal.
    void setzeSchnellFall(bool aktiv);

    // Laesst den Stein im Takt fallen und steuert die Reihen-Animation. Nicht blockierend,
    // in jedem Durchlauf aufrufen.
    void aktualisieren();

    // Zeichnet Spielfeld, Stein, Geisterstein, Vorschau, Reihenzahl und Level auf die Flaeche (16x32).
    void zeichnen(Zeichenflaeche &flaeche);

    // Liefert true, wenn kein neuer Stein mehr ins Feld passt.
    bool istGameOver();

    // Liefert true, wenn Game Over ist und die kurze Sperrzeit vorbei ist
    // (damit ein Tastendruck kurz vor Spielende nicht sofort neu startet).
    bool kannNeustarten();

    // Liefert den Punktestand.
    unsigned long getPunkte();

    // Liefert die Anzahl der geloeschten Reihen.
    int getReihen();

    // Liefert das aktuelle Level (ab 1).
    int getLevel();
};

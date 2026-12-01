// Joystick-Diagnose als Vorbereitung für Motion-Spielideen.
// Umgebung: env:motiontest (siehe platformio.ini).
// Pinbelegung: SW 14, X 34, Y 35 (siehe documentation/hardware.md).

#include <Arduino.h>
#include "Joystick.h"

Joystick joystick(14, 34, 35);
unsigned long letzteAusgabe = 0;

// Startet die serielle Ausgabe und initialisiert den Joystick.
void setup() {
  Serial.begin(115200);
  joystick.begin();
  Serial.println("Motion-Test: Joystick bewegen und Taste kurz druecken.");
}

// Liest den Joystick kontinuierlich und gibt Messwerte fuenfmal pro Sekunde aus.
void loop() {
  joystick.check();

  if (millis() - letzteAusgabe >= 200) {
    letzteAusgabe = millis();
    Serial.print("X: ");
    Serial.print(joystick.getX());
    Serial.print("  Y: ");
    Serial.println(joystick.getY());
  }

  if (joystick.tasterWurdeKurzGedrueckt()) {
    Serial.println("Aktion: kurzer Tastendruck");
  }
}

// Sensoren am Kabel direkt am Panel (seit 0.2.35, Beta): dieselben Treiber wie die Zusatzsensoren eines Satelliten
// (src/sat/sat_sens.cpp – BME280, SHT, AHT20, SCD4x, INA219/226, ADS1115, DHT22, HX711, Ultraschall, Durchfluss,
// Schwimmer). Werte erscheinen wie die Anschluesse eines Satelliten "Sensoren" (pt_ext.h). Ab Werk kein Sensor
// eingerichtet; die Messung laeuft in einem kleinen eigenen Task, der erst startet, wenn ein Sensor eingerichtet ist.
// Einstellungen: Weboberflaeche, Seite "Sensoren" (/api/wsens). Build-Schalter WITH_WSENS (sat/sat_sens.h).
#pragma once
#include "sat/sat_sens.h"

#define WSENS_SAT_ID "Sensoren"

#if !PANEL_SATELLITE && WITH_WSENS
void wsens_begin();    // Einstellungen laden, als Wertequelle anmelden, Task starten (wenn eingerichtet)
void wsens_check();    // nach dem Speichern: Task starten, falls jetzt ein Sensor eingerichtet ist
#else
inline void wsens_begin() {}
inline void wsens_check() {}
#endif

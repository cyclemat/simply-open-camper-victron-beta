// Truma iNet Box (klassisch, am LIN-Bus mit CP Plus) per Bluetooth LE.
// Die Rollen sind vertauscht: Das Panel wirbt wie die Truma-App, die Box verbindet sich als Central und koppelt
// (Just Works – dazu die Bluetooth-Taste an der Box druecken). Ueber dieselbe Verbindung liest und schreibt das Panel
// als GATT-Client die Werte der Box (Solltemperatur, Geblaese, Warmwasser, Messwerte, Stoerungen).
// Protokollwissen nach Lorilonlon/truma-home-assistant-bridge (MIT), eigene Umsetzung.
// Schalter: -DWITH_TRUMA_INETBOX=1. Ein-/Ausschalten zur Laufzeit: Bluetooth-Protokoll BLE_P_INETBOX (ab Werk aus).
// Der Bluetooth-Task in truma.cpp ruft inetbox_ble_setup() bei der Initialisierung und inetbox_ble_loop() in jeder Runde.
#pragma once
#include "truma_heat.h"

#ifndef WITH_TRUMA_INETBOX
#define WITH_TRUMA_INETBOX 0
#endif

static inline bool inetbox_enabled() { return WITH_TRUMA_INETBOX; }
void inetbox_begin();
uint32_t inetbox_version();
bool inetbox_get(TrumaHeatInfo &out);

void inetbox_set_heat(bool on, float target_c, uint8_t mode);   // mode: 0 Eco, 1 High (Geblaese)
void inetbox_set_water(TrumaWater w);
void inetbox_debug();                      // serieller Befehl "inetbox": alle Werte der Box roh ausgeben
void inetbox_debug_fan(uint16_t v);         // serieller Befehl "inetbox fan <n>": Geblaese roh schreiben (Test)

// Kopplung: hier starten, dann die Bluetooth-Taste an der iNet Box druecken (3 Minuten Zeit)
void inetbox_pair_start();
bool inetbox_pairing();
bool inetbox_paired();
void inetbox_forget();
void inetbox_disconnect();                 // Protokoll ausgeschaltet: Verbindung trennen, Werbung aus, Kopplung bleibt

// Modus "Bei Bedarf" (ab Werk aus): nur alle <minutes> Minuten kurz verbinden und abfragen, ausserdem bei offener
// Heizungsseite und fuer Befehle – dazwischen ist die Box frei fuer die Truma-App. Wird gespeichert (NVS).
void inetbox_set_ondemand(bool on, uint8_t minutes);
bool inetbox_ondemand();
uint8_t inetbox_ondemand_min();
void inetbox_demand(bool open);            // Heizungsseite geoeffnet (true) bzw. geschlossen (false)

// Fuer den Bluetooth-Task in truma.cpp
void inetbox_ble_setup();                  // direkt nach NimBLEDevice::init – vor Scan und Verbindungen (GATT-Server)
void inetbox_ble_loop();                   // Werbung, Verbindungsaufbau, Abfragen, Befehle (blockiert kurz)

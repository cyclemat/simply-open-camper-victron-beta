// Truma iNet X per Bluetooth LE: Das Geraet koppelt sich wie die Truma-App ans Bedienteil (Just Works, gebondet)
// und spricht dessen Bus-Protokoll (Rahmen mit Adressen, Inhalt CBOR: Thema/Parameter/Wert).
// Wire-Format nach rpodgorny/hass-truma-inetx (Beschreibung), eigene Umsetzung.
// Schalter: -DWITH_TRUMA_INETX=1. Der Bluetooth-Scan (truma.cpp) reicht die Werbepakete weiter und baut die
// Verbindung auf; Protokoll und Zustand liegen hier.
#pragma once
#include "truma_heat.h"
#include <string>
#include <vector>

class NimBLEAdvertisedDevice;

static inline bool inetx_enabled() { return WITH_TRUMA_INETX; }
void inetx_begin();
uint32_t inetx_version();
bool inetx_get(TrumaHeatInfo &out);

void inetx_set_heat(bool on, float target_c, uint8_t mode);   // mode: 0 Komfort, 1 Schnell
void inetx_set_water(TrumaWater w);
void inetx_set_energy(TrumaEnergy e, uint16_t el_power);       // nur die Elektrostufe ist schreibbar

// Kopplung: erst hier starten, dann am iNet X "Gerät hinzufügen" waehlen (3 Minuten Zeit)
void inetx_pair_start();
bool inetx_pairing();
bool inetx_paired();
void inetx_forget();
// Brennstoff der Heizung am iNet X: nur fuer die Beschriftung ("Diesel" statt "Gas"), Einstellung in der Weboberflaeche
bool inetx_diesel();
void inetx_set_diesel(bool on);
void inetx_ac_register();   // Truma Aventa als Klima-Kachel (heat_ext), aus inetx_begin
void inetx_disconnect();                                     // Protokoll ausgeschaltet: Verbindung trennen, Kopplung bleibt

// Ambiente-Licht der Truma Aventa (AmbientLight.Active / LightStep 0..100 am Klimageraet) als dimmbare Lampe mit dem
// Schluessel "inetx:light" – haengt am Verteiler in z2m.cpp wie Shelly/WLED (Kachel, Regeln, Home Assistant). BETA.
struct ControlView;
bool inetx_light_is_key(const std::string &key);
bool inetx_light_get(const std::string &key, ControlView &out);   // false = (noch) kein Licht gemeldet
void inetx_light_all(std::vector<ControlView> &out);
size_t inetx_light_count();
void inetx_light_set_on(bool on);
void inetx_light_set_pct(int pct);
uint32_t inetx_light_dev_version();   // aendert sich, wenn das Licht auftaucht

// Fuer den Bluetooth-Scan in truma.cpp
void inetx_ble_setup();                                      // Sicherheit/MTU – bei der BLE-Initialisierung
bool inetx_on_adv(const NimBLEAdvertisedDevice *dev);        // true = war ein iNet X
void inetx_scan_wanted(bool &passive, bool &active);
bool inetx_want_connect();
void inetx_connect_now();                                    // im Scan-Task, Scan ist gestoppt

// Dometic FreshJet (FJX/FJZ, 1700 …) per Bluetooth: Dachklimaanlage als Klima-Kachel. BETA, an keinem Geraet getestet.
// Protokollwissen (eigene Umsetzung): prebsit/dometic-fjx7-ha (MIT), sjoram/esphome-dometic-ble (MIT),
// icodeforyou/ha-dometic-ddm (MIT). Protokoll "DDM2": docs/protokolle/dometic_ddm.md
// Ab Werk aus; laeuft erst, wenn in der Weboberflaeche (Gas/Heizung) eingeschaltet und ein Geraet gewaehlt ist.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#ifndef WITH_FRESHJET
#if PANEL_SATELLITE
#define WITH_FRESHJET 0
#else
#define WITH_FRESHJET 1
#endif
#endif

#define FRESHJET_KEY "trumaheat:freshjet"   // Klima-Kachel (heat_ext.h)

class NimBLEAdvertisedDevice;

struct FreshjetCand {
  std::string mac, name;
  uint8_t type = 0;
  int rssi = 0;
};

#if WITH_FRESHJET
void freshjet_begin();                     // Einstellungen laden, Kachel anmelden
bool freshjet_on();
std::string freshjet_mac();
std::string freshjet_status();
std::vector<FreshjetCand> freshjet_candidates();
void freshjet_set_on(bool on);
void freshjet_pick(const std::string &mac, uint8_t type);   // Geraet waehlen (vorher am Geraet + und − 3 s: "BL")
void freshjet_forget();
// Bluetooth-Verteiler (truma.cpp)
bool freshjet_ble_needed();
bool freshjet_on_adv(const NimBLEAdvertisedDevice *dev);
void freshjet_scan_wanted(bool &passive, bool &active);
bool freshjet_want_connect();
void freshjet_connect_now();
void freshjet_ble_loop();
#else
static inline void freshjet_begin() {}
static inline bool freshjet_on() { return false; }
static inline std::string freshjet_mac() { return ""; }
static inline std::string freshjet_status() { return ""; }
static inline std::vector<FreshjetCand> freshjet_candidates() { return {}; }
static inline void freshjet_set_on(bool) {}
static inline void freshjet_pick(const std::string &, uint8_t) {}
static inline void freshjet_forget() {}
static inline bool freshjet_ble_needed() { return false; }
static inline bool freshjet_on_adv(const NimBLEAdvertisedDevice *) { return false; }
static inline void freshjet_scan_wanted(bool &, bool &) {}
static inline bool freshjet_want_connect() { return false; }
static inline void freshjet_connect_now() {}
static inline void freshjet_ble_loop() {}
#endif

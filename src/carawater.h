// CARAWATER ISP 10/15/20 (Druckwasserpumpe mit Steuerung) per Bluetooth. BETA, an keiner Pumpe getestet.
// Protokollwissen aus toms2k84/Blackforest-Vanlife-SmartCamper (MIT), eigene Umsetzung (docs/protokolle/carawater_ble.md).
// Ab Werk aus; laeuft erst, wenn in der Weboberflaeche (Fahrzeug) eingeschaltet und eine Pumpe gewaehlt ist.
// Werte wie die Anschluesse eines Satelliten "CARAWATER" (pt_ext.h): Pumpe ein/aus, Druckstufe 1–3, Druck,
// Durchfluss, Liter heute, Spannung, Strom, Temperatur, Motor laeuft.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#ifndef WITH_CARAWATER
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_CARAWATER 0
#else
#define WITH_CARAWATER 1
#endif
#endif

#define CARAWATER_SAT_ID "CARAWATER"

class NimBLEAdvertisedDevice;

struct CarawaterCand {
  std::string mac, name;
  uint8_t type = 0;
  int rssi = 0;
};

#if WITH_CARAWATER
void carawater_begin();                    // Einstellungen laden, Wertequelle anmelden
bool carawater_on();
std::string carawater_mac();
std::string carawater_status();
std::vector<CarawaterCand> carawater_candidates();
void carawater_set_on(bool on);
void carawater_pick(const std::string &mac, uint8_t type);
void carawater_forget();
// Bluetooth-Verteiler (truma.cpp)
bool carawater_ble_needed();
bool carawater_on_adv(const NimBLEAdvertisedDevice *dev);
void carawater_scan_wanted(bool &passive, bool &active);
bool carawater_want_connect();
void carawater_connect_now();
void carawater_ble_loop();
#else
static inline void carawater_begin() {}
static inline bool carawater_on() { return false; }
static inline std::string carawater_mac() { return ""; }
static inline std::string carawater_status() { return ""; }
static inline std::vector<CarawaterCand> carawater_candidates() { return {}; }
static inline void carawater_set_on(bool) {}
static inline void carawater_pick(const std::string &, uint8_t) {}
static inline void carawater_forget() {}
static inline bool carawater_ble_needed() { return false; }
static inline bool carawater_on_adv(const NimBLEAdvertisedDevice *) { return false; }
static inline void carawater_scan_wanted(bool &, bool &) {}
static inline bool carawater_want_connect() { return false; }
static inline void carawater_connect_now() {}
static inline void carawater_ble_loop() {}
#endif

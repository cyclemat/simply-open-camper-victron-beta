// Garnet SeeLevel II 709-BT / BTP3 / BTP7 (Tankanzeige mit Bluetooth). BETA, an keinem Geraet getestet.
// Nur Werbepakete mithoeren, keine Verbindung. Protokollwissen aus TechBlueprints/victron-seelevel-python
// (Apache-2.0, Copyright 2025 Clint Goudie-Nice), eigene Umsetzung (docs/protokolle/seelevel_ble.md).
// Ab Werk aus. Werte wie die Anschluesse eines Satelliten "SeeLevel" (pt_ext.h): Tanks %, Temperaturen, Batterie.
#pragma once
#include <stdint.h>
#include <string>

#ifndef WITH_SEELEVEL
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_SEELEVEL 0
#else
#define WITH_SEELEVEL 1
#endif
#endif

#define SEELEVEL_SAT_ID "SeeLevel"

class NimBLEAdvertisedDevice;

#if WITH_SEELEVEL
void seelevel_begin();
bool seelevel_on();
uint32_t seelevel_coach();   // Geraetekennung (0 = nimmt das erste gefundene)
std::string seelevel_status();
void seelevel_set_on(bool on);
void seelevel_forget();      // anderes Geraet waehlen
bool seelevel_ble_needed();
bool seelevel_on_adv(const NimBLEAdvertisedDevice *dev);
#else
static inline void seelevel_begin() {}
static inline bool seelevel_on() { return false; }
static inline uint32_t seelevel_coach() { return 0; }
static inline std::string seelevel_status() { return ""; }
static inline void seelevel_set_on(bool) {}
static inline void seelevel_forget() {}
static inline bool seelevel_ble_needed() { return false; }
static inline bool seelevel_on_adv(const NimBLEAdvertisedDevice *) { return false; }
#endif

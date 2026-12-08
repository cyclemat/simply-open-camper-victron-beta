// Weitere Bluetooth-Geraete (seit 0.2.28, alle BETA, an keinem Geraet getestet). Eigene Umsetzung, Protokollwissen:
//   Govee H5072/H5075/H5074/H5179/H5101/H5102/H5177 (Werbepakete)      – Bluetooth-Devices/govee-ble (Apache-2.0/MIT)
//   Inkbird IBS-TH/IBS-TH2/ITH-11-B/13-B/21-B (Werbepakete)              – Bluetooth-Devices/inkbird-ble (MIT)
//   Xiaomi MiBeacon (Original-Firmware, mit Bindkey, v4/v5)              – Bluetooth-Devices/xiaomi-ble (Apache-2.0/MIT)
//   BM2 Batteriewaechter (Werbepaket, AES)                               – andystewart999/bmx-ble, Siftah/ha-bm2-battery-monitor (MIT)
//   Junctek KG-F/KH-F Batteriewaechter (Verbindung, BCD-Datenstrom)       – luizbonecao/ha-junctek-ble (MIT)
//   LevelMate Pro Nivellier-Sensor (Verbindung, nur lesen)               – timsys512/home-assistant-levelmate (MIT)
//   Xantrex Freedom X/XC Wechselrichter-Lader (Verbindung, ein/aus)      – sators/ha-xantrex-freedom-x, jameskorzekwa/ha-xantrex-freedom (MIT)
//   SkyRC RVLevel/RVbalance Wasserwaage, SkyRC Batteriewaechter (BatterySense, BVM02 …; Verbindung, FFF2 lesen)
//   HY Nivellier-Kreisel (RVLeveler, HY_EasyLevel) und Achslast-Waage (Berger Smart Scale; Verbindung, FFF3 Notify)
//     – beide aus den Berger-Apps (nur Protokollwissen, Apps nicht frei lizenziert), seit 0.2.31
// Ab Werk aus (keine Geraete). Einrichten: Weboberflaeche → Sensoren → „Weitere Bluetooth-Geräte“ → Suchen → Antippen.
// Werte wie die Anschluesse eines Satelliten "BT-Geräte" (pt_ext.h). Hoechstens ein Geraet mit Verbindung gleichzeitig –
// mehrere kommen reihum dran (Batteriewaechter nur kurz zum Lesen, Wasserwaagen-Sensor bevorzugt).
// Debug-Log an: Rohdaten der neuen, noch unklaren Geraete (SkyRC, HY) landen im Log.
// Protokolle: docs/protokolle/blesens.md
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#ifndef WITH_BLESENS
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_BLESENS 0
#else
#define WITH_BLESENS 1
#endif
#endif

#define BLESENS_SAT_ID "BT-Geräte"
#define BLESENS_MAX 8

enum BleSensType : uint8_t {
  BS_NONE = 0, BS_GOVEE = 1, BS_INKBIRD = 2, BS_XIAOMI = 3, BS_BM2 = 4, BS_JUNCTEK = 5, BS_LEVELMATE = 6, BS_XANTREX = 7,
  BS_SKYRC_LEVEL = 8, BS_SKYRC_BATT = 9, BS_HY_LEVEL = 10, BS_HY_SCALE = 11,
  BS_HY_TPMS = 12,   // nur Werbepaket, Rohwerte (Umrechnung unbekannt)
  BS_LAST = BS_HY_TPMS
};
#define BLESENS_KEY_PREFIX "blesens:"
static inline bool blesens_is_tilt_type(uint8_t t) { return t == BS_SKYRC_LEVEL || t == BS_HY_LEVEL; }

struct BleSensView {
  std::string mac, name;
  uint8_t type = 0;
  int rssi = 0;
  bool has_key = false;     // Xiaomi: Bindkey eingetragen
  uint8_t addr_type = 0;    // Suche: Adresstyp (fuer Hinzufuegen)
  std::string status;
};

class NimBLEAdvertisedDevice;

#if WITH_BLESENS
void blesens_begin();
const char *blesens_type_name(uint8_t t);
std::vector<BleSensView> blesens_list();
std::vector<BleSensView> blesens_candidates();
bool blesens_searching();
void blesens_search(bool on);              // 60 s suchen
bool blesens_add(const std::string &mac, uint8_t type, uint8_t addr_type, const std::string &name);
void blesens_remove(const std::string &mac);
bool blesens_set_key(const std::string &mac, const std::string &hex);   // Xiaomi-Bindkey (32 Hex-Zeichen)
// Bluetooth-Verteiler (truma.cpp)
bool blesens_ble_needed();
bool blesens_on_adv(const NimBLEAdvertisedDevice *dev);
void blesens_scan_wanted(bool &passive, bool &active);
bool blesens_want_connect();
void blesens_connect_now();
void blesens_ble_loop();
// Wasserwaage (level.cpp): Neigung in Grad (vorn/hinten, seitlich) eines Nivellier-Sensors. false = kein aktueller Wert.
bool blesens_tilt(const std::string &mac, float &front, float &side, int32_t *age_s);
#else
static inline void blesens_begin() {}
static inline const char *blesens_type_name(uint8_t) { return ""; }
static inline std::vector<BleSensView> blesens_list() { return {}; }
static inline std::vector<BleSensView> blesens_candidates() { return {}; }
static inline bool blesens_searching() { return false; }
static inline void blesens_search(bool) {}
static inline bool blesens_add(const std::string &, uint8_t, uint8_t, const std::string &) { return false; }
static inline void blesens_remove(const std::string &) {}
static inline bool blesens_set_key(const std::string &, const std::string &) { return false; }
static inline bool blesens_ble_needed() { return false; }
static inline bool blesens_on_adv(const NimBLEAdvertisedDevice *) { return false; }
static inline void blesens_scan_wanted(bool &, bool &) {}
static inline bool blesens_want_connect() { return false; }
static inline void blesens_connect_now() {}
static inline void blesens_ble_loop() {}
static inline bool blesens_tilt(const std::string &, float &, float &, int32_t *) { return false; }
#endif

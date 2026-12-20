// Panel: Empfang der Satelliten (eigene ESP32 mit Bluetooth-Sensoren, siehe sat_proto.h)
// Drei Wege, alle landen im selben Speicher:
//   MQTT       panelsat/<id>/... ueber den Zigbee2MQTT-Broker (Haken in z2m.cpp)
//   UDP        Port SAT_UDP_PORT im WLAN, ohne Broker
//   Bluetooth  Werbepakete im normalen Scan (truma.cpp), Protokoll "Satelliten" in den Bluetooth-Einstellungen
// Die Geraete behalten ihre Schluessel ("truma:<mac>", "mopeka:<mac>", "victron:<mac>") – eine Kachel bleibt
// also gueltig, wenn ein Sensor vom Panel-Bluetooth auf einen Satelliten umzieht. Lokale Sensoren haben Vorrang.
// Schalter: [features] satellites in platformio.ini (-DWITH_SATELLITES=0 baut den Empfang aus)
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "truma.h"
#include "mopeka.h"
#include "victron.h"
#include "sat_proto.h"

#ifndef WITH_SATELLITES
#define WITH_SATELLITES 1
#endif

inline bool panelsat_enabled() { return WITH_SATELLITES; }

// Eigene Anschluesse der Satelliten (Tanks, Temperatur, Analog, Neigung, Eingaenge, Schalter):
// Schluessel "satio:<Satellit>/<Punkt>", z. B. "satio:Satellite-A1B2C3D4E5F6/tank1"
#define SATIO_KEY_PREFIX "satio:"
inline bool panelsat_is_point_key(const std::string &k) { return k.rfind(SATIO_KEY_PREFIX, 0) == 0; }

struct SatNode {
  std::string id, name, ip, fw;
  int rssi = 0;                 // WLAN-Signal des Satelliten
  bool online = false;          // MQTT: Last Will; UDP/Bluetooth: kuerzlich gehoert
  uint8_t via = 0;              // 1 MQTT, 2 UDP, 4 Bluetooth
  int32_t age_s = -1;           // seit der letzten Nachricht
  size_t devices = 0;
};

void panelsat_begin();
void panelsat_time_tick();   // Uhrzeit an die Satelliten (main loop, jede Sekunde aufrufen)
void panelsat_hb_tick();     // Lebenszeichen fuer Satelliten mit Ausweich-WLAN (main loop, jede Sekunde)
uint32_t panelsat_version();

// MQTT (aus z2m.cpp)
std::vector<std::string> panelsat_topics();
bool panelsat_handle(const std::string &topic, const char *payload, size_t len);   // true = Satelliten-Nachricht

std::vector<SatNode> panelsat_nodes();
bool panelsat_truma_get(const std::string &key, TrumaInfo &out);
bool panelsat_mopeka_get(const std::string &key, MopekaInfo &out);
bool panelsat_victron_get(const std::string &key, VictronInfo &out);
std::vector<TrumaInfo> panelsat_truma_list();
std::vector<MopekaInfo> panelsat_mopeka_list();
std::vector<VictronInfo> panelsat_victron_list();
std::string panelsat_sat_of(const std::string &key);     // Kennung des Satelliten, "" = kein Satellitengeraet
std::string panelsat_via_text(const std::string &key);   // "Satellit Heck (MQTT)"
bool panelsat_measure(const std::string &key);           // LevelControl am Satelliten messen lassen (nur MQTT)
void panelsat_forget(const std::string &id);             // Satelliten aus der Liste nehmen
// Bluetooth-Passwort fuer alle Satelliten (leer = Standard "panelsat"); dasselbe am Satelliten eintragen
std::string panelsat_password();
void panelsat_set_password(const std::string &pw);

std::vector<SatPoint> panelsat_point_list();
bool panelsat_point_get(const std::string &key, SatPoint &out);
// Schalter am Satelliten setzen – per MQTT, UDP oder Bluetooth (verschluesselt), je nachdem was erreichbar ist
bool panelsat_switch(const std::string &key, bool on, std::string *err = nullptr);
// Dimmer am Satelliten (Schalter mit Helligkeit, SatPoint.bri >= 0): 0 = aus, 1..100 %
bool panelsat_dim(const std::string &key, int pct, std::string *err = nullptr);
// Farblicht am Satelliten (SatPoint.lt >= SAT_LT_CCT): Farbe (hue 0..359, sat 0..100) oder Farbtemperatur (ct in
// Mired, dann hue/sat = -1). Schaltet ein.
bool panelsat_light(const std::string &key, int hue, int sat, int ct, std::string *err = nullptr);
// Farblicht als Lampe (ControlView) fuer Lampenfenster und Zusatzdisplays; false = kein Farblicht
struct ControlView;
bool panelsat_ctl_get(const std::string &key, ControlView &out);
// Einstellbares fremder Geraete (SatPoint.ctl: Rollo, Klima, Luefter, Schloss, Zahl, Auswahl, Text, Knopf – aus MQTT)
bool panelsat_point_ctl(const std::string &key, PointCtl &out);
// Befehl dazu (what siehe PointCtl in sat_proto.h; value als Text, Zahlen mit Punkt)
bool panelsat_point_set(const std::string &key, char what, const std::string &value, std::string *err = nullptr);

// Geraete aus dem Akku-Modul und Heizungen an Satelliten – erscheinen wie eigene Geraete des Panels:
// Akku-Modul unter "bms:<mac>" (bms_list/bms_get mischen sie ein), Heizungen unter "trumaheat:sat/<Satellit>/<art>"
// (ui_heat_list/ui_heat_get). BmsInfo.sat bzw. TrumaHeatInfo.sat = Name des Satelliten.
std::vector<BmsInfo> panelsat_bms_list();
bool panelsat_bms_get(const std::string &key, BmsInfo &out);
std::vector<TrumaHeatInfo> panelsat_heat_list();
bool panelsat_heat_get(const std::string &key, TrumaHeatInfo &out);
uint32_t panelsat_dev_version();   // steigt bei neuen Werten dieser Geraete
// Geraete-Befehl (sat_proto.h "Geraete-Befehle"): fields = die Felder nach "dev" und "id", z. B. "\"op\":\"out\",
// \"ac\":true,\"on\":false". Geht per RS485 (mit Quittung), MQTT oder UDP (verschluesselt, mit Nonce).
bool panelsat_dev_cmd(const std::string &key, const std::string &fields, std::string *err = nullptr);
// Heizung an einem Satelliten bedienen (Schluessel "trumaheat:sat/…") – wie cpplus_set_heat/_water/_vent/_energy
inline bool panelsat_is_heat_key(const std::string &k) { return k.rfind(TRUMA_HEAT_SAT_PREFIX, 0) == 0; }
bool panelsat_heat_set(const std::string &key, bool on, float target_c, uint8_t mode, std::string *err = nullptr);
bool panelsat_heat_water(const std::string &key, TrumaWater w, std::string *err = nullptr);
bool panelsat_heat_vent(const std::string &key, uint8_t level, std::string *err = nullptr);
bool panelsat_heat_energy(const std::string &key, TrumaEnergy e, uint16_t power_w, std::string *err = nullptr);
bool panelsat_heat_fan(const std::string &key, uint8_t idx, std::string *err = nullptr);   // Klima: Luefterstufe

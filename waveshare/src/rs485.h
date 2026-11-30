// RS485 am Panel (Beta): bis zu zwei Busse, je Bus ein Modus. Abschaltbar ([features]/-DWITH_RS485=0) und ab Werk AUS –
// ein Bus startet seinen Task erst, wenn er eingeschaltet und eingerichtet ist (UART, RX, TX). Das Panel ist immer Master.
//
//  Modus "Satelliten"  eigenes Protokoll (JSON-Zeilen mit Pruefsumme, siehe sat_proto.h). Satelliten werden von selbst
//                      gefunden (Rundruf "who") und reihum abgefragt; ihre Werte landen im Satelliten-Speicher
//                      (panelsat.cpp) wie bei MQTT/UDP. Schalten und Dimmen als Befehl mit Quittung.
//  Modus "Modbus RTU"  vorerst nur Waveshare "Modbus RTU Relay" (8/16/32 Kanaele, auch (D)). Adresse 1 ist die
//                      Neuanschluss-Adresse: Antwortet dort eine Platine, bekommt sie die naechste freie Adresse (2 …)
//                      und erscheint als Geraet. Deshalb immer nur EINE neue Platine anstecken. Die Relais erscheinen
//                      als Schalter eines Satelliten "RS485": Schluessel "satio:RS485/switch<n>".
//
// Wandler: TTL<->RS485 mit automatischer Richtungsumschaltung an RX/TX; fuer Wandler mit DE/RE-Pin ist "DE" waehlbar.
// Eigene Umsetzung; Waveshare-Befehle nach deren oeffentlicher Anleitung (Register 0x4000 Adresse, 0x8000 Version).
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "sat_proto.h"

#ifndef WITH_RS485
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_RS485 0
#else
#define WITH_RS485 1
#endif
#endif

#define RS485_BUSES 2
#define RS485_SAT_ID "RS485"          // Modbus-Relais: "satio:RS485/switch<n>"
#define RS485_MB_DEVS 7               // Modbus-Geraete je Panel (Adressen 2 … 8)
#define RS485_MB_CH 32                // Kanaele je Geraet (Punktnummer = Platz * 32 + Kanal + 1)

enum Rs485Mode : uint8_t { RS485_M_SAT = 0, RS485_M_MODBUS = 1 };

struct Rs485Cfg {
  bool on = false;
  uint8_t mode = RS485_M_SAT;
  int8_t uart = 1;      // Hardware-UART (1 …)
  int8_t rx = -1, tx = -1;
  int8_t de = -1;       // Richtungs-Pin (High = senden), -1 = Wandler schaltet selbst um
  uint32_t baud = 0;    // 0 = Vorgabe des Modus (Satelliten 115200, Modbus 9600)
};

// Ein Modbus-Geraet (Waveshare-Relaisplatine)
struct Rs485Dev {
  uint8_t slot = 0;     // Platz 0 …; Adresse = Platz + 2
  uint8_t addr = 0;
  uint8_t channels = 0;
  std::string name, fw;
  bool online = false;
  uint32_t bits = 0;    // Relaiszustaende
};

// Ein Satellit am Kabel
struct Rs485Sat {
  std::string id;
  bool online = false;
  int32_t age_s = -1;   // seit der letzten Antwort
};

#if WITH_RS485
void rs485_begin();
Rs485Cfg rs485_cfg(int bus);
void rs485_set_cfg(int bus, const Rs485Cfg &c);   // speichern und anwenden
std::string rs485_status(int bus);
int rs485_uart_count();
uint32_t rs485_version();
bool rs485_active();
void rs485_search(uint32_t ms);                   // Einstellungsseite offen: oefter nach Neuem suchen
void rs485_print_debug();                         // serieller Befehl "rs485"
// Modus Satelliten
std::vector<Rs485Sat> rs485_sats();
bool rs485_sat_online(const std::string &sat);
bool rs485_sat_cmd(const std::string &sat, const std::string &cmd_json);   // Befehl einreihen (mit Quittung/Wiederholung)
void rs485_sat_forget(const std::string &sat);
// Modus Modbus
std::vector<Rs485Dev> rs485_devices();
void rs485_dev_rename(uint8_t slot, const std::string &name);
void rs485_dev_forget(uint8_t slot);
std::vector<SatPoint> rs485_points();             // Relais als Schalter (id "switch<n>")
bool rs485_switch(uint8_t idx, bool on, std::string *err = nullptr);
std::string rs485_point_device(uint8_t idx);      // Name der Platine zu einer Punktnummer
#else
inline void rs485_begin() {}
inline Rs485Cfg rs485_cfg(int) { return Rs485Cfg(); }
inline void rs485_set_cfg(int, const Rs485Cfg &) {}
inline std::string rs485_status(int) { return ""; }
inline int rs485_uart_count() { return 0; }
inline uint32_t rs485_version() { return 0; }
inline bool rs485_active() { return false; }
inline void rs485_search(uint32_t) {}
inline void rs485_print_debug() {}
inline std::vector<Rs485Sat> rs485_sats() { return {}; }
inline bool rs485_sat_online(const std::string &) { return false; }
inline bool rs485_sat_cmd(const std::string &, const std::string &) { return false; }
inline void rs485_sat_forget(const std::string &) {}
inline std::vector<Rs485Dev> rs485_devices() { return {}; }
inline void rs485_dev_rename(uint8_t, const std::string &) {}
inline void rs485_dev_forget(uint8_t) {}
inline std::vector<SatPoint> rs485_points() { return {}; }
inline bool rs485_switch(uint8_t, bool, std::string * = nullptr) { return false; }
inline std::string rs485_point_device(uint8_t) { return ""; }
#endif

// Von rs485.cpp aufgerufen, in panelsat.cpp umgesetzt: eine gueltige Zeile eines Satelliten uebernehmen
void panelsat_rs485_feed(JsonObjectConst d);

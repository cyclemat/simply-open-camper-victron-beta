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
//  Modus "Akku (BMS)"  ein Akku mit JBD-, Daly- oder JK-BMS am Kabel (Protokoll wird von selbst erkannt, Abfrage alle
//                      5 s, siehe bms_wire.h). Der Akku erscheint bei der Akku-Suche als "Akku an RS485". Beide
//                      Anschluesse duerfen in diesem Modus laufen (je ein Akku).
//
//  Modus "Nordelettronica" (seit 0.2.28, Beta)  Elektroblock NE185/NE355 mit Bedienteil NE187/NE334/NE274 (italienische
//                      Reisemobile), 38400 Baud. Das Panel hoert mit (Bedienteil ist Master); ist das Bedienteil 3 s
//                      still, fragt es selbst ab. Frischwasser, Grauwasser, Aufbau-/Starterbatterie, Landstrom, Licht
//                      innen/aussen, Wasserpumpe – als Punkte von "RS485" (tank1/2, analog1/2, input1, switch241–243).
//                      Schalten (Umschaltbefehle) nur, wenn in den Optionen erlaubt. Protokollwissen: siehe
//                      docs/protokolle/nordelettronica_rs485.md.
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

#define RS485_BUSES 2                 // Anschluesse auf der RS485-Seite
#define RS485_BTMOD_BUS RS485_BUSES   // dahinter intern: externes Bluetooth-Modul (direkt per UART)
#define RS485_NB (RS485_BUSES + 1)
#define RS485_SAT_ID "RS485"          // Modbus-Relais: "satio:RS485/switch<n>"
#define RS485_MB_DEVS 7               // Modbus-Geraete je Panel (Adressen 2 … 8)
#define RS485_MB_CH 32                // Kanaele je Geraet (Punktnummer = Platz * 32 + Kanal + 1)

enum Rs485Mode : uint8_t { RS485_M_SAT = 0, RS485_M_MODBUS = 1, RS485_M_BMS = 2, RS485_M_NE = 3, RS485_M_SOLAR = 4 };
#define RS485_M_MAX 4
// Modus Solar/Wechselrichter (seit 0.2.28, Beta): Rs485Cfg.opt Bit 0–1 Geraet, Bit 2 Schalten erlaubt, Bit 3–7 Adresse
#define RS485_SOL_TRACER 0     // EPEVER Tracer (MPPT-Laderegler), 115200 Baud, Eingangsregister 0x31xx
#define RS485_SOL_IPOWER 1     // EPEVER iPower (Wechselrichter), 115200 Baud
#define RS485_SOL_SRNE 2       // SRNE / SunGoldPower / PowMr Wechselrichter-Lader (Modbus), 9600 Baud
#define RS485_SOL_TX 0x04
#define RS485_SOL_SW 244       // Punktnummer des Schalters (Last-Ausgang bzw. Wechselrichter)
// Optionen Nordelettronica (Rs485Cfg.opt)
#define RS485_NE_SWAP 0x01     // Batterie-Bytes vertauscht (NE355: Byte 12 Starter, 13 Aufbau)
#define RS485_NE_3RODS 0x02    // Frischwasser mit 3 Sonden (0/33/67/100 %) statt 4 (0/25/50/75/100 %)
#define RS485_NE_TX 0x04       // Senden erlaubt: Licht/Pumpe schalten, selbst abfragen wenn das Bedienteil schweigt
#define RS485_NE_SW 241        // Punktnummern der Schalter: 241 Licht innen, 242 Licht aussen, 243 Wasserpumpe

struct Rs485Cfg {
  bool on = false;
  uint8_t mode = RS485_M_SAT;
  int8_t uart = 1;      // Hardware-UART (1 …)
  int8_t rx = -1, tx = -1;
  int8_t de = -1;       // Richtungs-Pin (High = senden), -1 = Wandler schaltet selbst um
  uint32_t baud = 0;    // 0 = Vorgabe des Modus (Satelliten 115200, Modbus 9600, Akku je Protokoll 9600/115200, NE 38400)
  uint8_t opt = 0;      // Modus Nordelettronica: RS485_NE_* (ab Werk: nur mithoeren)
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
  int8_t bus = -1;      // Anschluss (0/1), -1 = hat sich seit dem Start noch nicht gemeldet
  int32_t age_s = -1;   // seit der letzten Antwort
};

// Firmware-Update eines Satelliten ueber das Kabel (z. B. externes Bluetooth-Modul): Stand fuer die Weboberflaeche
struct Rs485FwState {
  uint8_t state = 0;     // 0 nichts, 1 laeuft, 2 fertig (Satellit startet neu), 3 Fehler
  std::string sat, msg;
  uint32_t done = 0, size = 0;
};

#if WITH_RS485
void rs485_begin();
Rs485Cfg rs485_cfg(int bus);
void rs485_set_cfg(int bus, const Rs485Cfg &c);   // speichern und anwenden
std::string rs485_status(int bus);
int rs485_uart_count();
uint32_t rs485_version();
bool rs485_active();
bool rs485_bus_running(int bus);                  // Anschluss laeuft (Pruefung der LIN-Heizung)
void rs485_search(uint32_t ms);                   // Einstellungsseite offen: oefter nach Neuem suchen
void rs485_print_debug();                         // serieller Befehl "rs485"
// Modus Satelliten
std::vector<Rs485Sat> rs485_sats();
bool rs485_sat_online(const std::string &sat);
bool rs485_sat_cmd(const std::string &sat, const std::string &cmd_json);   // Befehl einreihen (mit Quittung/Wiederholung)
void rs485_sat_forget(const std::string &sat);
// Firmware (.bin des Satelliten) ueber das Kabel aufspielen – nur an den Satelliten mit dieser Kennung (jede Zeile
// traegt "to":<sat>, die anderen am Bus ignorieren sie). img (heap_caps_malloc, PSRAM) gehoert ab hier dem Modul, auch
// bei Fehler (dann sofort freigegeben). Die Uebertragung laeuft im Bus-Task; die anderen Abfragen ruhen solange.
bool rs485_sat_fw_start(const std::string &sat, uint8_t *img, size_t size, std::string &err);
Rs485FwState rs485_sat_fw_state();
// Baudrate: hoehere Raten der Reihe nach probieren, die schnellste saubere behalten (Ergebnis als Text)
void rs485_baud_test(int bus);
// Externes Bluetooth-Modul (eigener interner Anschluss, Schnittstelle waehlt das Panel selbst); Stand: rs485_status(RS485_BTMOD_BUS)
void rs485_btmod_set(bool on, int8_t rx, int8_t tx);
int rs485_free_uart(int8_t rx, int8_t tx);   // freie Schnittstelle (von oben) fuer den Funkteil des BT-Moduls, -1 = keine
std::string rs485_baud_test_msg(int bus);
// Modus Modbus
std::vector<Rs485Dev> rs485_devices();
void rs485_dev_rename(uint8_t slot, const std::string &name);
void rs485_dev_forget(uint8_t slot);
std::vector<SatPoint> rs485_points();             // Relais als Schalter (id "switch<n>")
std::vector<SatPoint> rs485_ne_points();          // nur Nordelettronica (Seite "E-Block"), leer = Modus aus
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
inline bool rs485_bus_running(int) { return false; }
inline void rs485_search(uint32_t) {}
inline void rs485_print_debug() {}
inline std::vector<Rs485Sat> rs485_sats() { return {}; }
inline bool rs485_sat_online(const std::string &) { return false; }
inline bool rs485_sat_cmd(const std::string &, const std::string &) { return false; }
inline void rs485_sat_forget(const std::string &) {}
inline bool rs485_sat_fw_start(const std::string &, uint8_t *img, size_t, std::string &err) {
  free(img);   // heap_caps_malloc-Speicher darf mit free() freigegeben werden
  err = "RS485 ist in dieser Firmware nicht enthalten";
  return false;
}
inline Rs485FwState rs485_sat_fw_state() { return Rs485FwState(); }
inline void rs485_baud_test(int) {}
inline void rs485_btmod_set(bool, int8_t, int8_t) {}
inline int rs485_free_uart(int8_t, int8_t) { return -1; }
inline std::string rs485_baud_test_msg(int) { return ""; }
inline std::vector<Rs485Dev> rs485_devices() { return {}; }
inline void rs485_dev_rename(uint8_t, const std::string &) {}
inline void rs485_dev_forget(uint8_t) {}
inline std::vector<SatPoint> rs485_points() { return {}; }
inline std::vector<SatPoint> rs485_ne_points() { return {}; }
inline bool rs485_switch(uint8_t, bool, std::string * = nullptr) { return false; }
inline std::string rs485_point_device(uint8_t) { return ""; }
#endif

// Von rs485.cpp aufgerufen, in panelsat.cpp umgesetzt: eine gueltige Zeile eines Satelliten uebernehmen
void panelsat_rs485_feed(JsonObjectConst d);

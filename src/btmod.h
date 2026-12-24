// Externes BT-Modul am Panel (Beta): eigene Firmware (src/btmod/) auf einem kleinen ESP32 (C3 Super Mini) direkt an zwei
// frei waehlbaren GPIOs des Panels (normales RX/TX, kein RS485).
// Stufe 2 (aktuell, P4): das Modul ist der Funkteil – HCI ueber UART, siehe WITH_BTMOD_HCI unten.
// Stufe 1 (Rest unten, btmod.cpp): Satelliten-Protokoll, das Modul reicht nur Werbepakete weiter (ohne Verbindungen).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string>
#if __has_include("app_config.h")   // Victron Edition hat keine app_config.h
#include "app_config.h"
#endif
#include <ArduinoJson.h>

struct BtAdv {
  uint8_t a[6];      // wie ble_addr_t.val
  uint8_t atype;     // BLE_ADDR_*
  uint8_t etype;     // BLE_HCI_ADV_RPT_EVTYPE_*
  int8_t rssi;
  uint8_t len;
  uint8_t data[62];
};

#ifndef WITH_SATELLITES
#define WITH_SATELLITES 1   // wie panelsat.h
#endif
#if WITH_SATELLITES && !defined(PANEL_SATELLITE)
#define WITH_BTMOD_PANEL 1
#else
#define WITH_BTMOD_PANEL 0
#endif

// Stufe 2 (btmod_hci.cpp, nur P4 mit Linker-Umleitung BTMOD_HCI_WRAP): das Modul ist der Funkteil des Panels – der
// NimBLE-Host im P4 spricht HCI ueber UART mit dem Mini statt mit dem C6. Suche UND Verbindungen laufen darueber.
#if WITH_BTMOD_PANEL && defined(BTMOD_HCI_WRAP)
#define WITH_BTMOD_HCI 1
#else
#define WITH_BTMOD_HCI 0
#endif
#define BTMOD_HCI_BAUD 460800   // fest, gleich in src/btmod/btmod_main.cpp

#if WITH_BTMOD_HCI
bool btmod_hci_begin(int8_t rx, int8_t tx);   // vor NimBLEDevice::init (Bluetooth-Task); false = geht nicht (Status)
bool btmod_hci_on();                          // Modul ist seit dem Start der Funkteil
int btmod_hci_uart();                         // belegte Schnittstelle, -1 = keine
bool btmod_hci_alive();                       // Host abgeglichen und Modul hat in der letzten Minute geantwortet
uint32_t btmod_hci_packets();
std::string btmod_hci_status();
// Firmware des Moduls (Antwort auf den Hersteller-Befehl 0xFFE0, z. B. "0.2.43 satbt:esp32c3"); "" = noch unbekannt
std::string btmod_hci_fw();
// Modul-Firmware ueber die HCI-Leitung aktualisieren: pausiert HCI, Hersteller-Befehl 0xFFE1 -> Kabel-Updater (app1),
// dann das "fw"-Protokoll (wie bei RS485-Satelliten). img = APP-Abbild des Moduls (0xE9, Chip 5) im Speicher.
// Blockiert ~1 min, Modul startet nach Erfolg neu. Rueckgabe "" = ok, sonst Fehlertext. progress darf nullptr sein.
std::string btmod_hci_fw_update(const uint8_t *img, size_t size, void (*progress)(size_t done, size_t total));
// Gespeicherte Einstellung: BT-Modul eingeschaltet und auf einem dieser Pins (z. B. H2-Steckplatz von Zigbee direkt)
bool btmod_hci_claims(int a, int b);
// Funkteil ist das H2-Funkmodul (Bluetooth-Programm) auf dem H2-Steckplatz, kein C3-Modul (Update dann ueber h2_update)
bool btmod_hci_is_h2();
#else
inline bool btmod_hci_on() { return false; }
inline std::string btmod_hci_fw() { return ""; }
inline int btmod_hci_uart() { return -1; }
inline bool btmod_hci_claims(int, int) { return false; }
inline bool btmod_hci_is_h2() { return false; }
inline std::string btmod_hci_fw_update(const uint8_t *, size_t, void (*)(size_t, size_t)) {
  return "BT-Modul in dieser Firmware nicht enthalten";
}
#endif

#if WITH_BTMOD_PANEL
class NimBLEAdvertisedDevice;
// aus dem Bus-Task (rs485.cpp): Zeile eines BT-Moduls ({"btmod":1,...}); true = verarbeitet (nicht weitergeben)
bool btmod_rx(const std::string &sat, JsonObjectConst d);
// aus dem Bluetooth-Task (truma.cpp)
bool btmod_online();                                         // Modul hat sich in den letzten 15 s gemeldet
bool btmod_pop(BtAdv &a);
NimBLEAdvertisedDevice *btmod_make_dev(const BtAdv &a);      // mit new – Aufrufer gibt frei
void btmod_want(uint8_t mode, const uint8_t *macs, size_t n);   // 0 aus, 1 passiv, 2 aktiv; macs je 6 Byte
// fuer die Weboberflaeche: Kennung ("" = keins), letzte Info des Moduls (JSON), Zahl der empfangenen Pakete
std::string btmod_id();
std::string btmod_info();
uint32_t btmod_packets();
// Diagnose (serieller Befehl "btmod")
void btmod_debug(int lvl);
std::string btmod_status();
#else
inline bool btmod_rx(const std::string &, JsonObjectConst) { return false; }
inline bool btmod_online() { return false; }
inline std::string btmod_id() { return ""; }
inline std::string btmod_info() { return ""; }
inline uint32_t btmod_packets() { return 0; }
inline void btmod_debug(int) {}
inline std::string btmod_status() { return "BT-Modul: Satelliten sind in dieser Firmware nicht enthalten"; }
#endif

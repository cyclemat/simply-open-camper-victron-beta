// N-BUS (NDS / Büttner / Dometic Energietechnik) passiv am Kabel mitlesen. BETA, an keinem Bus getestet.
// Der N-BUS ist ein LIN-Bus (19200 Baud, 8N1). Über einen LIN-Transceiver (TJA1027 bevorzugt, TJA1021 geht auch)
// hängt das Panel NUR mit dem Empfang (RX) am Bus – es sendet nie (nur mithören, wie ein zweites Anzeigegerät).
// Die Diagnose-Antworten (LIN-PID 0x7D) tragen je Rahmen NAD (Gerät), reg (Messgröße) und 4 Wertbytes; die Codes
// sind dieselben wie in den Bluetooth-Rahmen des Büttner-Gateways, darum wertet bms.cpp sie mit demselben Code aus.
//
// Protokollwissen aus Wannesgarrevoet/nbus-esp32 (MIT) und der privaten App-Auswertung – eigene Umsetzung.
// Nur LESEN: keine Schreibbefehle, kein Master-Pull-up, TX-Pin wird nie belegt.
#pragma once
#include <functional>
#include <stdint.h>
#include <string>

#ifndef WITH_NBUS
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_NBUS 0
#else
#define WITH_NBUS 1
#endif
#endif

struct NbusCfg {
  bool on = false;
  int8_t uart = 1;     // eingebaute UART (1..5) oder Zusatz-UART (10..19); TX bleibt immer frei (nur lesen)
  int8_t rx = -1;      // RX-Pin (an den RXD des LIN-Transceivers)
};

struct NbusInfo {
  bool running = false;    // Task läuft (eingeschaltet, RX-Pin gesetzt)
  bool data = false;       // gültige Rahmen kommen
  uint32_t frames = 0;     // gültige Antwortrahmen seit dem Start
  uint32_t bad = 0;        // verworfene Fenster (Prüfsumme/kein Rahmen)
  uint8_t last_nad = 0;    // zuletzt gesehenes Gerät (0x85 Akku, 0x81 Solar)
  std::string status;
};

// reg + 4 Wertbytes eines Diagnose-Rahmens (NAD = Gerät). Läuft im N-BUS-Task.
using NbusHandler = std::function<void(uint8_t nad, uint8_t reg, const uint8_t *v4)>;

#if WITH_NBUS
void nbus_begin();
NbusCfg nbus_cfg();
std::string nbus_set(const NbusCfg &c);       // prüfen, speichern, anwenden; Fehlertext oder ""
NbusInfo nbus_info();
bool nbus_available();                         // eingeschaltet und RX-Pin gesetzt
void nbus_set_handler(NbusHandler h);          // bms.cpp hängt sich ein
bool nbus_uses(int uart, int rx, int tx);      // Pin-/UART-Belegung für andere Kabel-Module
void nbus_debug();                             // serieller Befehl "nbus"
#else
inline void nbus_begin() {}
inline NbusCfg nbus_cfg() { return NbusCfg(); }
inline std::string nbus_set(const NbusCfg &) { return "N-BUS ist in dieser Firmware nicht enthalten"; }
inline NbusInfo nbus_info() { return NbusInfo(); }
inline bool nbus_available() { return false; }
inline void nbus_set_handler(NbusHandler) {}
inline bool nbus_uses(int, int, int) { return false; }
inline void nbus_debug() {}
#endif

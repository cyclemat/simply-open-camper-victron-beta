// CAN-Bus (TWAI des ESP32) – allgemeine Grundlage, noch ohne feste Anwendung.
// Spaeter z. B. fuer Victron VE.Can, Akkus/BMS per CAN oder NMEA 2000: andere Module abonnieren Nachrichten nach
// Kennung (can_subscribe) und senden (can_send).
//
// Schalter: WITH_CAN (Vorgabe 0). Pins einstellbar; vorbelegt bei Boards mit eingebautem Anschluss (CAN_DEF_TX/RX in
// app_config.h: Waveshare 4.3B TX 15/RX 16, Transceiver TJA1051; Waveshare 7"/7B TX 20/RX 19, geteilt mit USB), sonst
// die Pins eines externen Transceivers (z. B. SN65HVD230) eintragen. Ab Werk aus; laeuft nur, wenn eingeschaltet und
// Pins eingetragen. Ab Werk "nur mithoeren": das Panel sendet und bestaetigt nichts auf dem Bus und
// kann so keinen bestehenden Bus stoeren – Senden muss ausdruecklich erlaubt werden.
// Speicher: ein eigener Task nur, solange CAN laeuft; der Mitschnitt (letzte 16 Nachrichten) nur, solange er an ist.
#pragma once
#include <stdint.h>
#include <functional>
#include <string>
#include <vector>

#ifndef WITH_CAN
#define WITH_CAN 0
#endif

struct CanFrame {
  uint32_t id = 0;          // 11 bzw. 29 Bit
  bool ext = false;         // 29-Bit-Kennung
  bool rtr = false;         // Anforderungsrahmen
  uint8_t len = 0;          // 0..8
  uint8_t data[8] = {};
  uint32_t ms = 0;          // Empfangszeit (millis)
};

struct CanConfig {
  bool on = false;          // ab Werk aus
  uint32_t bitrate = 250000;   // 125000, 250000, 500000, 1000000
  bool listen_only = true;  // nur mithoeren (sendet und bestaetigt nichts)
  // Panel antwortet wie ein Wechselrichter (Akku am CAN-Bus, Pylontech-Protokoll): sendet jede Sekunde das
  // Lebenszeichen 0x305 und bestaetigt die Nachrichten des Akkus. Ab Werk aus; nur mit listen_only = false wirksam.
  bool inv_reply = false;
  int8_t tx = -1, rx = -1;  // Pins (Vorbelegung je Board: CAN_DEF_TX/RX in app_config.h), -1 = nicht eingetragen
};

struct CanStatus {
  bool available = false;   // Firmware mit WITH_CAN (Pins: eingebauter Anschluss oder externer Transceiver)
  int8_t def_tx = -1, def_rx = -1;   // eingebauter Anschluss des Boards (-1 = keiner bekannt)
  bool usb_shared = false;  // eingebauter CAN teilt sich die Pins mit USB (Waveshare 7"/7B)
  bool running = false;
  std::string state;        // "aus", "läuft", "Bus aus (zu viele Fehler)", ...
  uint32_t rx = 0, tx = 0, rx_lost = 0, tx_failed = 0, bus_errors = 0;
};

using CanHandler = std::function<void(const CanFrame &)>;

bool can_available();
void can_begin();                              // liest die Einstellung, startet nur wenn eingeschaltet
CanConfig can_config();
void can_set_config(const CanConfig &c);       // speichert (NVS "can") und startet neu bzw. stoppt
CanStatus can_status();
bool can_send(const CanFrame &f);              // false: aus, nur mithoeren oder Warteschlange voll
// Nachrichten abonnieren: (id & mask) == (want & mask). Aufruf im CAN-Task – kurz halten, nichts an LVGL.
int can_subscribe(uint32_t want, uint32_t mask, CanHandler h);
void can_unsubscribe(int handle);
void can_monitor(bool on);                     // Mitschnitt der letzten 16 Nachrichten an/aus (Diagnose)
std::vector<CanFrame> can_recent();
std::string can_frame_text(const CanFrame &f); // "18FF50E5 [8] 01 02 03 …" fuer Diagnose
bool can_bitrate_ok(uint32_t br);              // 50, 100, 125, 250, 500 oder 1000 kbit/s
// Fahrzeug-CAN (vehcan.cpp): schneller Abgriff ohne Kopie der Abo-Liste (Fahrzeugbusse senden Tausende Nachrichten
// je Sekunde). Aufruf im CAN-Task – kurz halten. nullptr = aus.
void can_set_tap(void (*fn)(const CanFrame &));
// Erzwingt "nur mithoeren" mit dieser Bitrate, ohne die Einstellung zu aendern (0 = wieder wie eingestellt).
// Das Panel sendet und bestaetigt dann nichts – auch nicht fuer RV-C/NMEA 2000/Akkus.
void can_force_listen(uint32_t bitrate);
uint32_t can_forced();                         // 0 = nicht erzwungen
uint32_t can_last_rx_ms();                     // Zeit der letzten Nachricht (millis), 0 = noch keine

// Autoterm Air 2D/4D (Planar): gemeinsames Protokollwissen fuer den Kabelweg (autoterm.cpp) und den originalen
// Autoterm-Bluetooth-Adapter (bms.cpp, Dieselheizung Variante 5). BETA, an keiner Heizung getestet.
// Rahmen: AA <Absender 03 Bedienteil | 04 Heizung> <Laenge Nutzdaten> 00 <Befehl> <Nutzdaten> <CRC hi> <CRC lo>,
// CRC-16/MODBUS ueber alles davor. Quellen: timokovanen/esphome-autoterm (Apache-2.0, Rahmen, Befehle, Zustand in
// Byte 9 der Statusdaten), eigene Auswertung der App "Autoterm Connect 2" 1.0.20 (Bluetooth-Kennungen, Fehlertexte),
// Community-Beschreibung (Phase in Byte 0/1, Fehler in Byte 2, Flammfuehler in Byte 7/8 – noch unbestaetigt).
// Siehe docs/protokolle/autoterm_uart.md.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace atp {

constexpr uint8_t PRE = 0xAA, FROM_PANEL = 0x03, FROM_HEATER = 0x04;
constexpr uint8_t C_START = 0x01, C_SET = 0x02, C_STOP = 0x03, C_STATUS = 0x0F, C_PTEMP = 0x11;
// Betriebszustand (Statusdaten Byte 9 = Rahmen Byte 14)
constexpr uint8_t ST_OFF = 0x00, ST_STARTING = 0x01, ST_RUN = 0x04, ST_STOPPING = 0x05, ST_TEST = 0x06, ST_VENT = 0x08;
// Betriebsart (Einstellungen Byte 2): 1 Fuehler Heizung, 2 Fuehler Bedienteil, 3 externer Fuehler, 4 nach Leistung
constexpr uint8_t M_HEATER = 1, M_PANEL = 2, M_EXTERNAL = 3, M_POWER = 4;
constexpr uint8_t T_NONE = 127;   // Temperaturfuehler nicht vorhanden

// Originaler Bluetooth-Adapter (ST BlueNRG "Serial Port over BLE"): Notify und Schreiben nach Eigenschaften waehlen
#define ATP_BLE_SVC "d973f2e0-b19e-11e2-9e96-0800200c9a66"

inline uint16_t crc16(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1;
  }
  return c;
}

// Rahmen vom Bedienteil bauen; out braucht 7 + n Byte
inline size_t frame(uint8_t *out, uint8_t cmd, const uint8_t *pl, uint8_t n) {
  out[0] = PRE;
  out[1] = FROM_PANEL;
  out[2] = n;
  out[3] = 0x00;
  out[4] = cmd;
  for (uint8_t i = 0; i < n; i++) out[5 + i] = pl[i];
  uint16_t c = crc16(out, 5 + n);
  out[5 + n] = c >> 8;
  out[6 + n] = c & 0xFF;
  return 7 + n;
}

inline bool frame_ok(const uint8_t *d, size_t n) {
  if (n < 7 || d[0] != PRE || n != (size_t)d[2] + 7) return false;
  uint16_t c = crc16(d, n - 2);
  return d[n - 2] == (c >> 8) && d[n - 1] == (c & 0xFF);
}

inline bool is_on(uint8_t st) { return st == ST_STARTING || st == ST_RUN || st == ST_VENT || st == ST_TEST; }

// Fehlercode (Statusdaten Byte 2) als Text, nullptr = unbekannt. Aus der App "Autoterm Connect 2" (Englisch dort,
// Uebersetzungen in i18n/en.h). 8 und 22 verweisen in der App auf 29 bzw. 17.
inline const char *error_name(uint8_t code) {
  switch (code) {
    case 1: return "Überhitzung";
    case 2: return "mögliche Überhitzung";
    case 3: return "Überhitzungsfühler: Kurzschluss oder Leitungsbruch";
    case 4: return "Flüssigkeitsfühler: Kurzschluss oder Leitungsbruch";
    case 5: return "Flammfühler: Kurzschluss oder Leitungsbruch";
    case 6: return "Platinenfühler: Kurzschluss oder Leitungsbruch";
    case 7: return "Wärmetauscherfühler: Stromkreis defekt";
    case 8:
    case 29: return "zulässige Zahl der Flammabrisse erschöpft";
    case 9: return "Glühkerze: Kurzschluss oder Leitungsbruch";
    case 10: return "Gebläsedrehzahl weicht vom Sollwert ab";
    case 11: return "Ansaugluftfühler: Stromkreis defekt";
    case 12: return "Versorgungsspannung zu hoch";
    case 13: return "keine Zündung";
    case 14: return "Pumpe: Kurzschluss oder Leitungsbruch";
    case 15: return "Versorgungsspannung zu niedrig";
    case 16: return "Flammfühler nicht abgekühlt";
    case 17:
    case 22: return "Kraftstoffpumpe: Kurzschluss oder Leitungsbruch";
    case 20: return "keine Verbindung zum Steuergerät der Heizung";
    case 24: return "Temperaturfühler außerhalb des Messbereichs";
    case 25: return "Überhitzung beim Zünden/Spülen";
    case 26: return "Elektromotor überlastet";
    case 27: return "Motor dreht nicht";
    case 28: return "Motor dreht von selbst";
    case 30: return "keine Verbindung zum Bedienteil oder Modem";
    case 31: return "Warmluftfühler: Überhitzung";
    case 32: return "Warmluftfühler: Kurzschluss oder Leitungsbruch";
    case 33: return "Heizung gesperrt";
    case 34: return "Gehäusefühler falsch eingebaut";
    case 35: return "Flammabriss durch Spannungseinbruch";
    case 36: return "Flammfühler-Temperatur zu hoch";
    case 37: return "gesperrt nach Fehler 13 (keine Zündung)";
    case 78: return "Warnung: Flammabriss";
    default: return nullptr;
  }
}

// Phase (Statusdaten Byte 0/1), nullptr = unbekannt. Noch unbestaetigt (Community-Beschreibung).
inline const char *phase_name(uint8_t major, uint8_t minor) {
  switch (major) {
    case 0: return minor == 0 ? "aus" : "bereit";
    case 1: return minor == 0 ? "Spülen, Flammfühler kühlt ab" : "Spülen";
    case 2:
      switch (minor) {
        case 1: return "Vorglühen";
        case 2: return "Zündung 1";
        case 3: return "Zündung 2";
        case 4: return "Hochlauf";
        default: return "Start";
      }
    case 3: return minor == 0x23 ? "Lüften" : minor == 4 ? "Abkühlen" : "Heizen";
    case 4: return "abgeschaltet";
    default: return nullptr;
  }
}

// Temperatur des Flammfuehlers in °C aus Statusdaten Byte 7/8 (Kelvin), NAN-Ersatz -1000 = nicht plausibel
inline int flame_c(uint8_t hi, uint8_t lo) {
  int k = hi << 8 | lo;
  return k >= 200 && k <= 1500 ? k - 273 : -1000;
}

}  // namespace atp

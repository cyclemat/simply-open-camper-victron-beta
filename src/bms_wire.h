// Akkus am RS485-Kabel (Beta, an keinem Akku getestet): Anfragen bauen und Antworten auswerten – ohne Schnittstelle,
// die Abfrage selbst macht rs485.cpp (Modus "Akku (BMS)"), die Werte landen ueber bms_wire_feed in bms.cpp.
//
//   JBD / Xiaoxiang / LLT  9600 Baud, gleiche Rahmen wie per Bluetooth: DD A5 03 00 FF FD 77 (Grundwerte),
//                          DD A5 04 00 FF FC 77 (Zellen). Antwort DD <cmd> <status> <len> <daten> <pruefsumme 2> 77.
//   Daly (UART/RS485)      9600 Baud, 13 Byte: A5 40 <cmd> 08 + 8 Fuellbytes + Summe. Antwort A5 01 <cmd> 08 …;
//                          0x90 V/A/SoC, 0x92 Temperatur, 0x93 FET/Rest, 0x94 Zellenzahl/Zyklen,
//                          0x50 Nennkapazitaet, 0x95 Zellen, 0x98 Alarme.
//   JK-BMS (RS485/GPS)     115200 Baud, Anfrage 4E 57 … 68 (alle Werte), Antwort 4E 57 <len> … 68 <summe 4>, Werte als
//                          Kennung + Wert (0x79 Zellen, 0x80–0x82 Temperaturen, 0x83 V, 0x84 A, 0x85 SoC …).
//
// Protokollwissen aus mr-manuel/venus-os_dbus-serialbattery (AGPL-3.0) – eigene Umsetzung, kein Code uebernommen.
// Doku: docs/protokolle/rs485_akku.md
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <vector>

// Akkus am RS485-Kabel ein-/ausbauen (wirkt nur mit WITH_RS485 und WITH_BMS)
#ifndef BMS_RS485_ON
#define BMS_RS485_ON 1
#endif

enum BmsWireProto : uint8_t { BW_NONE = 0, BW_JBD = 1, BW_DALY = 2, BW_JK = 3 };
#define BW_PROTOS 3

struct BmsWireVals {
  int soc = -1;                     // %
  float volt = NAN, amp = NAN;      // Strom: + laden, - entladen
  float temp = NAN;                 // hoechste Akku-Temperatur °C
  int cycles = -1;
  int cap_ah = 0;                   // Nennkapazitaet (0 = unbekannt)
  float rem_ah = NAN;               // Restkapazitaet
  std::vector<uint16_t> cells_mv;
  uint32_t alarms = 0;              // Schutz/Alarmbits, 0 = keine
  bool chg_on = true, dis_on = true;
};

const char *bms_wire_name(uint8_t proto);          // "JBD", "Daly", "JK-BMS"
uint32_t bms_wire_baud(uint8_t proto);             // Vorgabe des Protokolls

// JBD: Anfrage fuer Register 0x03 (Grundwerte) bzw. 0x04 (Zellen), 7 Byte
size_t bw_jbd_req(uint8_t reg, uint8_t *out);
bool bw_jbd_basic(const uint8_t *buf, size_t n, BmsWireVals &v);
bool bw_jbd_cells(const uint8_t *buf, size_t n, BmsWireVals &v);

// Daly: Anfrage, 13 Byte (Adresse 1)
size_t bw_daly_req(uint8_t cmd, uint8_t *out);
// Datenteile (je 8 Byte) aller gueltigen Antworten auf cmd in buf; liefert die Zahl der Saetze
int bw_daly_frames(const uint8_t *buf, size_t n, uint8_t cmd, uint8_t (*data)[8], int max);
bool bw_daly_soc(const uint8_t *d, BmsWireVals &v);   // 0x90
void bw_daly_temp(const uint8_t *d, BmsWireVals &v);  // 0x92
void bw_daly_fet(const uint8_t *d, BmsWireVals &v);   // 0x93
int bw_daly_status(const uint8_t *d, BmsWireVals &v);   // 0x94: Zellenzahl (0 = ungueltig), Zyklen
void bw_daly_rated(const uint8_t *d, BmsWireVals &v);   // 0x50: Nennkapazitaet
void bw_daly_cells(const uint8_t (*data)[8], int frames, int count, BmsWireVals &v);   // 0x95
void bw_daly_alarms(const uint8_t *d, BmsWireVals &v);   // 0x98

// JK: Anfrage "alle Werte", 21 Byte
size_t bw_jk_req(uint8_t *out);
bool bw_jk_parse(const uint8_t *buf, size_t n, BmsWireVals &v);

// Akkus mit eigenem BMS per Bluetooth (Verbindung, nicht nur Werbepakete):
//   Super B Epsilon (App "Be in Charge" 2.1.1): meldet seine Werte selbst (Notify), Entsperren mit "SuperB".
//   Power Quarry VBxxx / CBT-BMS (App "Power Quarry" 3.5.2): Spannung/Strom alle 20 s, Ladezustand und Rest jede Minute, binaer (AA 55 …) oder
//   ASCII (~…\r, Pylontech-artig, Herstellerdaten "CBT^" Version 2).
//   Bulltron (App "BullTron" 1.1.36.2): Modbus-RTU (Adresse 0xD2, Funktion 0x03, CRC-16), Dienst 0xFFF0
//   (0xFFF1 Antworten, 0xFFF2 Anfragen), alle 20 s 62 Laufdaten-Register.
//   JBD / Xiaoxiang (Dienst 0xFF00, DD A5 03 … 77), JK-BMS (JK02, 0xFFE1, 300-Byte-Rahmen 55 AA EB 90),
//   LiTime / Redodo / PowerQueen (0xFFE1/0xFFE2) – Protokolle nach der Beschreibung in mr-manuel/
//   venus-os_dbus-serialbattery (dort AGPL-3.0; hier eigene Umsetzung, kein uebernommener Code).
// Alle ausser Super B werden nur kurz verbunden: verbinden, abfragen, trennen (alle 20 s).
// Haengt am Bluetooth-Ablauf von truma.cpp (Scan-Task): bms_on_adv / bms_scan_wanted / bms_want_connect /
// bms_connect_now – wie Hymer und iNet X. Ein eingerichteter Akku bleibt dauerhaft verbunden und meldet seine Werte
// selbst (Notify); bei Abbruch wird nach kurzer Pause neu verbunden.
// SICHERHEIT: Es wird nur entsperrt und gelesen. Die Akku-Konsole kennt auch Befehle, die die Leistungsschalter
// schalten oder Einstellungen aendern – solche Befehle werden nie gesendet.
// Schalter: -DWITH_BMS=1 (ab Werk aus). Zur Laufzeit zusaetzlich BLE_P_BMS (ble_proto_on).
// NVS-Namensraum "bms": n, m<i> MAC, t<i> Adresstyp, k<i> Modell, a<i> Name, c<i> Kapazitaet Ah, z<i> Zellen.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string>
#include <utility>
#include <vector>

#ifndef WITH_BMS
#define WITH_BMS 0
#endif

// Einzelne Akku-Typen ein-/ausbauen (spart Flash, z. B. beim Mini-Display). Ab Werk alle an.
// Im Mini-Display: satellite/platformio.ini, Abschnitt [bms].
#ifndef BMS_SUPERB_ON
#define BMS_SUPERB_ON 1
#endif
#ifndef BMS_PQ_ON
#define BMS_PQ_ON 1          // Power Quarry (binaer und ASCII)
#endif
#ifndef BMS_DALY_ON
#define BMS_DALY_ON 1        // Daly / Bulltron
#endif
#ifndef BMS_JBD_ON
#define BMS_JBD_ON 1
#endif
#ifndef BMS_JK_ON
#define BMS_JK_ON 1
#endif
#ifndef BMS_LITIME_ON
#define BMS_LITIME_ON 1      // LiTime / Redodo / PowerQueen
#endif
#ifndef BMS_RENOGY_ON
#define BMS_RENOGY_ON 1
#endif
#ifndef BMS_ECOWORTHY_ON
#define BMS_ECOWORTHY_ON 1
#endif
#ifndef BMS_ANT_ON
#define BMS_ANT_ON 1
#endif
#ifndef BMS_VATRER_ON
#define BMS_VATRER_ON 1
#endif
// Renogy-Geraete ausser Akkus: Laderegler (Rover/Wanderer/Adventurer ueber BT-1/BT-2), DC-DC-Lader (DCC/RBC),
// Wechselrichter (RNGRIU…/BTRIC…), Smart Shunt 300 – nach cyrils/renogy-bt (GPL-3.0) und IAmTheMitchell/renogy-ble
// (Apache-2.0). Nur lesen.
#ifndef BMS_RENOGY_DEV_ON
#define BMS_RENOGY_DEV_ON 1
#endif
// Power Stations (bms_ps.inc) – UNGETESTET: Bluetti (Modbus, neuere verschluesselt), Allpowers
#ifndef BMS_BLUETTI_ON
#define BMS_BLUETTI_ON 1
#endif
#ifndef BMS_ALLPOWERS_ON
#define BMS_ALLPOWERS_ON 1
#endif
#ifndef BMS_ANKER_ON
#define BMS_ANKER_ON 1         // Anker SOLIX C300/C800/C1000/C1000 Gen 2/F2600/F3800
#endif
#ifndef BMS_ECOFLOW_ON
#define BMS_ECOFLOW_ON 1       // EcoFlow Delta 2/River 2/River 3/Delta 3 (braucht die EcoFlow-Benutzer-ID, ~80 KB Flash)
#endif
#ifndef BMS_BRIGHTEMS_ON
#define BMS_BRIGHTEMS_ON 1     // App "BrightEMS": Fossibot, AFERIY, Sydpower, ABOK (nach ESP-FBot, Apache-2.0)
#endif

// SuperSense (comworks) Tankmodul "SSBT…" (bis 4 Tanksensoren, auch Sensoren mit eingebautem Bluetooth) – BETA,
// UNGETESTET: Protokoll aus der Android-App rekonstruiert (docs/protokolle/supersense_ble.md). Ab Werk aus, nur die
// Victron-Beta schaltet es ein (satellite/platformio.ini [bms] supersense).
#ifndef BMS_SUPERSENSE_ON
#define BMS_SUPERSENSE_ON 0
#endif
// Ruuvi Tag / Ruuvi Air (Hersteller-ID 0x0499): Klima-Sensor, sendet seine Werte offen in Werbepaketen – keine
// Verbindung, kein Passwort. BETA, ungetestet. Formate 3, 5 (Tag) und 6 (Air) nach der offiziellen Ruuvi-Doku.
#ifndef BMS_RUUVI_ON
#define BMS_RUUVI_ON 1
#endif
// SwitchBot Thermo-Hygrometer (Meter, Meter Plus, Outdoor Meter): Werte offen in Werbepaketen (Dienst 0xFD3D bzw.
// Hersteller-ID 0x0969), keine Verbindung. BETA, ungetestet. Nach der SwitchBot-BLE-Doku (OpenWonderLabs).
#ifndef BMS_SWITCHBOT_ON
#define BMS_SWITCHBOT_ON 1
#endif
// Simarine STRx (STR1 analog, STR2 NMEA 2000, STR3 RV-C): Tankfuellstand in Werbepaketen ("Broadcast Mode" in der
// Simarine-App einschalten). Offen lesbar oder AES-CCM mit dem Schluessel aus der App (32 Hex-Zeichen im Feld PIN /
// Passwort). STR1 am echten Sensor getestet (2026-11-30), STR2/STR3 ungetestet. Nach der oeffentlichen Spezifikation Simarine/strx-ble-broadcast-protocol.
#ifndef BMS_SIMARINE_ON
#define BMS_SIMARINE_ON 1
#endif
// BTHome v2 (offener Standard: Shelly BLU, Xiaomi mit pvvx-Firmware …): Werte in Werbepaketen (Dienst 0xFCD2), optional
// AES-CCM mit Geraeteschluessel (32 Hex im Feld PIN / Passwort). BETA, ungetestet. docs/protokolle/bthome_v2.md
#ifndef BMS_BTHOME_ON
#define BMS_BTHOME_ON 1
#endif
// China-Dieselheizung (Vevor/Hcalory AA55/AA66 auch verschluesselt, HeaterCC/AirHeater ABBA) und Kompressor-Kuehlbox
// (Alpicool/Bodega/Brass Monkey): verbinden, lesen, bedienen. BETA, ungetestet. docs/protokolle/dieselheizung_ble.md,
// kuehlbox_ble.md
#ifndef BMS_HEATER_ON
#define BMS_HEATER_ON 1
#endif
// Autoterm Air 2D/4D ueber den originalen Bluetooth-Adapter ("BLE pult", PU-28) als Dieselheizung Variante 5:
// Ein/Aus, Stufe, Solltemperatur. BETA, ungetestet. docs/protokolle/autoterm_uart.md
#ifndef BMS_AUTOTERM_ON
#define BMS_AUTOTERM_ON BMS_HEATER_ON
#endif
#ifndef BMS_FRIDGE_ON
#define BMS_FRIDGE_ON 1
#endif
// Truma Cooler C44 / C69 (Kompressor-Kuehlbox, Bluetooth): Ein/Aus, Soll je Zone. BETA, ungetestet.
// docs/protokolle/truma_cooler_ble.md
#ifndef BMS_TRUMA_COOLER_ON
#define BMS_TRUMA_COOLER_ON 1
#endif
// Dometic CFX3 (DDM1) / CFX5 (DDM2) Kompressor-Kuehlbox, Bluetooth mit Kopplung, Dauerverbindung. BETA, ungetestet.
// docs/protokolle/dometic_ddm.md
#ifndef BMS_CFX_ON
#define BMS_CFX_ON 1
#endif
// Engel MT35/MT45 (Kompressor-Kuehlbox, Bluetooth, ASCII-Hex-Rahmen): Soll, Akkuschutz. BETA, ungetestet.
// docs/protokolle/engel_ble.md
#ifndef BMS_BERGER_ON
#define BMS_BERGER_ON 1        // Berger-Akku mit ASCII-Protokoll (App "Berger"), seit 0.2.31, BETA
#endif
// Akkus mit dem Namen "BT-Battery" (PowerBoozt, Wattstunde Nova): ASCII-Hex-Rahmen wie Berger, bei Nova XOR-verknuepft.
// PowerBoozt an einem 200-Ah-Akku bestaetigt, Nova BETA. Auswertung in bms_btbat.h
#ifndef BMS_BTBAT_ON
#define BMS_BTBAT_ON 1
#endif
#ifndef BMS_ENGEL_ON
#define BMS_ENGEL_ON 1
#endif
// Iceco Zwei-Zonen-Kuehlbox (Bluetooth, ASCII, Dienst FFF0): Soll je Zone, Ein/Aus, Ist, Spannung. BETA, ungetestet.
// Protokollwissen aus jeremyroe/HA-Iceco-Integration (MIT), eigene Umsetzung. docs/protokolle/iceco_ble.md
#ifndef BMS_ICECO_ON
#define BMS_ICECO_ON 1
#endif
// Thetford iNDUS (Toilette mit Grau-/Schwarzwassertank, Dosierung, optional Frischwasser): verbinden, lesen, trennen –
// nur lesend. BETA, UNGETESTET. docs/protokolle/thetford_indus_ble.md. Nicht im Mini-Display (Platz).
#ifndef BMS_INDUS_ON
#if PANEL_SATELLITE
#define BMS_INDUS_ON 0
#else
#define BMS_INDUS_ON 1
#endif
#endif
// Offgridtec-Akku (App "Offgridtec Akku Viewer", Bluetooth-Teil von Topband): Akku sendet von selbst ASCII-Hex-Rahmen
// 'm' … 0x03 auf FFE4, das Panel hoert nur zu (sendet nichts). Kein fester Name -> nur von Hand zuzuordnen.
// BETA, UNGETESTET. docs/protokolle/offgridtec_topband.md. Nicht im Mini-Display (Platz, keine Auswahl von Hand).
#ifndef BMS_OFFGRIDTEC_ON
#if PANEL_SATELLITE
#define BMS_OFFGRIDTEC_ON 0
#else
#define BMS_OFFGRIDTEC_ON 1
#endif
#endif
// SmartBat-Akkus (Name "SmartBat-A…"/"SmartBat-B…", App "LiFePO4 Power"): Befehle "+R<Adr><Reg><Anzahl>" und Antworten
// "+RD,<Reg><Daten>" als Text, jedes Byte mit einem Schluessel aus dem Namen XOR-verknuepft; Typ B = Smart-Battery-
// Standard (Adresse 16), Typ A = Adresse AA. BETA, UNGETESTET. docs/protokolle/smartbat.md. Nicht im Mini-Display.
#ifndef BMS_SMARTBAT_ON
#if PANEL_SATELLITE
#define BMS_SMARTBAT_ON 0
#else
#define BMS_SMARTBAT_ON 1
#endif
#endif
// AquaMeter-Wasserzaehler (aquameter.pt, App "AquaMeter"): Nordic UART (6E400001…), Textzeilen. Das Geraet zaehlt
// selbst (Tankinhalt, Durchfluss, Verbrauch heute) und schickt "v=2|Q|…"; Befehle FULL, ADJ, SET_MAX, SET_LOW.
// Kurz verbinden wie die Akkus. BETA, UNGETESTET. Protokollwissen aus der App-Auswertung, docs/protokolle/aquameter.md.
#ifndef BMS_AQUAMETER_ON
#if PANEL_SATELLITE
#define BMS_AQUAMETER_ON 0
#else
#define BMS_AQUAMETER_ON 1
#endif
#endif
// WattCycle-Akkus (App "WattCycle", Name "WT…"/"XDZN…"): eigenes "WATT"-Protokoll auf FFF0 (Schreiben FFF2, Notify FFF1),
// vorher "HiLink" an FFFA; Rahmen 7E/1E … CRC-16/Modbus 0D, Register 140 Werte, 141 Status/MOS/Alarme, 146 Produkt.
// Nur lesen. BETA, UNGETESTET. Protokollwissen aus der App-Auswertung, docs/protokolle/wattcycle.md. Nicht im Mini-Display.
#ifndef BMS_WATTCYCLE_ON
#if PANEL_SATELLITE
#define BMS_WATTCYCLE_ON 0
#else
#define BMS_WATTCYCLE_ON 1
#endif
#endif
// Buettner-/Dometic-Energietechnik (MT-Serie, TEMPRA-Akku, SC-Laderegler, Netzlader, Wechselrichter) ueber den
// "N-BUS" per Bluetooth: Telit Terminal I/O (Dienst FEFB, kreditbasiert). Dauerverbindung; ASCII-Befehle
// (APP+AEN=<Token>, APP+NET, APP+RDN=1, Keepalive) und 8-Byte-Rahmen '#' Familie Unteradr. Typ + 4 Byte als Werte.
// NUR LESEN – keine Schreibbefehle (Firmware/Netz/Grenzwerte bewusst weggelassen, Sicherheitsregel). BETA, UNGETESTET.
// Protokollwissen aus der App-Auswertung (privat) und aiobmsble dometic_bms (Apache-2.0, eigene Umsetzung).
#ifndef BMS_BUETTNER_ON
#if PANEL_SATELLITE
#define BMS_BUETTNER_ON 0
#else
#define BMS_BUETTNER_ON 1
#endif
#endif
// CTEK Battery Sense (12-V-Batteriewaechter, Dienst 812CA8ED, Name "CTEK"): kurz verbinden, mit MD5(Salt + 16-Zeichen-
// Aufkleber-Code) auf A1D67C01 freischalten, dann koppeln (Just Works) und Spannung (631994F8, 2 B LE /2048) sowie
// Temperatur (B5634099, 1 B signed /2) lesen. Ladezustand grob aus der Spannung geschaetzt. NUR LESEN. BETA, UNGETESTET.
// Protokollwissen/Salt aus dtech77pl/esphome-ctek-battery-sense (MIT) und Danw33/py-ctek-battery-sense (Apache-2.0),
// eigene Umsetzung. docs/protokolle/ctek_battery_sense.md. Aufkleber-Code ins Feld "PIN".
#ifndef BMS_CTEK_ON
#if PANEL_SATELLITE
#define BMS_CTEK_ON 0
#else
#define BMS_CTEK_ON 1
#endif
#endif
// ECTIVE / Olys / Antarion Solar (MPPT-Laderegler DSC/SC Gen.1, App "ECTIVE Solar", Code com.xuaya.olyssolar):
// TI-CC254x-Modul (Dienst FFF0 bzw. FFE0, Notify z. B. FFE1/FFF6). Dieselbe App-Familie deckt Olys MPPT5012A/5025A-
// DUO-BT und Antarion MPPT BT 10/20/30 A mit ab. Das Datenmodell ist bekannt (PV/Batterie/Last/Historie), die
// BYTE-POSITIONEN aber NICHT (kein oeffentliches Projekt). Darum NUR MITSCHNITT: alle Notify abonnieren, Kandidaten-
// Kommandos 014B/024B (ASCII + Hex) senden und das Empfangene als Hex ins Debug-Log schreiben (-> PC-Werkzeug
// ective_decode.py findet die Positionen aus dem Mitschnitt). KEIN Werte-Parser (nicht raten). BETA. Erkennung nur
// ueber den beworbenen Namen "Solar regulator" oder von Hand. docs/protokolle/ective_solar.md.
#ifndef BMS_ECTIVE_ON
#if PANEL_SATELLITE
#define BMS_ECTIVE_ON 0
#else
#define BMS_ECTIVE_ON 1
#endif
#endif
// Enerdrive ePRO / TBS Dashboard Mobile (App "ePRO Battery Monitor", = TBS Electronics "Dashboard Mobile"):
// zwei Wege. Weg A = BT-1-Schema wie Renogy (Dienst FFD0 Schreiben FFD1, FFF0 Notify FFF1) mit Modbus RTU,
// Registerkarte wie SRNE/Rover -> TBS Omnicharge Solar ist bereits von unserem Renogy-Treiber abgedeckt
// (einfach als "Renogy Laderegler" von Hand hinzufügen, kein eigener Treiber). Weg B = TBS-eigener Dienst
// 65333333-… mit "DataDump"-Paketen (ePRO Plus, Expert Modular, Omnicharge2/DC über den QuickLink-Dongle).
// Paketformat NICHT bekannt -> BMS_TBS ist NUR Weg B und NUR MITSCHNITT (alle Notify abonnieren, Empfang hex ins
// Debug-Log). KEIN Werte-Parser. BETA. docs/protokolle/enerdrive_tbs.md. Erkennung nur über den TBS-Dienst oder von
// Hand (FFD0/FFF0 wäre zu allgemein und würde mit Renogy kollidieren).
#ifndef BMS_TBS_ON
#if PANEL_SATELLITE
#define BMS_TBS_ON 0
#else
#define BMS_TBS_ON 1
#endif
#endif
// intAct Battery-Guard GL10 (App "Battery-Guard", com.habakom.intAct): reiner 6/12/24-V-Spannungssender, Name
// "BLE-VoltageCheck", missbraucht den SIG-Dienst "Running Speed and Cadence" 1814 / Merkmal 2A53 (Notify):
// Byte 1-2 = Spannung in mV (Little Endian). Kein Passwort, keine Befehle, nur lesen. BETA. Erkennung Service 1814
// UND Name "BLE-VoltageCheck" (1814 nutzen auch echte Laufsensoren). docs/protokolle/intact_battery_guard.md.
#ifndef BMS_INTACT_ON
#if PANEL_SATELLITE
#define BMS_INTACT_ON 0
#else
#define BMS_INTACT_ON 1
#endif
#endif
// Liontron LiFePO4 mit EKOcast (Telink-Funkchip, Hersteller-ID 0x0211): Werte offen in Werbepaketen, keine Verbindung,
// kein Passwort. BETA, ungetestet. Nach der Liontron-Doku "BLE ADV protocol" (2024) und dem Victron-Treiber von der
// EKOcast-Seite (nur Protokollwissen, eigene Umsetzung). docs/protokolle/liontron_ekocast.md. Aeltere Liontron mit
// JBD-BMS laufen weiter als JBD.
#ifndef BMS_LIONTRON_ON
#define BMS_LIONTRON_ON 1
#endif
// Akku am CAN-Bus mit dem verbreiteten Wechselrichter-Protokoll (Pylontech/SMA/Victron-kompatibel, 500 kbit/s, 0x351
// Grenzen, 0x355 SoC/SoH, 0x356 V/A/°C, 0x359/0x35A Alarme, 0x35C Freigaben, 0x35E Hersteller). Nur mithoeren – ein
// anderer Teilnehmer (Wechselrichter, Cerbo) muss die Nachrichten bestaetigen. BETA, ungetestet. Wirkt nur mit WITH_CAN.
// Protokollwissen u. a. aus mr-manuel/venus-os_dbus-serialbattery (AGPL-3.0) – eigene Umsetzung, kein Code uebernommen.
#ifndef BMS_CANBAT_ON
#define BMS_CANBAT_ON 1
#endif
#define BMS_CAN_KEY "can-pylontech-bus"   // Platzhalter statt MAC (17 Zeichen wie eine MAC-Adresse)
// Büttner / Dometic TEMPRA-Akku am N-BUS-Kabel (LIN 19200, nur mithoeren ueber einen LIN-Transceiver). Die
// Rahmen (nbus.cpp) tragen dieselben Datentyp-Codes wie der Bluetooth-Weg. Schalter in nbus.h (WITH_NBUS).
#ifndef BMS_NBUS_ON
#if PANEL_SATELLITE
#define BMS_NBUS_ON 0
#else
#define BMS_NBUS_ON 1
#endif
#endif
#define BMS_NBUS_KEY "nbus-tempra-akku1"   // Platzhalter statt MAC (17 Zeichen)
// Akku am RS485-Kabel (Modus "Akku (BMS)" eines RS485-Anschlusses): ein Akku je Anschluss, Platzhalter
// "rs485-batt-bus-01" bzw. "-02" statt MAC. Schalter BMS_RS485_ON in bms_wire.h. BETA, ungetestet.
#define BMS_RS485_KEY_FMT "rs485-batt-bus-%02d"
#define BMS_TANKS 4   // Kanaele je SuperSense-Tankmodul

// Hoechstzahl eingerichteter Geraete (Akkus, Power Stations, Sensoren, Heizung, Kuehlbox zusammen). Sensoren
// verbinden sich nicht und kosten kaum Speicher; das kleine Victron-Display (ohne PSRAM) bleibt bei 6.
#ifndef BMS_MAX
#if PANEL_SATELLITE
#define BMS_MAX 6
#else
#define BMS_MAX 12
#endif
#endif
#define BMS_KEY_PREFIX "bms:"

enum BmsModel : uint8_t {
  BMS_UNKNOWN = 0, BMS_SUPERB = 1, BMS_PQ_HEX = 2, BMS_PQ_ASCII = 3,
  BMS_BULLTRON = 4,   // Daly (Bulltron verbaut Daly): Modbus D2, zweite Variante 0x81/0x51
  BMS_JBD = 5, BMS_JK = 6, BMS_LITIME = 7, BMS_RENOGY = 8, BMS_ECOWORTHY = 9, BMS_ANT = 10, BMS_VATRER = 11,
  // Renogy: BT-TH-… (BT-1/BT-2-Modul) sagt nicht, was dahinter haengt – die erste Verbindung klaert es
  // (Laderegler, DC-DC-Lader oder Akku) und speichert das Ergebnis
  BMS_RENOGY_BT = 12, BMS_RENOGY_SOLAR = 13, BMS_RENOGY_DCC = 14, BMS_RENOGY_INV = 15, BMS_RENOGY_SHUNT = 16,
  BMS_RENOGY_PRO = 17,  // Renogy-Akku "Pro" (RNGRBP…/RNGC…, Hersteller-ID 0xE14C): Adresse 0xFF, Strom in 0,1 A
  BMS_BLUETTI = 18, BMS_ALLPOWERS = 19,  // Power Stations (bms_ps.inc)
  BMS_ANKER = 20 /*C1000, C800, F2600*/, BMS_ANKER_C300 = 21, BMS_ANKER_G2 = 22 /*C1000 Gen 2*/, BMS_ANKER_F3800 = 23,
  BMS_ECOFLOW = 24 /*Delta 2, River 2*/, BMS_ECOFLOW_PB = 25 /*River 3, Delta 3*/,
  BMS_SS_TANK = 26,  // SuperSense Tankmodul (SSBT)
  BMS_RUUVI = 27,    // Ruuvi Tag / Air (nur Werbepakete)
  BMS_SWITCHBOT = 28,// SwitchBot Meter / Meter Plus / Outdoor Meter (nur Werbepakete)
  BMS_SIMARINE = 29, // Simarine STRx Tanksensor (nur Werbepakete)
  BMS_BTHOME = 30,   // BTHome v2 (nur Werbepakete)
  BMS_HEATER = 31,   // China-Dieselheizung
  BMS_FRIDGE = 32,   // Kompressor-Kuehlbox
  BMS_BRIGHTEMS = 33, // Power Station mit App "BrightEMS" (Fossibot, AFERIY, Sydpower, ABOK)
  BMS_INDUS = 34,     // Thetford iNDUS Sanitaersystem (bms_indus.inc)
  BMS_LIONTRON = 35,  // Liontron EKOcast (nur Werbepakete)
  BMS_CANBAT = 36,    // Akku am CAN-Bus (Pylontech-Protokoll, nur mithoeren)
  BMS_RS485 = 37,     // Akku am RS485-Kabel (JBD, Daly, JK – Abfrage in rs485.cpp, Auswertung bms_wire.cpp)
  BMS_TRUMA_C44 = 38, // Truma Cooler C44 (eine Zone, Turbo)
  BMS_TRUMA_C69 = 39, // Truma Cooler C69 (zwei Zonen)
  BMS_CFX = 40,       // Dometic CFX3 / CFX5 (Kuehlbox, Dauerverbindung)
  BMS_ENGEL = 41,     // Engel MT35/MT45 (Kuehlbox, Dienst 0x1000)
  BMS_BERGER = 42,    // Berger-Akku, ASCII ":…~" (App "Berger"; nur von Hand zuzuordnen)
  BMS_RENOGY_PS = 43, // Renogy-Powerstation (BT-TH-… mit Modell RPS…-PCS-…: "Phoenix"; RNGRPS…: "PEX"), BETA
  BMS_RENOGY_SHUNT500 = 44, // Renogy Smart Shunt 500 (RNGSHUNT500…, Modbus), BETA
  BMS_OFFGRIDTEC = 45, // Offgridtec / Topband (ASCII-Hex 'm'…0x03 auf FFE4, nur zuhoeren; nur von Hand zuzuordnen), BETA
  BMS_SMARTBAT = 46,   // "SmartBat-A…"/"SmartBat-B…" (App "LiFePO4 Power"): XOR-Schluessel aus dem Namen, Register einzeln, BETA
  BMS_WATTCYCLE = 47,  // WattCycle ("WT…"/"XDZN…", WATT-Protokoll auf FFF0, "HiLink" an FFFA), nur lesen, BETA
  BMS_AQUAMETER = 48,  // AquaMeter-Wasserzaehler (Nordic UART, Textzeilen), Tank + Befehle, BETA
  BMS_BUETTNER = 49,   // Buettner / Dometic ueber Bluetooth (Telit Terminal I/O FEFB, kreditbasiert), nur lesen, BETA
  BMS_NBUS = 50,       // Buettner / Dometic TEMPRA-Akku am N-BUS-Kabel (LIN, nbus.cpp), nur mithoeren, BETA
  BMS_CTEK = 51,       // CTEK Battery Sense (Dienst 812CA8ED, Unlock MD5(Salt+Code), Spannung/Temperatur), nur lesen, BETA
  BMS_ECTIVE = 52,     // ECTIVE / Olys / Antarion Solar (Dienst 18F0, "OK" an 2AF1, 39-Ziffern-ASCII-Rahmen), nur lesen, BETA
  BMS_TBS = 53,        // Enerdrive ePRO / TBS (QuickLink-Dienst 65333333-…, Weg B); Weg A = Renogy Laderegler. BETA
  BMS_INTACT = 54,     // intAct Battery-Guard GL10 ("BLE-VoltageCheck", Service 1814/2A53, nur Spannung), nur lesen, BETA
  BMS_ICECO = 55,      // Iceco Zwei-Zonen-Kuehlbox (Dienst FFF0, ASCII, Dauerverbindung), BETA
  BMS_BTBAT = 56       // "BT-Battery": PowerBoozt, Wattstunde Nova (Dienst FFF0, ASCII ":0154…~"), nur lesen; Nova BETA
};

// Geraeteart (bestimmt die Kachel: Akku/Shunt = Batteriewaechter, sonst Solar, Ladebooster, Wechselrichter)
enum BmsDev : uint8_t {
  BMS_DEV_BATTERY = 0, BMS_DEV_SOLAR = 1, BMS_DEV_DCDC = 2, BMS_DEV_INVERTER = 3, BMS_DEV_SHUNT = 4, BMS_DEV_PSTATION = 5,
  BMS_DEV_TANK = 6,  // Tankmodul: tank_pct/tank_temp je Kanal
  BMS_DEV_CLIMATE = 7,  // Klima-Sensor (Ruuvi): temp, hum, press, co2, pm25
  BMS_DEV_HEATER = 8,   // Dieselheizung: ht_*, temp = Innenraum, volt = Versorgung
  BMS_DEV_FRIDGE = 9    // Kuehlbox: fr_*, volt = Versorgung, soc = Akku %
};
BmsDev bms_dev_of(BmsModel m);
// Rubrik in den Einstellungen/Weboberflaechen: Akkus (inkl. Shunt, Renogy-Laderegler …), Power Stations, Sensoren
// (Klima, Tank, BTHome), Dieselheizung/Kuehlbox (unter Gas/Heizung)
enum BmsCat : uint8_t { BMS_CAT_BAT = 0, BMS_CAT_PS = 1, BMS_CAT_SENSOR = 2, BMS_CAT_HEAT = 3, BMS_CAT_FRIDGE = 4 };   // Heizung / Kuehlbox: eigene Menuepunkte
BmsCat bms_cat_of(BmsModel m);
// Abgleich/Erweiterung nach patman15/aiobmsble (Apache-2.0): Daly-Varianten und -Erkennung, JK-Aufbau nach
// Firmware-Version, LiTime/Redodo-Hersteller-ID 0x585A, Renogy (BT-TH-…), Eco-Worthy (ECO-WORTHY…/DCHOUSE…).

// Thetford iNDUS: Fuellstaende 0 Schwarz-, 1 Grau-, 2 Frischwasser in % (-1 = keiner), Meldung (7-stelliger Code),
// Ausstattung, Tankvolumen/Schwellen (Schwarz, Grau) und Kartuschen A/B/C (Spuel-, Grau-, Schwarzwasser)
struct IndusVals {
  int lvl[3] = {-1, -1, -1};
  int32_t err = 0;
  float volt = NAN, temp = NAN;
  int8_t fw = -1, crtu = -1;                                     // Frischwasser-/Dosiermodul vorhanden (-1 unbekannt)
  int vol[2] = {-1, -1}, full[2] = {-1, -1}, warn[2] = {-1, -1};   // Volumen (l), Voll-/Warnschwelle (%)
  int cart[3] = {-1, -1, -1};                                    // Kartusche: Fuellstand, -1 keine, -2 unbekannt
};
std::string bms_indus_msg(int32_t code, int *level = nullptr);   // Meldung als Text ("" = keine), level 1 = Warnung

struct BmsInfo {
  std::string key, mac, name;
  BmsModel model = BMS_UNKNOWN;
  std::string model_text;             // "Super B", ergaenzt um das Modell aus der Geraete-Info
  std::string serial, firmware;
  bool connected = false;
  bool has = false;                   // mindestens ein Statuspaket empfangen
  bool pin_set = false;               // Kopplungs-PIN gespeichert (Super B)
  bool pin_need = false;              // Geraet hat beim Koppeln eine PIN verlangt
  int32_t age_s = -1;                 // Sekunden seit dem letzten Statuspaket
  int soc = -1, soh = -1;             // %
  float volt = NAN, amp = NAN;        // Strom: + laden, - entladen
  int32_t ttg_s = -1;                 // Restzeit bis leer, -1 = unbekannt
  bool ok = true, charging = false, discharging = false, low = false;
  bool charge_allowed = true, discharge_allowed = true;
  float temp = NAN;                   // Akku-Temperatur °C (Power Quarry)
  int cycles = -1;                    // Ladezyklen (Power Quarry)
  int capacity_ah = 0;                // Nennkapazitaet (Power Quarry, fuer die Restzeit)
  std::vector<uint16_t> cells_mv;     // Zellspannungen (Power Quarry)
  uint32_t alarms = 0;                // Alarmbits (Power Quarry binaer), 0 = keine
  // Lade-/Entladegrenzen, die der Akku dem Wechselrichter vorgibt (CAN-Akku), NAN = unbekannt
  float lim_cv = NAN, lim_cc = NAN, lim_dv = NAN, lim_dc = NAN;
  std::string status;                 // "Verbunden", "Verbinde …", "Nicht erreichbar" …
  // Renogy-Geraete (dev != Akku): volt/amp = Batterie bzw. Ladestrom; NAN/-1 = unbekannt
  uint8_t dev = BMS_DEV_BATTERY;      // BmsDev
  float pv_v = NAN, pv_w = NAN;       // Solar-Eingang
  float in_v = NAN, in_a = NAN, in_w = NAN;   // Lichtmaschine (DC-DC-Lader)
  float load_a = NAN, load_w = NAN;   // Lastausgang (Laderegler)
  float ac_v = NAN, ac_a = NAN, ac_w = NAN, ac_hz = NAN, grid_v = NAN;   // Wechselrichter: Ausgang, Netz-Eingang
  float starter_v = NAN;              // Smart Shunt: Starterbatterie
  int yield_wh = -1;                  // Ertrag heute
  int chg_state = -1;                 // Ladephase bzw. Zustand in Victron-Nummerierung (victron_state_text)
  // Power Stations: Leistungen in W, Schalter -1 unbekannt / 0 aus / 1 an
  float ps_in_w = NAN, ps_out_w = NAN, ps_ac_in_w = NAN, ps_dc_in_w = NAN, ps_ac_out_w = NAN, ps_dc_out_w = NAN;
  int8_t ac_on = -1, dc_on = -1, usb_on = -1;
  bool can_ac = false, can_dc = false, can_usb = false;   // Ausgang schaltbar (bms_set_output, bms_set_usb)
  int remain_min = -1;                // Restzeit laut Geraet
  // Tankmodul (BMS_DEV_TANK): Fuellstand % und Temperatur je Kanal, -1/NAN = kein Sensor am Kanal
  int tank_pct[BMS_TANKS] = {-1, -1, -1, -1};
  int tank_raw[BMS_TANKS] = {-1, -1, -1, -1};
  float tank_temp[BMS_TANKS] = {NAN, NAN, NAN, NAN};
  uint8_t tank_names = 0;   // 0 = "Tank 1…4", 1 = iNDUS (Schwarz-, Grau-, Frischwasser), victron.h vic_tank_name
  IndusVals in;             // Thetford iNDUS
  // Klima-Sensor (BMS_DEV_CLIMATE): temp = Temperatur, volt = Batterie; NAN/-1 = nicht gemeldet
  float hum = NAN, press = NAN, pm25 = NAN;   // % rF, hPa, µg/m³
  int co2 = -1;                               // ppm (Ruuvi Air)
  float acc[3] = {NAN, NAN, NAN};             // Ruuvi Tag (Format 5): Beschleunigung x/y/z in g, fuer die Wasserwaage
  // Simarine STRx: Inhalt in l (NAN = Kapazitaet unbekannt), Tankart 0 sonstige, 1 Frisch-, 2 Grau-, 3 Schwarzwasser,
  // 4 Kraftstoff (-1 unbekannt), Modus 1..3 verschluesselt / 4 offen (0 unbekannt)
  float tank_l = NAN, tank_cap_l = NAN;
  int tank_kind = -1, sm_mode = 0;
  // AquaMeter: Durchfluss l/min, Verbrauch heute/gestern l, Reserve-Schwelle l, Kalibrierung laeuft (-1 unbekannt)
  float aq_flow = NAN, aq_today = NAN, aq_yest = NAN, aq_low = NAN;
  int aq_cal = -1;
  // BTHome: Zustaende als Text ("Tür offen", "Bewegung", "Taster: kurz" …), "" = keine
  std::string note;
  // Dieselheizung: an -1/0/1, Schritt (0 bereit, 1 Selbsttest, 2 Zuendung, 3 laeuft, 4 kuehlt ab, 6 lueftet),
  // Art (1 Stufe, 2 Temperatur), Stufe 1..10, Soll-°C, Fehlercode (0 = keiner), Brennkammer °C, CO ppm (-1)
  int ht_on = -1, ht_step = -1, ht_mode = -1, ht_level = -1, ht_set = -1, ht_err = 0, ht_co = -1;
  float ht_case = NAN;
  // Kuehlbox: an -1/0/1, Eco -1/0/1, Zonen 0..2, Soll/Ist je Zone in °C (-128 = keiner), waehlbarer Bereich
  int fr_on = -1, fr_eco = -1, fr_zones = 0, fr_set[2] = {-128, -128}, fr_cur[2] = {-128, -128}, fr_min = -20, fr_max = 20;
  // Panel: Geraet haengt an einem Satelliten (Name des Satelliten, "" = am Panel). Einrichten, Umbenennen und Entfernen
  // gehen dann nur in der Weboberflaeche des Satelliten; Werte und Bedienen wie bei eigenen Geraeten.
  std::string sat;
};

struct BmsFound {
  std::string mac, name;
  uint8_t addr_type = 0;
  int rssi = 0;
  BmsModel model = BMS_UNKNOWN;
  bool service = false;               // wirbt mit dem Dienst des Herstellers (sicherer Treffer)
  std::string product;                // z. B. "VB101" (Power Quarry)
  int capacity_ah = 0, cells = 0;     // aus der Produkttabelle (Power Quarry)
  bool configured = false;
  std::string serial;                 // EcoFlow: Seriennummer aus den Werbedaten
  uint8_t enc = 7;                    // EcoFlow: Verschluesselungsart
};

// Waehrend der Suche gesehenes Bluetooth-Geraet, das keinem Akku-Typ zugeordnet werden konnte – zum Zuordnen von Hand
struct BmsSeen {
  std::string mac, name, svc;   // svc: beworbene Dienste (kurz, z. B. "ffe0 fff0")
  uint8_t addr_type = 0;
  int rssi = 0;
  uint16_t mid = 0;             // Hersteller-ID (0 = keine)
};

const char *bms_model_text(BmsModel m);

#if WITH_BMS
class NimBLEAdvertisedDevice;
void bms_begin();
uint32_t bms_version();
bool bms_has_devices();
// Bluetooth-Ablauf (nur aus dem Scan-Task von truma.cpp)
bool bms_on_adv(const NimBLEAdvertisedDevice *dev);   // true = Akku-Kandidat (waehrend der Suche)
void bms_scan_wanted(bool &passive, bool &active);
bool bms_want_connect();
void bms_connect_now();                               // Scan ist gestoppt, blockiert einige Sekunden
// Abfragen und Einrichten
std::vector<BmsInfo> bms_list();
bool bms_get(const std::string &key, BmsInfo &out);
void bms_discovery_start();                           // 60 s aktiv suchen
bool bms_discovery_running();
std::vector<BmsFound> bms_found();
std::vector<BmsSeen> bms_seen();                      // nicht zugeordnete Geraete der letzten Suche
// Dieses Geraet gehoert einem anderen Modul (z. B. Rotarex-DIMES-Gassensor): steht es hier faelschlich als
// Bluetooth-Geraet, wird es nicht mehr verbunden und bekommt einen Hinweis als Status.
void bms_note_foreign(const std::string &mac);
std::string bms_add(const std::string &mac, uint8_t addr_type, const std::string &name, BmsModel model,
                    int capacity_ah = 0, int cells = 0);   // "" = ok
bool bms_want_poll();                                 // Power Quarry: Abfrage faellig (Scan-Task)
void bms_poll_now();                                  // Abfrage ausfuehren, blockiert 1–3 s (Scan laeuft weiter)
void bms_remove(const std::string &mac);
void bms_rename(const std::string &mac, const std::string &name);
void bms_set_pin(const std::string &mac, const std::string &pin);   // Kopplungs-PIN (nur Ziffern, "" = keine)
std::vector<std::string> bms_log();                   // letzte Meldungen (Fehlersuche ueber die Weboberflaeche)
bool bms_set_output(const std::string &mac, bool ac, bool on);   // Power Station: AC- bzw. DC-Ausgang schalten
bool bms_set_usb(const std::string &mac, bool on);               // Power Station: USB-Ausgang schalten (Renogy)
// Dieselheizung: what 0 = ein/aus (value 1/0), 1 = Stufe (1..10), 2 = Solltemperatur (°C)
bool bms_heater_cmd(const std::string &mac, int what, int value);
// Kuehlbox: what 0 = ein/aus (value 1/0), 1 = Soll Zone 1 (°C), 2 = Soll Zone 2 (°C)
bool bms_fridge_cmd(const std::string &mac, int what, int value);
// AquaMeter: how "fill" = Tank voll, "add" = v l nachgefuellt, "setl" = Inhalt v l, "size" = Tankgroesse v l,
// "low" = Reserve-Schwelle v l. Wird bei der naechsten (sofortigen) Verbindung gesendet.
bool bms_water_cmd(const std::string &mac, const char *how, float v);
// AquaMeter-Werte als Kacheln "satio:AquaMeter/analog<idx>": zugehoeriger Geraeteschluessel "bms:<mac>" ("" = keiner)
#define AQ_SAT_ID "AquaMeter"
std::string bms_aq_point_key(uint8_t idx);
// EcoFlow: Benutzer-ID des Kontos (fuer die Anmeldung an der Power Station). Anmeldung holt sie per HTTPS.
bool bms_ef_uid_set();
std::string bms_ef_uid_hint();                        // "…1234" (nur die letzten Stellen)
void bms_ef_set_uid(const std::string &uid);
std::string bms_ef_login_start(const std::string &email, const std::string &password);   // "" = gestartet
int bms_ef_login_state();                             // 0 nichts, 1 laeuft, 2 ok, 3 Fehler
std::string bms_ef_login_text();
std::string bms_value_text(const BmsInfo &b);         // Kurzfassung ("78 %  ·  13,25 V  ·  40 W", Solar: W · V · Phase)
std::vector<std::pair<std::string, std::string>> bms_rows(const BmsInfo &b);   // alle Werte (Bezeichnung, Wert)
std::string bms_cells_text(const BmsInfo &b);   // "3,312–3,327 V  ·  Δ 15 mV", "" ohne Zellwerte
std::vector<std::pair<std::string, std::string>> bms_cell_rows(const BmsInfo &b);   // je Zelle eine Zeile
// Akku am RS485-Kabel: Werte einer Abfrage von rs485.cpp (proto: BmsWireProto aus bms_wire.h)
struct BmsWireVals;
void bms_wire_feed(int bus, uint8_t proto, const BmsWireVals &v);
// Diagnose (serieller Befehl "renogy scan"): beim naechsten Abruf eines Renogy-Geraets die bekannten Registerbereiche
// roh ins Debug-Log schreiben (unbekannte Geraete wie Powerstations zuordnen)
void bms_renogy_scan();
#else
inline void bms_renogy_scan() {}
inline void bms_begin() {}
inline uint32_t bms_version() { return 0; }
inline bool bms_has_devices() { return false; }
inline std::vector<BmsInfo> bms_list() { return {}; }
inline bool bms_get(const std::string &, BmsInfo &) { return false; }
inline bool bms_set_output(const std::string &, bool, bool) { return false; }
inline bool bms_set_usb(const std::string &, bool) { return false; }
inline bool bms_heater_cmd(const std::string &, int, int) { return false; }
inline bool bms_fridge_cmd(const std::string &, int, int) { return false; }
inline bool bms_water_cmd(const std::string &, const char *, float) { return false; }
inline std::string bms_aq_point_key(uint8_t) { return ""; }
#endif

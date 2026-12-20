// Satelliten-Protokoll (MQTT) – gemeinsam fuer die Satelliten-Firmware und das Panel
//
// Ein Satellit ist ein eigener ESP32, der Truma LevelControl, Mopeka und Victron per Bluetooth liest und die Werte
// an den MQTT-Broker schickt. Topics (alle "retained", <base> = "panelsat"):
//   <base>/<id>/online              "online" / "offline" (Last Will)
//   <base>/<id>/info                {"name","fw","ip","rssi","uptime","heap"}
//   <base>/<id>/truma/<mac>         Werte eines LevelControl  (Felder wie TrumaInfo)
//   <base>/<id>/mopeka/<mac>        Werte eines Mopeka-Sensors (Felder wie MopekaInfo)
//   <base>/<id>/victron/<mac>       Werte eines Victron-Geraets (Felder wie VictronInfo)
//   <base>/<id>/bms/<mac>           Akku, Power Station, Laderegler, Dieselheizung, Kuehlbox, Klima-/Tanksensor (BmsInfo)
//   <base>/<id>/heat/<art>          Heizung (TrumaHeatInfo), <art> = cpplus | inetx | inetbox | alde
//   <base>/<id>/cmd                 Befehle an den Satelliten, z. B. {"measure":"<mac>"} (leer = alle)
// Geraete-Befehle (alle Wege gleich, siehe "Geraete-Befehle" unten): {"dev":"bms"|"heat","id":..,"op":..,...}
// Eigene Sensoren und Schalter direkt am Satelliten (siehe SatPoint unten):
//   <base>/<id>/sensor/<punkt>      {"name","kind","value","unit","class","ok",...}  z. B. punkt = "tank1", "temp2"
//   <base>/<id>/switch/<punkt>      {"name","kind","on",...}   schalten mit .../switch/<punkt>/set "ON"/"OFF"/"TOGGLE"
// Ein leerer Inhalt auf einem Geraete-Topic heisst: Geraet wurde am Satelliten entfernt.
// "age" ist das Alter der Werte beim Senden in Sekunden; der Empfaenger zaehlt selbst weiter.
//
// Drei Wege zum Panel (am Satelliten einzeln waehlbar):
//   MQTT       die Topics oben
//   UDP        je Geraet ein Paket {"sat":<id>,"name":<Satellit>,"type":"truma|mopeka|victron|bms|heat|sensor|switch",
//              "mac":..,"d":{..}}
//              bzw. {"sat":..,"type":"info",...} an Port SAT_UDP_PORT (Broadcast oder feste Panel-IP)
//   Bluetooth  Werbepakete mit Herstellerdaten (Kennung 0xFFFF, "P"), je Paket ein Geraet in Kurzform, verschluesselt,
//              der Satellit wechselt jede Sekunde zum naechsten Geraet. Ohne Namen und Statustexte.
#pragma once
#include <ArduinoJson.h>
#include <math.h>
#include <string>
#include <vector>
#include "truma.h"
#include "mopeka.h"
#include "victron.h"
#include "bms.h"
#include "truma_heat.h"

#define SAT_BASE "panelsat"
#define SAT_UDP_PORT 47811
#define SAT_ADV_COMPANY 0xFFFF   // Bluetooth-SIG-Kennung fuer Tests/eigene Zwecke
enum SatType : uint8_t {
  SAT_T_TRUMA = 1, SAT_T_MOPEKA = 2, SAT_T_VICTRON = 3,
  SAT_T_SENSOR = 4,   // eigener Sensor am Satelliten (Tank, Temperatur, Analog, Neigung, Eingang)
  SAT_T_SWITCH = 5,   // Schalter/Relais am Satelliten
  SAT_T_BMS = 6,      // Geraet aus dem Akku-Modul (bms.cpp): Akku, Power Station, Renogy, Heizung, Kuehlbox, Sensor
  SAT_T_HEAT = 7,     // Heizung am Satelliten (Truma CP Plus/Combi per LIN, iNet X, iNet Box, Alde)
};

// ---------------------------------------------------------------- Bluetooth
// Satelliten heissen im Bluetooth-Modus "Satellite-<MAC>" (MAC ohne Doppelpunkte, gross). Die Werte sind mit einem
// gemeinsamen Passwort verschluesselt (AES-128-CTR, Schluessel = SHA-256("PanelSat:" + Passwort), erste 16 Byte;
// Nonce = Bluetooth-MAC des Satelliten + Zaehler). Das Panel nimmt nur Pakete mit passender Pruefsumme an und
// fuegt solche Satelliten automatisch hinzu.
// Paket (Herstellerdaten, max. 26 Byte):
//   [0..1] 0xFF 0xFF  [2] 'P'  [3] Typ<<4 | Version  [4..5] Zaehler
//   verschluesselt: [6..11] MAC des Sensors  [12] Bits (0 Werte da, 1 misst, 2 Liter, 3 Fehler)
//                   [13..] Werte je Typ (max. 11 Byte)  letzte 2 Byte: CRC-16 ueber MAC, Bits und Werte
#define SAT_DEFAULT_PASSWORD "panelsat"

struct SatPoint;   // eigene Anschluesse, siehe unten

void sat_key_from_password(const std::string &pw, uint8_t key[16]);
std::string sat_ble_name(const std::string &ble_mac);   // "aa:bb:.." -> "Satellite-AABB.."

// Klartext-Paket bauen (0 = passt nicht), dann mit sat_adv_seal verschluesseln
size_t sat_adv_encode(uint8_t *out, size_t cap, const TrumaInfo &t);
size_t sat_adv_encode(uint8_t *out, size_t cap, const MopekaInfo &m);
size_t sat_adv_encode(uint8_t *out, size_t cap, const VictronInfo &v);
// Pruefsumme anhaengen und verschluesseln; liefert die neue Laenge (0 = kein Platz)
size_t sat_adv_seal(uint8_t *md, size_t len, size_t cap, const uint8_t key[16], const std::string &sender, uint16_t counter);
// Entschluesseln und pruefen (md inkl. Hersteller-ID, sender = Bluetooth-MAC des Satelliten).
// Liefert Typ und MAC des Sensors und fuellt das passende Ziel.
bool sat_adv_decode(const uint8_t *md, size_t len, const uint8_t key[16], const std::string &sender, SatType &type,
                    std::string &mac, TrumaInfo &t, MopekaInfo &m, VictronInfo &v, SatPoint &sp);

// Vom Bluetooth-Scan (truma.cpp) fuer Herstellerdaten mit Kennung 0xFFFF aufgerufen; true = war ein Satellit.
// Im Panel umgesetzt (panelsat.cpp), im Satelliten leer.
bool panelsat_on_adv(const std::string &sender, const uint8_t *md, size_t len, int rssi);

// ---------------------------------------------------------------- eigene Anschluesse am Satelliten ("Punkte")
// Sensoren und Schalter direkt an den GPIOs des Satelliten. Kennung je Punkt: Art + Nummer, z. B. "tank1", "temp2".
// MQTT:  <base>/<id>/sensor/<punkt>  bzw.  <base>/<id>/switch/<punkt>   (Inhalt: sat_to_json(SatPoint))
//        schalten: <base>/<id>/switch/<punkt>/set  "ON" / "OFF" / "TOGGLE"
// UDP:   {"sat","name","type":"sensor|switch","mac":<punkt>,"d":{...}}; Befehle als verschluesseltes Paket (sat_cmd_*)
// Bluetooth: Typ SAT_T_SENSOR/SAT_T_SWITCH, statt der Sensor-MAC [Art, Nummer, Klasse, 0, 0, 0],
//        Werte: [0..3] float  [4] Sonden mit Kontakt (Bits)  [5] Sondenzahl | 0x80 unplausibel  [6..9] Befehls-Nonce
//        [10] Alter in s. Bits: 0 Wert da, 1 an (Schalter/Eingang), 3 Fehler
enum SatPointKind : uint8_t { SP_NONE = 0, SP_TANK = 1, SP_TEMP = 2, SP_ANALOG = 3, SP_TILT = 4, SP_INPUT = 5, SP_SWITCH = 6 };
enum SatClass : uint8_t {
  SC_NONE = 0, SC_TEMP = 1, SC_HUMIDITY = 2, SC_LEVEL = 3, SC_VOLTAGE = 4, SC_PRESSURE = 5, SC_CURRENT = 6, SC_TILT = 7,
  SC_BINARY = 8,
  SC_ONOFF = 9,     // Zustand an/aus (z. B. Landstrom), angezeigt als "An"/"Aus" statt "zu"/"offen"
  SC_COUNT = 10
};

struct SatPoint {
  std::string id;            // "tank1", "temp2", "analog1", "tilt1", "input1", "switch1"
  SatPointKind kind = SP_NONE;
  uint8_t idx = 0;           // 1..
  std::string name;
  uint8_t cls = SC_NONE;
  std::string unit;
  bool ok = false;           // Wert vorhanden
  float value = NAN;
  bool on = false;           // Schalter/Eingang
  int8_t bri = -1;           // Schalter mit PWM (Dimmer): Helligkeit 1..100 %, -1 = nicht dimmbar
  // Farblicht (Schalter mit mehreren PWM-Kanaelen): lt = SAT_LT_CCT/RGB/RGBW, sonst 0
  uint8_t lt = 0;
  int16_t hue = -1;          // RGB/RGBW: Farbton 0..359
  int8_t hsat = -1;          // RGB/RGBW: Saettigung 0..100
  int16_t ct = -1;           // Warm/Kaltweiss: Farbtemperatur in Mired (SAT_CT_MIN..SAT_CT_MAX)
  uint8_t probes = 0;       // Tank: Sonden mit Wasserkontakt (Bit 0 = Sonde 1)
  uint8_t probes_n = 0;      // Tank: Zahl der Sonden
  bool odd = false;          // Tank: Sonden widersprechen sich (oben nass, unten trocken)
  uint32_t nonce = 0;        // Schalter: aktuelle Befehls-Nonce (UDP/Bluetooth)
  int32_t age_s = -1;
  std::string status;
  // Gasflaschen-Waage (HX711, Wert-Punkte der Zusatzsensoren): Fuellmenge, Leergewicht, Gewicht auf der Waage (kg).
  // sc_kind 2 = Durchflusszaehler (Tank- und Wert-Punkte): sc_cap = Tankgroesse l (0 = kein Tank), sc_kg = Inhalt l,
  // sc_tare = Impulse je Liter, sc_tot = Verbrauch gesamt l, sc_day/sc_yday = Verbrauch heute/gestern l,
  // sc_rate = Durchfluss l/min. sc_kind 0/1 = Gasflaschen-Waage (aeltere Satelliten: 0).
  // sc_cap NAN = keine Waage. Nur MQTT/UDP/RS485 (nicht im Bluetooth-Paket). Panel: Fenster "Flasche gewechselt".
  float sc_cap = NAN, sc_tare = NAN, sc_kg = NAN, sc_tot = NAN, sc_day = NAN, sc_yday = NAN, sc_rate = NAN;
  bool sc_cal = false;
  uint8_t sc_kind = 0;
  // nur im Panel
  bool confirm_off = false;   // Schalter: Ausschalten nur nach Rueckfrage (z. B. 12-V-Hauptschalter E-Block)
  bool pin_off = false;       // Schalter: Ausschalten am Panel nur mit Code (Ziffernblock, Wegfahr-Alarm)
  uint8_t ctl = 0;            // Bedienart fremder Geraete (SPC_*, MQTT): 0 = wie die Art
  std::string key, sat;
};

// Bedienart fremder Geraete (MQTT-Discovery, Tasmota, Zigbee2MQTT). Art des Punkts: Knopf, Rollo, Klima, Luefter,
// Schloss = Schalter (an = offen/heizt/laeuft/verriegelt); Zahl, Auswahl, Text = Messwert. Einstellen siehe PointCtl.
enum SatPointCtl : uint8_t {
  SPC_NONE = 0, SPC_BUTTON = 1, SPC_NUMBER = 2, SPC_SELECT = 3, SPC_TEXT = 4, SPC_COVER = 5, SPC_CLIMATE = 6,
  SPC_FAN = 7, SPC_LOCK = 8
};
// Einstellbares eines Punkts (panelsat_point_ctl) – nur im Panel
struct PointCtl {
  uint8_t ctl = SPC_NONE;
  bool settable = false;         // Zahl/Auswahl/Text: veraenderbar (sonst nur Anzeige)
  bool on = false;
  float value = NAN;             // Zahl bzw. Klima: Ist-Temperatur/-Feuchte
  float target = NAN;            // Klima: Sollwert
  float vmin = 0, vmax = 100, step = 1;   // Zahl bzw. Sollwert; Text: Laenge
  std::string unit;
  std::string text;              // Auswahl/Text: aktueller Inhalt; Klima/Luefter: Betriebsart
  std::vector<std::string> opts; // Auswahl; Klima: Betriebsarten; Luefter: Voreinstellungen
  int pos = -1;                  // Rollo-Position bzw. Luefter 0..100 %, -1 = keine
  int8_t moving = 0;             // Rollo: 1 oeffnet, -1 schliesst
  bool has_pos = false, has_stop = false, has_target = false, has_mode = false, has_power = false;
  std::string action;            // Klima: was es gerade tut (heating, idle …)
};
// Befehle an einen Punkt (panelsat_point_set): 'o' auf, 'c' zu, 's' stopp, 'p' Position/Prozent, 't' Sollwert,
// 'm' Betriebsart/Voreinstellung, 'v' Zahl/Auswahl/Text, 'k' Knopf druecken

std::string sat_point_id(SatPointKind k, uint8_t idx);
bool sat_point_parse(const std::string &id, SatPointKind &k, uint8_t &idx);
const char *sat_kind_name(SatPointKind k);         // "tank", "temp", ...
const char *sat_class_name(uint8_t cls);           // "temperature", "humidity", ...
uint8_t sat_class_of(const char *name);
const char *sat_class_unit(uint8_t cls);           // Standard-Einheit der Klasse
bool sat_point_is_switch(SatPointKind k);
size_t sat_adv_encode(uint8_t *out, size_t cap, const SatPoint &p);
void sat_to_json(JsonObject o, const SatPoint &p);
void sat_from_json(JsonObjectConst o, SatPoint &p);

// Schaltbefehl Panel -> Satellit (Bluetooth-Werbepaket oder UDP), verschluesselt mit dem gemeinsamen Passwort.
// [0..1] 0xFF 0xFF [2] 'C' [3] Version [4..5] Zaehler | verschluesselt: [6] Befehl (1 = schalten) [7] Art [8] Nummer
// [9] Wert (0 aus, 1 an, 2 umschalten) [10..13] Nonce des Satelliten [14..15] CRC-16
// Nonce der Verschluesselung = Bluetooth-MAC des Ziel-Satelliten + Zaehler, nur der richtige Satellit kann es lesen.
// Die Nonce des Satelliten wechselt nach jedem angenommenen Befehl – ein mitgeschnittenes Paket wirkt nicht noch einmal.
size_t sat_cmd_seal(uint8_t *out, size_t cap, const uint8_t key[16], const std::string &target_ble_mac, uint16_t counter,
                    SatPointKind kind, uint8_t idx, uint8_t val, uint32_t nonce);
bool sat_cmd_open(const uint8_t *in, size_t len, const uint8_t key[16], const std::string &own_ble_mac, SatPointKind &kind,
                  uint8_t &idx, uint8_t &val, uint32_t &nonce);

// Schaltwert "val" in Befehlen: 0 aus, 1 an, 2 umschalten, 10..110 = Helligkeit 0..100 % (nur Dimmer; 0 % = aus)
#define SAT_VAL_BRI0 10

// ---------------------------------------------------------------- Farblicht
// Ein Schalter kann mehrere PWM-Kanaele treiben: Warm/Kaltweiss (2), RGB (3) oder RGBW (4). An/Aus und Helligkeit
// gehen wie beim Dimmer, dazu Farbe (Farbton/Saettigung) bzw. Farbtemperatur:
//   JSON (MQTT "cmd", RS485):  {"switch":"switch1","hs":[30,80]}  bzw.  {"switch":"switch1","ct":250}  (schaltet ein)
//   MQTT einzeln:              .../switch/<punkt>/hs/set "30,80"  .../ct/set "250"  .../bri/set "40"
//   Zustand (JSON):            "lt":3,"hue":30,"sat":80  bzw.  "lt":2,"ct":250
//   UDP/Bluetooth:             Befehl 2 (sat_cmd_seal_light), 20 Byte
//   Bluetooth-Werbepaket:      Bit 4 gesetzt -> Wertebytes [0] Helligkeit (0xFF = keine) [1] lt
//                              [2..3] Mired (lt 2) bzw. Farbton 9 Bit | Saettigung 7 Bit << 9 (lt 3/4)
enum SatLightType : uint8_t { SAT_LT_NONE = 0, SAT_LT_DIM = 1, SAT_LT_CCT = 2, SAT_LT_RGB = 3, SAT_LT_RGBW = 4 };
#define SAT_CT_MIN 153   // 6500 K (kaltweiss)
#define SAT_CT_MAX 370   // 2700 K (warmweiss)
// Farbbefehl Panel -> Satellit: wie sat_cmd_seal, aber 20 Byte:
// [6] 2 [7] Art [8] Nummer [9] Modus (0 Farbe, 1 Farbtemperatur) [10..13] Nonce [14..15] Farbton bzw. Mired
// [16] Saettigung [17] 0 [18..19] CRC-16 ueber [6..17]
size_t sat_cmd_seal_light(uint8_t *out, size_t cap, const uint8_t key[16], const std::string &target_ble_mac, uint16_t counter,
                          SatPointKind kind, uint8_t idx, int hue, int sat, int ct, uint32_t nonce);
// liefert hue/sat (ct = -1) oder ct (hue = sat = -1)
bool sat_cmd_open_light(const uint8_t *in, size_t len, const uint8_t key[16], const std::string &own_ble_mac, SatPointKind &kind,
                        uint8_t &idx, int &hue, int &sat, int &ct, uint32_t &nonce);
#define SAT_CMD_LEN 16
#define SAT_CMD_LIGHT_LEN 20

// ---------------------------------------------------------------- RS485 (Kabel, Modus "Satelliten")
// Das Panel ist Master. Jede Nachricht ist eine Textzeile "{JSON}*XXXX\n", XXXX = CRC-16/Modbus ueber das JSON
// (4 Hex-Zeichen). 115200 Baud 8N1. Angesprochen wird ein Satellit ueber seine Kennung, Busadressen gibt es nicht.
//   Panel:    {"who":1}                          Rundruf: wer wurde 30 s lang nicht aufgerufen? (neue Satelliten)
//             {"to":<id>,"poll":1[,"all":1]}     Werte abholen (all = alles, sonst nur Geaendertes)
//             {"to":<id>,"cmd":{..}}             Befehl wie MQTT "cmd": {"switch":"switch1","on":true} / {"bri":40}
//   Satellit: {"sat":<id>,"type":"info","d":{..}}                       auf "who" (nach 0–80 ms Zufallswartezeit)
//             {"sat":<id>,"name":..,"type":..,"mac":..,"d":{..}} ...    wie die UDP-Pakete, je Geraet/Punkt eine Zeile
//             {"sat":<id>,"end":1}                                      Ende der Antwort auf "poll"/"cmd"
// Zeilen mit "sat" stammen von Satelliten, Zeilen ohne vom Panel – so stoert auch ein Echo des Wandlers nicht.
// Firmware-Update ueber das Kabel (Beta) – nur der Satellit mit der Kennung "to" reagiert:
//   Panel:    {"to":<id>,"fw":{"op":"begin","size":<Byte>,"md5":<32 Hex>}}
//             {"to":<id>,"fw":{"op":"data","off":<Byte>,"d":<Base64, max. 768 Byte>}}   je Block, wartet auf Quittung
//             {"to":<id>,"fw":{"op":"end"}}  |  {"to":<id>,"fw":{"op":"abort"}}
//   Satellit: {"sat":<id>,"fw":{"ok":bool,"off":<geschrieben>[,"err":<Text>]}}
//             "off" ungleich dem Erwarteten (Quittung verloren) -> ok mit dem eigenen Stand, das Panel macht dort weiter.
//             Erster Block: Abbild fuer den eigenen Chip? "end": MD5 und Abbild pruefen, dann Neustart in die neue Firmware.
//   "begin" traegt "tag" (Firmware-Kennung aus dem Abbild, SOC_FW_TAG): passt sie nicht zum Satelliten -> Abbruch.
//   Laeuft der Satellit mit Kabel-Updater (partitions_cab.csv), antwortet er auf "begin" mit {"ok":true,"reboot":1}
//   und startet in den Updater (src/updcable/); das Panel wiederholt "begin", bis der Updater antwortet.
// Baudrate: {"baud":<neu>} (ohne "to") – alle wechseln sofort. Satelliten, die 20 s lang keine gueltige Zeile hoeren,
//   suchen die Rate selbst (SAT_RS485_BAUDS der Reihe nach). Das Panel testet hoehere Raten und faellt bei Fehlern zurueck.
#define SAT_RS485_BAUD 115200
#define SAT_RS485_BAUDS {921600, 460800, 230400, 115200}   // Suchreihenfolge der Satelliten (115200 = Rueckfall)
#define SAT_RS485_HUNT_MS 20000   // so lange keine gueltige Zeile: Satellit sucht die Baudrate
// Firmware-Kennung: steht als Text im Abbild ("SOC-FW-TAG:" + Art + ":" + Chip, z. B. "SOC-FW-TAG:sat:esp32c3").
// Das Panel liest sie aus der Datei, Satellit bzw. Updater vergleichen mit der eigenen.
#define SOC_FW_TAG_PREFIX "SOC-FW-TAG:"
#define SAT_RS485_LINE_MAX 1200   // seit 0.2.27 (Akkus mit Zellen, Heizungen); vorher 700
#define SAT_RS485_WHO_QUIET_MS 30000   // so lange nicht aufgerufen: der Satellit antwortet auf "who"
#define SAT_RS485_WHO_SLOT_MS 80       // Zufallswartezeit vor der Antwort auf "who"
uint16_t sat_crc16_modbus(const uint8_t *d, size_t n);
std::string sat_line_seal(const std::string &json);   // haengt "*XXXX\n" an
bool sat_line_open(char *line, size_t &len);          // prueft "*XXXX", schneidet es ab (len = Laenge des JSON)

void sat_to_json(JsonObject o, const TrumaInfo &t);
void sat_to_json(JsonObject o, const MopekaInfo &m);
void sat_to_json(JsonObject o, const VictronInfo &v);
void sat_to_json(JsonObject o, const BmsInfo &b);         // nur gesetzte Werte (kurz genug fuer eine RS485-Zeile)
void sat_to_json(JsonObject o, const TrumaHeatInfo &h);   // mit den Namen der Heizstufen ("modes")

// mac und key setzt der Aufrufer
void sat_from_json(JsonObjectConst o, TrumaInfo &t);
void sat_from_json(JsonObjectConst o, MopekaInfo &m);
void sat_from_json(JsonObjectConst o, VictronInfo &v);
void sat_from_json(JsonObjectConst o, BmsInfo &b);
void sat_from_json(JsonObjectConst o, TrumaHeatInfo &h);   // mode_names zeigen auf dauerhaft gemerkte Texte

// ---------------------------------------------------------------- Geraete-Befehle (Panel -> Satellit)
// Damit am Satelliten alles so bedienbar bleibt wie am Panel, gibt es EINEN Befehl fuer alle Geraete-Module:
//   {"dev":"bms","id":<mac>,"op":"out","ac":true|false,"on":true|false}      Power Station: AC-/DC-Ausgang
//   {"dev":"bms","id":<mac>,"op":"heater","w":<what>,"v":<wert>}             Dieselheizung (bms_heater_cmd)
//   {"dev":"bms","id":<mac>,"op":"fridge","w":<what>,"v":<wert>}             Kuehlbox (bms_fridge_cmd)
//   {"dev":"heat","id":<art>,"op":"heat","on":true,"t":21.5,"m":<modus>}     Heizung ein/aus, Soll, Modus
//   {"dev":"heat","id":<art>,"op":"water","v":<TrumaWater>}                  Boiler
//   {"dev":"heat","id":<art>,"op":"vent","v":<stufe>}                        Lueften (0 = aus)
//   {"dev":"heat","id":<art>,"op":"energy","e":<TrumaEnergy>,"p":<watt>}     Energieart / Elektrostufe
//   {"dev":"sens","id":"analog<n>","op":"bottle","cap":11,"tare":-1,"full":true}  Gasflaschen-Waage (HX711):
//        Flaschengroesse; full = neue volle Flasche (Leergewicht messen), sonst tare (kg, -1 = behalten)
//   {"dev":"bms","id":<mac>,"op":"aqua","how":"fill"|"add"|"setl"|"size"|"low","v":<liter>}  AquaMeter
//   {"dev":"sens","id":"tank<n>"|"analog<n>","op":"water","how":<wie>,"l":<wert>}  Durchflusszaehler/Wassertank:
//        fill = Tank voll, add = l nachgefuellt, setl = Inhalt l, size = Tankgroesse l (0 = aus), reset = Verbrauch
//        auf 0, ppl = Impulse je Liter
// Wege: MQTT <base>/<id>/cmd, RS485 {"to":..,"cmd":{..}} (mit Quittung), UDP verschluesselt (sat_cmd_seal_json, mit der
// Befehls-Nonce des Satelliten aus "info" bzw. den Schaltern – ein mitgeschnittenes Paket wirkt nicht noch einmal).
// Neue Geraete-Module bekommen nur ein neues "dev" bzw. "op" – Paketformat und Wege bleiben gleich.
// UDP-Paket: [0..1] 0xFF 0xFF [2] 'C' [3] Version [4..5] Zaehler | verschluesselt: [6] 3 [7..10] Nonce [11..] JSON
//            letzte 2 Byte CRC-16 ueber [6..]. Laenge nie 16 oder 20 (die festen Schaltbefehle).
#define SAT_CMD_JSON_MAX 240
size_t sat_cmd_seal_json(uint8_t *out, size_t cap, const uint8_t key[16], const std::string &target_ble_mac, uint16_t counter,
                         const std::string &json, uint32_t nonce);
bool sat_cmd_open_json(const uint8_t *in, size_t len, const uint8_t key[16], const std::string &own_ble_mac, std::string &json,
                       uint32_t &nonce);

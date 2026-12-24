// Akkus mit BMS per Bluetooth – siehe bms.h
#include "bms.h"
#if BMS_AUTOTERM_ON
#include "autoterm_proto.h"
#endif
// Abgeschaltete Akku-Typen (BMS_*_ON = 0) lassen ihre Hilfsfunktionen ungenutzt zurueck – das ist gewollt
#pragma GCC diagnostic ignored "-Wunused-function"

// Name fuer die Liste "andere Geraete": nur druckbare Zeichen und gueltiges UTF-8 (Truma-Sensoren senden z. B. ein
// Steuerbyte vor dem Namen und Nullen dahinter)
static std::string seen_name(const std::string &in) {
  std::string out;
  for (size_t i = 0; i < in.size(); i++) {
    uint8_t c = (uint8_t)in[i];
    if (c >= 0x20 && c < 0x7F) out += (char)c;
    else if (c >= 0xC2 && c <= 0xDF && i + 1 < in.size() && ((uint8_t)in[i + 1] & 0xC0) == 0x80) {
      out += in.substr(i, 2);
      i++;
    }
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  return out;
}

const char *bms_model_text(BmsModel m) {
  switch (m) {
    case BMS_SUPERB: return "Super B";
    case BMS_PQ_HEX:
    case BMS_PQ_ASCII: return "Power Quarry / Shentec";   // CBT-BMS, App "Power Quarry" (auch Shentec-Akkus)
    case BMS_BULLTRON: return "Daly/Bulltron";
    case BMS_RENOGY: return "Renogy";
    case BMS_RENOGY_PRO: return "Renogy Pro";
    case BMS_RENOGY_BT: return "Renogy BT-1/BT-2";
    case BMS_RENOGY_SOLAR: return "Renogy Laderegler";
    case BMS_RENOGY_DCC: return "Renogy DC-DC-Lader";
    case BMS_RENOGY_INV: return "Renogy Wechselrichter";
    case BMS_RENOGY_SHUNT: return "Renogy Smart Shunt";
    case BMS_RENOGY_PS: return "Renogy Powerstation";
    case BMS_RENOGY_SHUNT500: return "Renogy Smart Shunt 500";
    case BMS_BLUETTI: return "Bluetti";
    case BMS_ALLPOWERS: return "Allpowers";
    case BMS_BRIGHTEMS: return "BrightEMS (Fossibot/AFERIY)";
    case BMS_ANKER: return "Anker SOLIX";
    case BMS_ANKER_C300: return "Anker SOLIX C300";
    case BMS_ANKER_G2: return "Anker SOLIX Gen 2";
    case BMS_ANKER_F3800: return "Anker SOLIX F3800";
    case BMS_ECOFLOW: return "EcoFlow Delta 2/River 2";
    case BMS_ECOFLOW_PB: return "EcoFlow River 3/Delta 3";
    case BMS_ECOWORTHY: return "Eco-Worthy";
    case BMS_ANT: return "ANT";
    case BMS_VATRER: return "Vatrer";
    case BMS_JBD: return "JBD";
    case BMS_JK: return "JK-BMS";
    case BMS_LITIME: return "LiTime";
    case BMS_SS_TANK: return "SuperSense Tankmodul";
    case BMS_RUUVI: return "Ruuvi";
    case BMS_SWITCHBOT: return "SwitchBot Meter";
    case BMS_SIMARINE: return "Simarine STRx";
    case BMS_BTHOME: return "BTHome";
    case BMS_HEATER: return "Dieselheizung";
    case BMS_FRIDGE: return "Kühlbox";
    case BMS_TRUMA_C44: return "Truma Cooler C44";
    case BMS_TRUMA_C69: return "Truma Cooler C69";
    case BMS_CFX: return "Dometic CFX";
    case BMS_ENGEL: return "Engel";
    case BMS_ICECO: return "Iceco";
    case BMS_BERGER: return "Berger (ASCII)";
    case BMS_BTBAT: return "PowerBoozt / Wattstunde Nova";
    case BMS_OFFGRIDTEC: return "Offgridtec / Topband";
    case BMS_SMARTBAT: return "SmartBat";
    case BMS_WATTCYCLE: return "WattCycle";
    case BMS_AQUAMETER: return "AquaMeter";
    case BMS_BUETTNER: return "Büttner / Dometic (Bluetooth)";
    case BMS_NBUS: return "Büttner / Dometic (N-BUS-Kabel)";
    case BMS_CTEK: return "CTEK Battery Sense";
    case BMS_INTACT: return "intAct Battery-Guard";
    case BMS_ECTIVE: return "ECTIVE / Olys / Antarion Solar";
    case BMS_TBS: return "Enerdrive / TBS Dashboard";
    case BMS_INDUS: return "Thetford iNDUS";
    case BMS_LIONTRON: return "Liontron EKOcast";
    case BMS_CANBAT: return "Akku am CAN-Bus";
    case BMS_RS485: return "Akku an RS485";
    default: return "Akku";
  }
}

BmsCat bms_cat_of(BmsModel m) {
  switch (bms_dev_of(m)) {
    case BMS_DEV_PSTATION: return BMS_CAT_PS;
    case BMS_DEV_TANK:
    case BMS_DEV_CLIMATE: return BMS_CAT_SENSOR;
    case BMS_DEV_HEATER: return BMS_CAT_HEAT;
    case BMS_DEV_FRIDGE: return BMS_CAT_FRIDGE;
    default: return BMS_CAT_BAT;
  }
}

BmsDev bms_dev_of(BmsModel m) {
  switch (m) {
    case BMS_RENOGY_BT:   // noch nicht erkannt: meist ein Laderegler
    case BMS_ECTIVE:      // ECTIVE/Olys/Antarion = MPPT-Solarladeregler
    case BMS_RENOGY_SOLAR: return BMS_DEV_SOLAR;
    case BMS_RENOGY_DCC: return BMS_DEV_DCDC;
    case BMS_RENOGY_INV: return BMS_DEV_INVERTER;
    case BMS_RENOGY_SHUNT:
    case BMS_RENOGY_SHUNT500: return BMS_DEV_SHUNT;
    case BMS_RENOGY_PS:
    case BMS_BLUETTI:
    case BMS_ALLPOWERS:
    case BMS_BRIGHTEMS:
    case BMS_ANKER:
    case BMS_ANKER_C300:
    case BMS_ANKER_G2:
    case BMS_ANKER_F3800:
    case BMS_ECOFLOW:
    case BMS_ECOFLOW_PB: return BMS_DEV_PSTATION;
    case BMS_SS_TANK:
    case BMS_INDUS:
    case BMS_SIMARINE: return BMS_DEV_TANK;
    case BMS_AQUAMETER: return BMS_DEV_TANK;
    case BMS_RUUVI:
    case BMS_SWITCHBOT:
    case BMS_BTHOME: return BMS_DEV_CLIMATE;
    case BMS_HEATER: return BMS_DEV_HEATER;
    case BMS_FRIDGE:
    case BMS_TRUMA_C44:
    case BMS_TRUMA_C69:
    case BMS_CFX:
    case BMS_ICECO:
    case BMS_ENGEL: return BMS_DEV_FRIDGE;
    default: return BMS_DEV_BATTERY;
  }
}

#if WITH_BMS
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <algorithm>
#include <atomic>
#include <ctype.h>
#include <deque>
#include "psram_alloc.h"
#include <map>
#include <stdarg.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "bms_btbat.h"
#include "victron.h"   // victron_state_text (Ladephase der Renogy-Geraete)
#include "can.h"       // CAN-Akku (Pylontech-Protokoll)
#include "rs485.h"     // Akku am RS485-Kabel
#include "nbus.h"      // Büttner / Dometic N-BUS (LIN-Kabel, passiv mitlesen)
#include "mbedtls/md5.h"   // CTEK Battery Sense: Freischalt-Hash
#include "bms_wire.h"
#include "dbglog.h"   // dbglog_on(): ausfuehrliches Protokoll nur bei eingeschaltetem Debug-Log
#include "i18n/i18n.h"   // tr(), UI_DECIMAL_COMMA
#if !PANEL_SATELLITE
#if BMS_AQUAMETER_ON
#include "pt_ext.h"   // AquaMeter-Werte als eigene Kacheln
#endif
#include "panelsat.h"   // Geraete an Satelliten: bms_list/bms_get mischen sie ein, Befehle gehen dorthin
#define BMS_REMOTE 1
#else
#define BMS_REMOTE 0
#endif

namespace {   // dateilokal: gleichnamige Typen anderer Dateien duerfen sich nicht vermischen

// ---------------------------------------------------------------- Super B (App "Be in Charge" 2.1.1)
const char *SB_SERVICE = "74b9c2d1-dc6d-42cf-a2e9-7398b8fc2e70";
const char *SB_STATUS = "6edadbe4-4f53-4a5a-96ed-02f93db93790";   // Notify: Statuspaket
const char *SB_RPC = "93618162-0634-49ad-8510-798a91645056";      // Textkonsole (nur zum Entsperren benutzt)
const char *SB_UNLOCK = "SuperB";
const char *SB_HINTS[] = {"epsilon", "super b", "superb"};
const size_t SB_CHUNK = 20;
// Super B "Epsilon V2" (neuere Akkus, Hersteller-ID 0x50BE): anderer Dienst; nach aiobmsble superb_v2_bms (Apache-2.0)
// Anfrage 21 54 00 -> 24-Byte-Rahmen per Notify (Typ = Byte 0, Big Endian):
// Typ 0: [1] SoC, [18] Zyklen, [19] SoH, [20..23] Restzeit s (FFFFFFFF = keine); Typ 2: [6..9] mA (mit Vorzeichen), [10..11] mV
const char *SB2_SERVICE = "cf9ccdf7-eee9-43ce-87a5-82b54af5324e";
const char *SB2_RXTX = "cf9ccdfa-eee9-43ce-87a5-82b54af5324e";
const char *SB2_NOTIFY = "e0fef452-9d2b-4005-a1e3-69fe1102b436";     // bei aiobmsble als Kanal; am Akku ist es der Dienst
const char *SB2_NOTIFY_CH = "e0fef453-9d2b-4005-a1e3-69fe1102b436";  // Meldekanal darin (Datenrahmen, gesehen 2026-11-16)
const uint32_t SB2_POLL_MS = 10000;

// ---------------------------------------------------------------- Power Quarry (App "Power Quarry" 3.5.2, CBT-BMS)
// Schreiben 0xFFE5/0xFFE9 (ohne Antwort, 20-Byte-Stuecke, 30 ms Abstand), Empfang 0xFFE0/0xFFE4 (Notify).
// Kein Pairing. Nur Messwert-Abfragen, keine Parameter-Befehle.
const uint32_t AQ_FLOW_POLL_MS = 5000;   // AquaMeter, solange Wasser laeuft (Durchfluss > 0)
const uint32_t PQ_POLL_MS = 20000;   // Spannung/Strom; Ladezustand und Seltenes jede 3. Abfrage (1 min)
struct PqProduct {
  const char *code, *name;
  uint16_t ah;
  uint8_t cells;
};
const PqProduct PQ_PRODUCTS[] = {
    {"0A", "VB101", 172, 4}, {"0B", "VB201", 172, 4}, {"0C", "VB001", 172, 4}, {"0D", "VB002", 258, 4},
    {"0E", "VB007", 120, 4}, {"0F", "VB102", 258, 4}, {"09", "VB016", 200, 4}, {"08", "VB103", 240, 4},
    {"07", "VB104", 480, 4}, {"10", "VB029", 40, 4},  {"11", "VB030", 100, 4}, {"12", "VB031", 750, 4},
    {"16", "VB028", 300, 4}, {"18", "VB107", 135, 4}, {"19", "VB038", 50, 4},  {"1C", "VB042", 60, 4},
    {"1A", "VB043", 150, 4}, {"CBT001", "CBT001", 480, 4}, {"VB106", "VB106", 42, 4}, {"13", "VB032", 100, 8},
    {"A0", "VB032", 100, 8}, {"A1", "VB017", 135, 8}, {"A2", "VB033", 200, 8}, {"C0", "VB039", 50, 16},
    {"20", "VB046", 175, 4}, {"17", "VB024", 200, 4}, {"14", "VB037", 135, 4}, {"15", "VB035", 270, 4},
};

// ---------------------------------------------------------------- SuperSense (comworks), App 2.13.121 – BETA, ungetestet
// Tankmodul "SSBT…": Dienst a0eeb190…, Befehl 8d81b2f7… (Write), Fuellstaende 8215dd0f… (Read/Notify),
// Temperaturen 0bd4c5d4… (Read/Notify). Nach dem Verbinden 1 s warten, Init 0E 01 02 03 04 05 06 schreiben (mit
// Bestaetigung), dann 8 Byte = 4 Werte BCD (12 34 -> 1234, 9999 = kein Sensor). Fuellstand % = roh / 2475 * 100,
// Temperatur °C = roh * 5 / 1023 * 100 - 50. Kein Pairing. Hier: kurz verbinden, beide Werte lesen, trennen.
const char *SS_SERVICE = "a0eeb190-6b2a-45fb-966e-d8e49323691f";
const char *SS_CMD = "8d81b2f7-e56f-44bf-94ee-94083f5ea6d7";
const char *SS_DATA = "8215dd0f-cc20-4d2a-8b64-73907ec4bd16";
const char *SS_TEMP = "0bd4c5d4-62e3-4946-82ea-d7643834d368";
const uint8_t SS_INIT[7] = {0x0E, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
// Thetford iNDUS (bms_indus.inc): Dienst, Schreiben (App -> iNDUS), Notify (iNDUS -> App); Abfrage jede Minute
const char *IN_SERVICE = "a6b80001-ac25-4f3c-aaf5-9121ab9c5d18";
const char *IN_WRITE = "a6b80002-ac25-4f3c-aaf5-9121ab9c5d18";
const char *IN_NOTIFY = "a6b80003-ac25-4f3c-aaf5-9121ab9c5d18";
const uint32_t INDUS_POLL_MS = 60000;
const int SS_FULL_RAW = 2475;

const uint32_t DISCOVERY_MS = 60000;
const uint32_t RETRY_MS = 20000;        // nach fehlgeschlagener Verbindung
const uint32_t RECONNECT_MS = 8000;     // nach Abbruch einer bestehenden Verbindung
const uint32_t STALE_MS = 90000;        // so lange ohne Statuspaket: Verbindung neu aufbauen

// Renogy-Geraete: Werte ausser Akku (NAN/-1 = unbekannt), siehe BmsInfo
struct Extra {
  float pv_v = NAN, pv_w = NAN, in_v = NAN, in_a = NAN, in_w = NAN, load_a = NAN, load_w = NAN;
  float ac_v = NAN, ac_a = NAN, ac_w = NAN, ac_hz = NAN, grid_v = NAN, starter_v = NAN;
  int yield_wh = -1, state = -1;
  // Power Stations
  float ps_ac_in = NAN, ps_dc_in = NAN, ps_ac_out = NAN, ps_dc_out = NAN, ps_in = NAN, ps_out = NAN;
  int8_t ac_on = -1, dc_on = -1, usb_on = -1;
  int remain = -1;
};

// Anker SOLIX: Sitzung der Dauerverbindung (bms_ps.inc)
struct AkSess {
  bool enc_outer = false, keyed = false, authorized = false, replied = false;
  uint8_t key[16] = {0}, iv[16] = {0};
  uint16_t mtu = 0;
  int auth = -1;
};
// EcoFlow: Sitzung der Dauerverbindung (bms_ps.inc)
struct EfSess {
  uint8_t enc = 7;
  bool keyed = false, authed = false;
  uint8_t key[16] = {0}, iv[16] = {0};
};
static bool is_ecoflow(BmsModel m) { return m == BMS_ECOFLOW || m == BMS_ECOFLOW_PB; }
static bool is_anker(BmsModel m) {
  return m == BMS_ANKER || m == BMS_ANKER_C300 || m == BMS_ANKER_G2 || m == BMS_ANKER_F3800;
}

struct Bat {
  std::string mac, name;
  uint8_t type = 0;
  BmsModel model = BMS_SUPERB;
  NimBLEClient *client = nullptr;
  volatile bool connected = false;
  uint32_t next_try = 0, last_ms = 0, conn_ms = 0;
  bool has = false;
  int soc = -1, soh = -1;
  float volt = NAN, amp = NAN;
  int32_t ttg = -1;
  uint8_t flags = 0;
  std::string model_text, serial, firmware, status = "Warte …";
  bool remove = false;
  bool foreign = false;   // gehoert einem anderen Modul (Rotarex-Gassensor): nie verbinden, siehe bms_note_foreign
  // Power Quarry
  int cap_ah = 0;
  uint8_t cells = 4;
  NimBLERemoteCharacteristic *wr = nullptr;
  uint32_t next_poll = 0;
  float temp = NAN;
  int cycles = -1;
  std::vector<uint16_t> cell_mv;
  float hum = NAN, press = NAN, pm25 = NAN;   // Klima-Sensor (Ruuvi)
  float acc[3] = {NAN, NAN, NAN};             // Ruuvi Format 5: Beschleunigung in g (Wasserwaage)
  int co2 = -1;
  // Simarine STRx: letzte Metadaten (Scan-Antwort) und Schutz gegen wiederholte Pakete
  bool sm_meta = false, sm_secure = false, sm_seen = false;
  uint8_t sm_prod = 0, sm_mode = 0, sm_kind = 0xFF, sm_cfg = 0xFF;
  uint16_t sm_serial = 0, sm_boot = 0, sm_cap = 0xFFFF, sm_permille = 0xFFFF;
  uint32_t sm_meta_ms = 0;
  uint64_t sm_last = 0;
  std::string sm_err;   // Grund, warum es keinen Wert gibt (Status)
  // BTHome: Zustaende, letzte Paket-ID (Wiederholungen), letzter Zaehler (verschluesselt)
  std::string bt_note;
  int bt_pid = -1;
  uint32_t bt_cnt = 0;
  // Dieselheizung: Variante (0 unbekannt, 1 Vevor AA55/AA66, 2 ABBA, 3 Booyood V2.1 "FE AA"), Werte, gewuenschte
  // Aenderungen (-1 = keine). V2.1: Protokollversion und Geraetetyp aus der AA-77-Antwort
  uint8_t hv = 0, hv_ver = 0;
  uint16_t hv_dt = 0;
  int ht_on = -1, ht_step = -1, ht_mode = -1, ht_level = -1, ht_set = -1, ht_err = 0, ht_co = -1;
  float ht_case = NAN;
  int8_t want_pwr = -1;
  int want_lvl = -1, want_tmp = -1;
  // Kuehlbox: letzter Statusblock (fuer Set-Befehle), gewuenschte Aenderungen (-128 = keine)
  std::string fr_blk;
  // Dometic CFX (DDM1 = CFX3, DDM2 = CFX5): Dauerverbindung, Werte aus Meldungen (cfx_rx)
  uint8_t cf_proto = 0, cf_st = 0, cf_acks = 0, cf_sub = 0, cf_zones = 0;
  int8_t cf_on = -1;
  float cf_cur[2] = {NAN, NAN}, cf_set[2] = {NAN, NAN}, cf_min[2] = {NAN, NAN}, cf_max[2] = {NAN, NAN};
  uint32_t cf_t0 = 0, cf_resub = 0, cf_rx_ms = 0;
  // Iceco: Werte aus den ASCII-Zeilen (iceco_line); Soll/Ist °C (-128 = keiner), ic_unit 1 °C / 2 °F
  int8_t ic_on = -1, ic_eco = -1, ic_lock = -1, ic_unit = 1, ic_zones = 0;
  int ic_set[2] = {-128, -128}, ic_cur[2] = {-128, -128};
  uint32_t ic_ms = 0;
  int fr_want_set[2] = {-128, -128};
  bool fr_bound = false;   // Bind einmal bestaetigt (beim ersten Mal Settings-Taste an der Box)
  uint32_t alarms = 0;
  bool chg_on = true, dis_on = true;
  std::string rx;   // Empfangspuffer (Notify)
  bool wr_resp = false;   // mit Bestaetigung schreiben (falls ohne nichts ankommt)
  int mos_raw = -1;       // Power Quarry: Rohwert MOS-Status (0x0A, Byte 2) – Bedeutung noch ungeklaert
  int lt_fet = -1, lt_lock = -1;   // Liontron: FET-Bits (0 Laden, 1 Entladen) und Schutzfeld roh, fuer Aenderungen
  // CAN-Akku: Grenzen (0x351), welche Nachrichten schon da waren (Bit 0 0x355, 1 0x356, 2 0x359, 3 0x35A, 4 0x35C)
  float lim_cv = NAN, lim_cc = NAN, lim_dv = NAN, lim_dc = NAN;
  uint8_t cb_seen = 0;
  uint32_t cb_a359 = 0, cb_a35a = 0;
  uint32_t polls = 0;     // Zaehler: nur jede 3. Abfrage (1 min) auch Ladezustand/Temperatur/Kapazitaet/Alarme
  int rssi = 0;           // Signal zuletzt (fuers Protokoll bei Trennung)
  uint8_t silent = 0;     // Abfragen hintereinander ganz ohne Empfang
  std::string pin;        // Kopplungs-PIN (Super B Epsilon V2: steht auf dem Akku bzw. in der Anleitung)
  bool pin_need = false;  // Akku hat beim Koppeln eine PIN verlangt
  bool auth_fail = false; // Trennung mit "Authentication Failure" (0x205/0x206): alte Kopplung vor dem naechsten Versuch loeschen
  // JBD / CS-BATTERIES: Anmeldung in der App (nicht die Bluetooth-Kopplung). pin = Benutzerpasswort (6 Zeichen)
  int8_t cs_auth = -1;    // -1 noch unbekannt, 0 Akku braucht keine Anmeldung, 1 App-Key angenommen
  int8_t cs_rev = -1;     // MAC-Reihenfolge, mit der der App-Key angenommen wurde (1 = umgedreht)
  bool cs_pw_bad = false; // Passwort abgelehnt: nicht immer wieder senden, bis ein neues eingetragen ist
  bool pw_need = false;   // Akku verlangt ein Passwort (wie in der App)
  // Abgefragte Akkus (Power Quarry, Bulltron) nur kurz verbinden: verbinden, abfragen, trennen. Die Dauer-
  // verbindung riss beim Power Quarry immer nach ~13 s ab ("Grund 520", Funkverbindung verloren).
  bool polled() const {   // nach der Abfrage trennen (nicht: Dauerverbindungen)
    return model != BMS_SUPERB && model != BMS_UNKNOWN && model != BMS_CFX && model != BMS_ICECO && model != BMS_BUETTNER &&
           !adv_only() &&
           !is_anker(model) && !is_ecoflow(model);
  }
  bool adv_only() const {   // nur Werbepakete (Ruuvi, SwitchBot, Liontron …), nie verbinden
    return model == BMS_RUUVI || model == BMS_SWITCHBOT || model == BMS_SIMARINE || model == BMS_BTHOME ||
           model == BMS_LIONTRON || model == BMS_CANBAT || model == BMS_RS485 || model == BMS_NBUS;
  }
  bool wired() const { return model == BMS_CANBAT || model == BMS_RS485 || model == BMS_NBUS; }   // Kabel statt Funk: braucht keinen Bluetooth-Scan
  int8_t daly_x81 = -1;    // Daly: -1 noch unbekannt, 0 Protokoll D2, 1 Protokoll 0x81 (Antwort 0x51)
  int jk_sw = -1;          // JK: Firmware-Hauptversion (ab 11 Aufbau 32S)
  // WattCycle: Schreibart, auf die der Akku geantwortet hat (-1 noch unbekannt; Bit 0 Kopf 1E statt 7E, Bit 1 Pruefsumme
  // Low-Byte zuerst), neues Framing (FLAG 01 + INFO-Block; -1 unbekannt), Produktinfo schon gelesen
  int8_t wc_mode = -1, wc_new = -1;
  bool wc_info = false;
  // AquaMeter: Werte der letzten Statuszeile, Befehle fuer die naechste Verbindung, letzter Verlaufsabruf
  float aq_cur = NAN, aq_max = NAN, aq_low = NAN, aq_flow = NAN, aq_today = NAN, aq_yest = NAN;
  int8_t aq_cal = -1;
  uint32_t aq_hist_ms = 0;
  std::vector<std::string> aq_cmds;
  // Büttner / Dometic N-BUS (Telit Terminal I/O): Dauerverbindung, Zustandsautomat. Schreibkanaele 0003 (Kredite)
  // und 0009 (MTU) zusaetzlich zu b.wr (0001). Auswertung im Notify-Callback, Schreiben im Poll (BLE-Task).
  NimBLERemoteCharacteristic *bu_crd = nullptr, *bu_mtu = nullptr;
  uint8_t bu_st = 0;          // 0 MTU/Kredite, 1 AEN senden, 2 auf MST+AEN warten, 3 NET senden, 4 RDN senden, 5 laeuft
  uint8_t bu_auth = 0;        // vom Callback: 0 offen, 1 MST+AEN (ok), 2 MST+ANE (abgelehnt), 3 MST+WAI (warten)
  uint8_t bu_aen = 0;         // AEN-Versuche (nach 6 ohne Antwort trennen)
  uint16_t bu_mtuval = 0;     // vom Geraet gemeldete UART-MTU (000A), 0 = noch keine
  bool bu_mtu_echo = false;   // MTU muss noch auf 0009 zurueckgeschrieben werden
  bool bu_bye = false;        // Geraet hat mit "+++" getrennt
  int16_t bu_tx = 0;          // Kredite vom Geraet (wir duerfen so viele Pakete senden)
  int16_t bu_rxc = 0;         // Kredite, die wir dem Geraet gegeben haben (Rest); <=32 -> auf 255 auffuellen
  uint32_t bu_t0 = 0, bu_ka = 0;   // Zeitmarke der Phase, letzter Keepalive
  bool bu_t14 = false;        // Typ 14 (Live-Temperatur) gesehen -> den traegen Wert aus Typ 0C nicht mehr nehmen
  std::string eco_a1, eco_a2;   // Eco-Worthy: letzte Rahmen A1/A2 (je ein Notify)
  uint8_t rid = 0;              // Renogy: Modbus-Adresse, die geantwortet hat (0 = noch unbekannt)
  Extra ex;                     // Renogy-Geraete, Power Stations
  int8_t bl_enc = -1;           // Bluetti: -1 unbekannt, 0 Klartext, 1 verschluesselt (rid = Register-Generation 1/2)
  int8_t want_ac = -1, want_dc = -1, want_usb = -1;   // Power Station: Ausgang schalten (bei der naechsten Verbindung)
  std::string ap_frame;         // Allpowers: letzter Datensatz
  AkSess ak;                    // Anker: Sitzung (Dauerverbindung)
  int8_t ak_outer = -1;         // Anker: -1 unbekannt (offen probieren), 0 offen, 1 verschluesselt
  PsDeque<std::string> ak_q;     // Anker: empfangene Pakete
  std::string ak_frag;          // Anker: Bruchstuecke
  EfSess ef;                    // EcoFlow: Sitzung (Dauerverbindung)
  uint8_t ef_enc = 7;           // EcoFlow: Verschluesselungsart (aus den Werbedaten, gespeichert)
  std::string ef_rx;            // EcoFlow: Empfangspuffer
  Extra ef_ex;                  // EcoFlow: gesammelte Werte (Meldungen bringen nur Teile)
  float ef_soc = NAN, ef_temp = NAN, ef_volt = NAN;
  int ss_raw[BMS_TANKS] = {-1, -1, -1, -1};    // SuperSense: Rohwerte Fuellstand (-1 = kein Sensor)
  int ss_traw[BMS_TANKS] = {-1, -1, -1, -1};   // SuperSense: Rohwerte Temperatur
  IndusVals in;                                // Thetford iNDUS
};

class ClientCB : public NimBLEClientCallbacks {
  void onDisconnect(NimBLEClient *c, int reason) override;
  void onAuthenticationComplete(NimBLEConnInfo &ci) override;   // Kopplung: Ergebnis ins Protokoll
  void onPassKeyEntry(NimBLEConnInfo &ci) override;
  void onConfirmPasskey(NimBLEConnInfo &ci, uint32_t pin) override;
};

}  // namespace

static SemaphoreHandle_t s_mtx = nullptr;
static std::vector<Bat> s_bats;
static std::vector<BmsFound> s_found;
static std::vector<BmsSeen> s_seen;   // nicht zugeordnet (nur waehrend/nach der Suche)
static uint32_t s_disc_until = 0;
static std::atomic<uint32_t> s_ver{1};
static LazyPsDeque<std::string> s_log;
static ClientCB s_ccb;
static std::string s_rpc;               // Antwort der Textkonsole (Notify), nur waehrend des Entsperrens

namespace {
struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mtx); }
};
}  // namespace

static std::string lower(std::string s) {
  for (auto &c : s) c = tolower((unsigned char)c);
  return s;
}

static void logf(const char *fmt, ...) {
  char b[240];
  int n = snprintf(b, sizeof(b), "%6lus ", (unsigned long)(millis() / 1000));
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b + n, sizeof(b) - n, fmt, ap);
  va_end(ap);
  // Als Warnung ausgeben -> steht auch im Debug-Log (Akkus, Power Stations, Dieselheizung: Zeilen tragen den Namen
  // des Geraets, z. B. "Standheizung: Ein/Aus 1 angefordert"). Das Protokoll ist kurz und nur bei Ereignissen.
  log_w("BMS %s", b);
  Lock l;
  s_log.push_back(b);
  while (s_log.size() > 14) s_log.pop_front();
  s_ver++;
}

static Bat *find_mac(const std::string &mac) {
  for (auto &b : s_bats)
    if (b.mac == mac) return &b;
  return nullptr;
}

static void set_status(Bat &b, const char *s) {
  b.status = s;
  s_ver++;
}

// Lock halten. Falsch zugeordnetes fremdes Geraet stilllegen: kein Verbindungsaufbau mehr, Hinweis als Status.
static void mark_foreign(Bat &b) {
  b.foreign = true;
  b.status = "Das ist ein Rotarex-DIMES-Gassensor – hier entfernen und unter Gas einrichten";
  logf("%s: Rotarex-DIMES-Gassensor, wird hier nicht verbunden – entfernen und unter Gas einrichten", b.name.c_str());
  s_ver++;
}

// ---------------------------------------------------------------- Speichern
static void save() {
  Preferences p;
  p.begin("bms", false);
  p.clear();
  uint8_t n = 0;
  for (auto &b : s_bats) {
    if (b.remove) continue;
    char k[4];
    snprintf(k, sizeof(k), "m%u", n); p.putString(k, b.mac.c_str());
    snprintf(k, sizeof(k), "t%u", n); p.putUChar(k, b.type);
    snprintf(k, sizeof(k), "k%u", n); p.putUChar(k, b.model);
    snprintf(k, sizeof(k), "a%u", n); p.putString(k, b.name.c_str());
    snprintf(k, sizeof(k), "c%u", n); p.putUShort(k, b.cap_ah);
    snprintf(k, sizeof(k), "z%u", n); p.putUChar(k, b.cells);
    if (!b.pin.empty()) {
      snprintf(k, sizeof(k), "p%u", n); p.putString(k, b.pin.c_str());
    }
    if (!b.serial.empty()) {
      snprintf(k, sizeof(k), "s%u", n); p.putString(k, b.serial.c_str());
      snprintf(k, sizeof(k), "e%u", n); p.putUChar(k, b.ef_enc);
    }
    n++;
  }
  p.putUChar("n", n);
  p.end();
}

static void load() {
  Preferences p;
  if (!p.begin("bms", true)) return;
  uint8_t n = p.getUChar("n", 0);
  for (uint8_t i = 0; i < n && i < BMS_MAX; i++) {
    char k[4];
    Bat b;
    snprintf(k, sizeof(k), "m%u", i); b.mac = p.getString(k, "").c_str();
    snprintf(k, sizeof(k), "t%u", i); b.type = p.getUChar(k, 0);
    snprintf(k, sizeof(k), "k%u", i); b.model = (BmsModel)p.getUChar(k, BMS_SUPERB);
    snprintf(k, sizeof(k), "a%u", i); b.name = p.getString(k, "Akku").c_str();
    snprintf(k, sizeof(k), "c%u", i); b.cap_ah = p.getUShort(k, 0);
    snprintf(k, sizeof(k), "z%u", i); b.cells = p.getUChar(k, 4);
    snprintf(k, sizeof(k), "s%u", i); b.serial = p.getString(k, "").c_str();
    snprintf(k, sizeof(k), "e%u", i); b.ef_enc = p.getUChar(k, 7);
    snprintf(k, sizeof(k), "p%u", i); if (p.isKey(k)) b.pin = p.getString(k, "").c_str();
    if (!b.mac.empty()) s_bats.push_back(b);
  }
  p.end();
}

// ---------------------------------------------------------------- Super B: Statuspaket
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static float bef(const uint8_t *p) {
  uint32_t u = be32(p);
  float f;
  memcpy(&f, &u, 4);
  return f;
}

// [1] Flags, [2] SoC, [3] SoH, [4..7] Restzeit s, [8..11] Strom A, [12..15] Spannung V (Big Endian)
static void sb_status(const std::string &mac, const uint8_t *d, size_t n) {
  if (n < 16) return;
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return;
  b->flags = d[1];
  b->soc = d[2];
  b->soh = d[3];
  b->ttg = (int32_t)be32(d + 4);
  float a = bef(d + 8), v = bef(d + 12);
  b->amp = isfinite(a) ? a : NAN;
  b->volt = isfinite(v) ? v : NAN;
  if (!b->has) {
    char raw[3 * 16 + 1] = "";
    for (int i = 0; i < 16; i++) snprintf(raw + 3 * i, 4, "%02X ", d[i]);
    logf("%s: erstes Statuspaket %s", b->name.c_str(), raw);
  }
  b->has = true;
  b->last_ms = millis();
  b->status = "Verbunden";
  s_ver++;
}

// Epsilon V2: Rahmen Typ 0 (Ladezustand usw.) und Typ 2 (Strom/Spannung)
static int s_sb2_dbg = 0;   // erste Rahmen ins Protokoll (Fehlersuche)
static void sb2_rx(const std::string &mac, const uint8_t *d, size_t n) {
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return;
  if (!b->has && s_sb2_dbg < 6) {
    s_sb2_dbg++;
    char raw[3 * 24 + 1] = "";
    for (size_t i = 0; i < n && i < 24; i++) snprintf(raw + 3 * i, 4, "%02X ", d[i]);
    logf("%s: empfangen %u Byte: %s", b->name.c_str(), (unsigned)n, raw);
  }
  if (n != 24) return;
  if (d[0] == 0x00) {
    b->soc = d[1];
    b->cycles = d[18];
    b->soh = d[19];
    uint32_t rt = be32(d + 20);
    b->ttg = rt == 0xFFFFFFFFu ? -1 : (int32_t)rt;
  } else if (d[0] == 0x01 || d[0] == 0x02) {   // Akku des Nutzers schickt nur 01 und 02 (gleicher Aufbau)
    b->amp = (int32_t)be32(d + 6) / 1000.0f;
    b->volt = ((uint16_t)d[10] << 8 | d[11]) / 1000.0f;
    int16_t t = (int16_t)((uint16_t)d[14] << 8 | d[15]);   // 0x0963 = 24,03 °C (vermutlich 0,01 °C)
    if (t > -4000 && t < 9000) b->temp = t / 100.0f;
    // keine Statusbits bekannt: "in Ordnung", Laden/Entladen erlaubt, Richtung aus dem Strom
    b->flags = 0x01 | 0x10 | 0x20 | (b->amp > 0.1f ? 0x04 : b->amp < -0.1f ? 0x02 : 0);
  } else {
    return;
  }
  if (!b->has && !isnan(b->volt)) {
    logf("%s: erste Werte (Epsilon V2) %d %%, %.2f V, %.2f A", b->name.c_str(), b->soc, b->volt, b->amp);
    b->has = true;
  }
  if (b->has) {
    b->last_ms = millis();
    b->status = "Verbunden";
  }
  s_ver++;
}

// Ladezustand ueber den Standard-Dienst Batteriestand (0x180F/0x2A19) – die Epsilon V2 schickt keinen Rahmen 00
static void sb2_soc(const std::string &mac, const uint8_t *d, size_t n) {
  if (n < 1 || d[0] > 100) return;
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return;
  if (b->soc != d[0]) s_ver++;
  b->soc = d[0];
}

static bool sb2_connect(Bat &b, NimBLEClient *c) {
  // Erst alle Dienste einlesen (getServices(true) loescht vorher geholte Dienste/Kanaele - danach erst Zeiger holen).
  // Der zweite Meldekanal kann in einem anderen Dienst liegen.
  const std::vector<NimBLERemoteService *> &all = c->getServices(true);
  NimBLERemoteService *svc = c->getService(NimBLEUUID(SB2_SERVICE));
  NimBLERemoteCharacteristic *rx = svc ? svc->getCharacteristic(NimBLEUUID(SB2_RXTX)) : nullptr;
  NimBLERemoteCharacteristic *nt = nullptr;
  if (NimBLERemoteService *ns = c->getService(NimBLEUUID(SB2_NOTIFY))) nt = ns->getCharacteristic(NimBLEUUID(SB2_NOTIFY_CH));
  if (!nt)
    for (auto *s : all)
      if ((nt = s->getCharacteristic(NimBLEUUID(SB2_NOTIFY)))) break;
  if (!rx) {
    logf("%s: Epsilon V2 ohne Datenkanal", b.name.c_str());
    return false;
  }
  auto props = [](NimBLERemoteCharacteristic *ch) -> std::string {
    if (!ch) return "fehlt";
    std::string p;
    if (ch->canRead()) p += "lesen ";
    if (ch->canWrite()) p += "schreiben ";
    if (ch->canWriteNoResponse()) p += "ohne-Antw ";
    if (ch->canNotify()) p += "notify ";
    if (ch->canIndicate()) p += "indicate";
    return p;
  };
  logf("%s: Epsilon V2 cf9ccdfa: %s / e0fef453: %s", b.name.c_str(), props(rx).c_str(), props(nt).c_str());

  s_sb2_dbg = 0;
  std::string mac = b.mac;
  auto cb = [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { sb2_rx(mac, d, n); };
  auto sub = [&](NimBLERemoteCharacteristic *ch) -> bool {
    if (!ch || !(ch->canNotify() || ch->canIndicate())) return false;
    return ch->subscribe(ch->canNotify(), cb, true);
  };
  bool a = sub(rx), n2 = sub(nt);
  if (!a && !n2 && c->isConnected()) {
    // Akku verlangt evtl. eine verschluesselte Verbindung (Kopplung "Just Works" wie mit der App)
    logf("%s: Abonnieren abgelehnt – koppele und versuche erneut", b.name.c_str());
    bool sec = c->secureConnection();
    logf("%s: Kopplung %s", b.name.c_str(), sec ? "ok" : "fehlgeschlagen");
    a = sub(rx);
    n2 = sub(nt);
  }
  if (!a && !n2) {
    logf("%s: Epsilon V2 nicht abonnierbar", b.name.c_str());
    return false;
  }
  logf("%s: abonniert cf9ccdfa %s, e0fef453 %s", b.name.c_str(), a ? "ja" : "nein", n2 ? "ja" : "nein");
  if (NimBLERemoteService *bs = c->getService(NimBLEUUID((uint16_t)0x180F)))
    if (NimBLERemoteCharacteristic *bl = bs->getCharacteristic(NimBLEUUID((uint16_t)0x2A19))) {
      if (bl->canRead()) {
        NimBLEAttValue v = bl->readValue();
        sb2_soc(mac, v.data(), v.length());
      }
      if (bl->canNotify())
        bl->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { sb2_soc(mac, d, n); }, true);
    }
  {
    Lock l;
    b.model_text = "Super B Epsilon V2";
  }
  b.wr = rx;
  b.wr_resp = !rx->canWriteNoResponse() && rx->canWrite();
  b.next_poll = millis() + 300;
  logf("%s: verbunden (Epsilon V2)", b.name.c_str());
  return true;
}

// Textkonsole: alles einsammeln (nur fuers Entsperren)
static void sb_rpc(const uint8_t *d, size_t n) {
  Lock l;
  if (s_rpc.size() < 256) s_rpc.append((const char *)d, n);
}

static bool sb_write(NimBLERemoteCharacteristic *c, const char *txt) {
  size_t len = strlen(txt);
  for (size_t off = 0; off < len; off += SB_CHUNK) {
    size_t k = len - off < SB_CHUNK ? len - off : SB_CHUNK;
    if (!c->writeValue((const uint8_t *)txt + off, k, false)) return false;   // ohne Antwort, wie die App
    delay(20);
  }
  return true;
}

// Ablauf wie die App: verbinden, Konsole mit "SuperB" entsperren, Geraete-Info lesen, Status abonnieren
static bool sb_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *svc = c->getService(NimBLEUUID(SB_SERVICE));
  if (!svc) {
    if (c->getService(NimBLEUUID(SB2_SERVICE))) return sb2_connect(b, c);
  }
  NimBLERemoteCharacteristic *st = svc ? svc->getCharacteristic(NimBLEUUID(SB_STATUS)) : nullptr;
  NimBLERemoteCharacteristic *rpc = svc ? svc->getCharacteristic(NimBLEUUID(SB_RPC)) : nullptr;
  if (!svc || !st || !rpc) {
    logf("%s: kein Super-B-Dienst gefunden", b.name.c_str());
    return false;
  }
  {
    Lock l;
    s_rpc.clear();
  }
  if (!rpc->subscribe(true, [](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { sb_rpc(d, n); }, true))
    logf("%s: Konsole nicht abonnierbar", b.name.c_str());
  bool unlocked = false;
  for (int attempt = 1; attempt <= 3 && !unlocked && c->isConnected(); attempt++) {
    delay(500);
    sb_write(rpc, "\n");   // Konsole zuruecksetzen
    delay(150);
    {
      Lock l;
      s_rpc.clear();
    }
    std::string line = std::string(SB_UNLOCK) + "\n";
    if (!sb_write(rpc, line.c_str())) {
      logf("%s: Entsperren nicht gesendet (Versuch %d)", b.name.c_str(), attempt);
      continue;
    }
    uint32_t t0 = millis();
    while (millis() - t0 < 2000) {
      {
        Lock l;
        if (s_rpc.find('\n') != std::string::npos) break;
      }
      delay(20);
    }
    Lock l;
    std::string ans = s_rpc.substr(0, s_rpc.find('\n'));
    while (!ans.empty() && (ans.back() == '\r' || ans.back() == '\n')) ans.pop_back();
    if (s_rpc.find('\n') != std::string::npos) {
      unlocked = true;
      logf("%s: entsperrt, Antwort \"%.40s\"", b.name.c_str(), ans.c_str());
    } else {
      logf("%s: keine Antwort beim Entsperren (Versuch %d)", b.name.c_str(), attempt);
    }
  }
  delay(500);
  rpc->unsubscribe();   // Konsole wird danach nicht mehr gebraucht
  // Geraete-Info (0x180A): Modell, Seriennummer, Firmware
  NimBLERemoteService *dis = c->getService(NimBLEUUID((uint16_t)0x180A));
  auto rd = [&](uint16_t u) -> std::string {
    NimBLERemoteCharacteristic *ch = dis ? dis->getCharacteristic(NimBLEUUID(u)) : nullptr;
    if (!ch || !ch->canRead()) return "";
    NimBLEAttValue v = ch->readValue();
    std::string s((const char *)v.data(), v.length());
    while (!s.empty() && (s.back() == 0 || s.back() == ' ')) s.pop_back();
    return s;
  };
  std::string model = rd(0x2A24), serial = rd(0x2A25), fw = rd(0x2A26);
  {
    Lock l;
    b.model_text = model.empty() ? std::string("Super B") : "Super B " + model;
    b.serial = serial;
    b.firmware = fw;
  }
  logf("%s: %s, Seriennr. %s, Firmware %s", b.name.c_str(), model.c_str(), serial.c_str(), fw.c_str());
  std::string mac = b.mac;
  if (!st->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { sb_status(mac, d, n); },
                     true)) {
    logf("%s: Statusmeldungen nicht abonnierbar", b.name.c_str());
    return false;
  }
  return true;
}

// ---------------------------------------------------------------- Power Quarry
static const PqProduct *pq_by_code(const std::string &code) {
  for (auto &p : PQ_PRODUCTS)
    if (code == p.code) return &p;
  return nullptr;
}
static const PqProduct *pq_by_prefix(const std::string &name) {
  for (auto &p : PQ_PRODUCTS)
    if (name.compare(0, strlen(p.code), p.code) == 0) return &p;
  for (auto &p : PQ_PRODUCTS)
    if (name.compare(0, strlen(p.name), p.name) == 0) return &p;
  return nullptr;
}
static std::string upper(std::string s) {
  for (auto &c : s) c = toupper((unsigned char)c);
  return s;
}

// Erkennung wie die App (FilterDev): Herstellerdaten "CBT^" (Version > 1, 2 = ASCII), sonst Name mit Produktcode
// (10 Zeichen) oder Name beginnt mit "VB"/"CBT" (binaer). model = BMS_UNKNOWN: kein Power-Quarry-Akku.
static BmsModel pq_detect(const std::string &raw_name, const std::string &mfr, const PqProduct **prod) {
  *prod = nullptr;
  if (raw_name.empty()) return BMS_UNKNOWN;
  std::string name = upper(raw_name);
  while (!name.empty() && name.back() == ' ') name.pop_back();
  if (mfr.size() >= 6 && mfr.compare(0, 4, "CBT^") == 0 && (uint8_t)mfr[4] > 1) {
    *prod = pq_by_prefix(name);
    return (uint8_t)mfr[4] == 2 ? BMS_PQ_ASCII : BMS_UNKNOWN;   // andere Versionen kennt auch die App nicht
  }
  if (name.size() == 10 && (*prod = pq_by_code(name.substr(0, 2))) != nullptr) return BMS_PQ_HEX;
  if (name.compare(0, 2, "VB") == 0 || name.compare(0, 3, "CBT") == 0) {
    *prod = pq_by_prefix(name);
    return BMS_PQ_HEX;
  }
  return BMS_UNKNOWN;
}

static void pq_rx(const std::string &mac, const uint8_t *d, size_t n) {
  Lock l;
  Bat *b = find_mac(mac);
  if (b && b->rx.size() < 600) b->rx.append((const char *)d, n);
}

static bool pq_write(NimBLERemoteCharacteristic *c, const uint8_t *p, size_t n, bool resp) {
  for (size_t off = 0; off < n; off += 20) {
    size_t k = n - off < 20 ? n - off : 20;
    if (!c->writeValue(p + off, k, resp)) return false;
    delay(30);
  }
  return true;
}

// Diagnose der letzten fehlgeschlagenen Abfrage (fuers Protokoll): gesendet, empfangen (Laenge + Hex/Text)
static std::string s_pq_diag;
static size_t s_pq_rxlen = 0;
static void pq_note(const uint8_t *req, size_t n, bool wrote, const std::string &rx) {
  char b[200];
  int k = snprintf(b, sizeof(b), "gesendet");
  for (size_t i = 0; i < n && i < 8; i++) k += snprintf(b + k, sizeof(b) - k, " %02X", req[i]);
  if (!wrote) {
    snprintf(b + k, sizeof(b) - k, " – Schreiben abgelehnt");
  } else if (rx.empty()) {
    snprintf(b + k, sizeof(b) - k, " – nichts empfangen");
  } else {
    k += snprintf(b + k, sizeof(b) - k, " – empfangen %u B:", (unsigned)rx.size());
    for (size_t i = 0; i < rx.size() && i < 24 && k < (int)sizeof(b) - 4; i++)
      k += snprintf(b + k, sizeof(b) - k, " %02X", (uint8_t)rx[i]);
  }
  s_pq_diag = b;
  s_pq_rxlen = rx.size();
}

// Binaer: AA 55 CMD LEN DATA SUM 0A 0D (Antwort: 0D 0A), SUM = (CMD + LEN + DATA) & 0xFF
static bool pq_hex_frame(const std::string &rx, uint8_t cmd, std::string &data) {
  const uint8_t *b = (const uint8_t *)rx.data();
  size_t n = rx.size();
  for (size_t i = 0; i + 4 <= n; i++) {
    if (b[i] != 0xAA || b[i + 1] != 0x55) continue;
    size_t total = (size_t)b[i + 3] + 7;
    if (i + total > n) return false;
    unsigned sum = 0;
    for (size_t k = 2; k < total - 3; k++) sum += b[i + k];
    // Ende laut App 0A 0D – der Akku (VB037, getestet 2026-11-13) schickt 0D 0A: beides zulassen
    bool tail = (b[i + total - 2] == 0x0A && b[i + total - 1] == 0x0D) || (b[i + total - 2] == 0x0D && b[i + total - 1] == 0x0A);
    if ((sum & 0xFF) == b[i + total - 3] && tail && b[i + 2] == cmd) {
      data.assign((const char *)b + i + 4, b[i + 3]);
      return true;
    }
  }
  return false;
}

// Berger-Akku (App "Berger", BETA): Antwort ":0154…~" als Text (Hex-Ziffern, ausgewertet in der Abfrage)
static bool berger_frame(const std::string &rx, std::string &out) {
  size_t a = rx.find(":0154");
  if (a == std::string::npos) return false;
  size_t e = rx.find('~', a);
  if (e == std::string::npos) return false;
  out = rx.substr(a, e - a + 1);
  return true;
}

#if BMS_OFFGRIDTEC_ON || BMS_SMARTBAT_ON
static int ogt_hex(char c) {   // ein Hex-Zeichen (gross oder klein), sonst -1
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}
#endif
#if BMS_OFFGRIDTEC_ON
// Offgridtec / Topband (BETA): Rahmen 121 Byte = 'm' (0x6D) · 108 Hex-Zeichen (54 Byte Nutzdaten) · 4 Hex-Zeichen
// Pruefsumme (Summe der 54 Bytes, 16 Bit, Big-Endian) · 7 Zeichen ungenutzt · 0x03. Liefert die 54 Nutzdaten-Bytes.
// Die App liest nur Grossbuchstaben; wir nehmen auch Kleinbuchstaben. Das Endzeichen pruefen wir nicht (die
// Pruefsumme reicht), damit ein abweichendes Ende den Rahmen nicht verwirft.
static bool ogt_frame(const std::string &rx, std::string &out) {
  for (size_t a = rx.find('m'); a != std::string::npos && a + 113 <= rx.size(); a = rx.find('m', a + 1)) {
    std::string p;
    unsigned sum = 0;
    bool good = true;
    for (size_t k = 0; k < 54 && good; k++) {
      int h = ogt_hex(rx[a + 1 + 2 * k]), l = ogt_hex(rx[a + 2 + 2 * k]);
      if (h < 0 || l < 0) good = false;
      else {
        p.push_back((char)(h << 4 | l));
        sum += (unsigned)(h << 4 | l);
      }
    }
    if (!good) continue;
    unsigned cs = 0;
    for (size_t k = 0; k < 4 && good; k++) {
      int x = ogt_hex(rx[a + 109 + k]);
      if (x < 0) good = false;
      else cs = cs << 4 | (unsigned)x;
    }
    if (!good || (sum & 0xFFFF) != cs) continue;
    out = p;
    return true;
  }
  return false;
}
#endif

#if BMS_SMARTBAT_ON
// SmartBat (BETA): Schluessel aus den letzten 6 Zeichen des Namens ("B04711"): Ziffern dezimal -> Hex (mind. 4 Stellen),
// je Hex-Ziffer Wert aus der Tabelle summieren, + 5 (Typ A) bzw. + 8 (sonst). Ohne "smartbat-a/-b" im Namen: 0.
static std::string sb_lower(std::string s) {
  for (auto &ch : s) ch = (char)tolower((unsigned char)ch);
  return s;
}
static uint8_t sb_key(std::string name) {
  while (!name.empty() && (name.back() == ' ' || name.back() == 0)) name.pop_back();
  std::string ln = sb_lower(name);
  if ((ln.find("smartbat-a") == std::string::npos && ln.find("smartbat-b") == std::string::npos) || name.size() < 6) return 0;
  static const uint8_t T[16] = {2, 5, 4, 3, 1, 4, 1, 6, 8, 3, 7, 2, 5, 8, 9, 3};
  std::string tail = name.substr(name.size() - 6);
  char hex[16];
  snprintf(hex, sizeof(hex), "%04lx", strtoul(tail.c_str() + 1, nullptr, 10));
  int sum = 0;
  for (const char *p = hex; *p; p++) sum += T[(isdigit((unsigned char)*p) ? *p - '0' : *p - 'a' + 10) & 0x0F];
  return (uint8_t)(sum + (toupper((unsigned char)tail[0]) == 'A' ? 5 : 8));
}
static uint8_t s_sb_key = 0, s_sb_n = 2;   // Schluessel und erwartete Datenbytes der laufenden Anfrage
// Antwort "+RD,<Reg><Daten-Hex>" (nach XOR) zum Register reg; "ERR" = Register unbekannt -> true mit leerem out
static bool sb_frame(const std::string &rx, uint8_t reg, std::string &out) {
  std::string s = rx;
  for (auto &ch : s) ch = (char)(ch ^ s_sb_key);
  if (s.find("ERR") != std::string::npos || s.find("err") != std::string::npos) {
    out.clear();
    return true;
  }
  auto hx = [&](size_t i) -> int {
    int h = ogt_hex(s[i]), l = ogt_hex(s[i + 1]);
    return h < 0 || l < 0 ? -1 : h << 4 | l;
  };
  for (size_t a = s.find("+RD,"); a != std::string::npos; a = s.find("+RD,", a + 1)) {
    if (a + 6 + 2 * (size_t)s_sb_n > s.size()) return false;   // noch nicht alles da
    if (hx(a + 4) != reg) continue;
    std::string d;
    for (size_t k = 0; k < s_sb_n; k++) {
      int v = hx(a + 6 + 2 * k);
      if (v < 0) break;
      d.push_back((char)v);
    }
    if (d.empty()) continue;
    out = d;
    return true;
  }
  return false;
}
#endif

#if BMS_WATTCYCLE_ON
// WattCycle-App: zeigt nur Namen "WT…", "XDZN…" (dazu "DH…", "60…", "JDY…" fuer ihre JBD-/JK-/JDY-Akkus). Herstellerdaten:
// 14 Byte = MAC(6) · Kennung Big-Endian (57 54 = WattCycle, 20 00 = JBD) · Version · Verschluesselung · Geraeteart · SoC …;
// oder Kennung 0x5754 vorn ("54 57") mit Hinweis-Byte 1 WATT, 2 JBD, 3 JK, 4 PACE. un = Name in Grossbuchstaben.
// Liefert BMS_WATTCYCLE, BMS_JBD, BMS_JK oder BMS_UNKNOWN.
static BmsModel wc_detect(const std::string &un, const std::string &md, bool ff00) {
  bool wt = un.rfind("WT", 0) == 0 && un.rfind("WT-", 0) != 0;   // "WT-…" = Alpicool-Kuehlbox
  bool xdzn = un.rfind("XDZN", 0) == 0;
  const uint8_t *m = (const uint8_t *)md.data();
  if (md.size() == 14 && m[6] == 0x57 && m[7] == 0x54) return BMS_WATTCYCLE;
  if (md.size() == 14 && m[6] == 0x20 && m[7] == 0x00 && (wt || un.rfind("DH", 0) == 0)) return BMS_JBD;
  if (md.size() >= 4 && m[0] == 0x54 && m[1] == 0x57) {
    uint8_t h = (m[2] ? m[2] : m[3]) & 0x0F;
    if (h == 1) return BMS_WATTCYCLE;
    if (h == 2) return BMS_JBD;
    if (h == 3) return BMS_JK;
    if (h == 4) return BMS_UNKNOWN;   // PACE: nicht eingebaut
    return wt || xdzn ? BMS_WATTCYCLE : BMS_UNKNOWN;
  }
  if (xdzn) return BMS_WATTCYCLE;
  if (wt && !ff00) return BMS_WATTCYCLE;   // mit Dienst FF00 = JBD-BMS (erkennt die JBD-Pruefung weiter unten)
  return BMS_UNKNOWN;
}
#endif

// ASCII: "~" … "\r", Pruefsumme und Laenge pruefen, INFO als Bytes
static bool pq_ascii_frame(const std::string &rx, std::string &info) {
  size_t a = rx.find('~');
  if (a == std::string::npos) return false;
  size_t e = rx.find('\r', a);
  if (e == std::string::npos) return false;
  std::string s = rx.substr(a + 1, e - a - 1);
  if (s.size() < 16 || s.size() % 2) return false;
  unsigned sum = 0;
  for (size_t i = 0; i + 4 < s.size(); i++) sum += (unsigned char)s[i];
  std::string b;
  for (size_t i = 0; i < s.size(); i += 2) {
    int h = isxdigit((unsigned char)s[i]) ? (isdigit((unsigned char)s[i]) ? s[i] - '0' : (toupper(s[i]) - 'A' + 10)) : -1;
    int l = isxdigit((unsigned char)s[i + 1]) ? (isdigit((unsigned char)s[i + 1]) ? s[i + 1] - '0' : (toupper(s[i + 1]) - 'A' + 10)) : -1;
    if (h < 0 || l < 0) return false;
    b.push_back((char)(h << 4 | l));
  }
  unsigned cs = (uint8_t)b[b.size() - 2] << 8 | (uint8_t)b[b.size() - 1];
  if (((sum + cs) & 0xFFFF) != 0) return false;
  unsigned lenid = ((uint8_t)b[4] << 8 | (uint8_t)b[5]) & 0xFFF;
  if (lenid != s.size() - 16) return false;
  info = b.substr(6, b.size() - 8);
  return true;
}

// Modbus-RTU (Bulltron): D2 03 LEN DATEN CRClo CRChi, CRC-16/Modbus (0xFFFF, 0xA001)
static uint16_t mb_crc(const uint8_t *d, size_t n) {
  uint16_t c = 0xFFFF;
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xA001 : (c >> 1);
  }
  return c;
}
static uint8_t s_mb_addr = 0xD2;   // erwartete Antwortadresse (Daly D2: 0xD2, Daly 0x81: 0x51, Renogy: 0x30; 0 = jede)
static bool mb_frame(const std::string &rx, uint8_t len, std::string &data) {
  const uint8_t *b = (const uint8_t *)rx.data();
  size_t n = rx.size();
  for (size_t i = 0; i + 2 < n; i++) {
    if ((s_mb_addr && b[i] != s_mb_addr) || b[i + 1] != 0x03 || b[i + 2] != len) continue;
    size_t total = (size_t)len + 5;
    if (i + total > n) continue;
    uint16_t c = mb_crc(b + i, total - 2);
    if (b[i + total - 2] == (c & 0xFF) && b[i + total - 1] == (c >> 8)) {
      data.assign((const char *)b + i + 3, len);
      return true;
    }
  }
  return false;
}

// JBD: DD CMD STATUS LEN DATEN SUM(2, BE) 77, SUM = 0x10000 - Summe(STATUS..DATEN)
static bool jbd_frame(const std::string &rx, uint8_t cmd, std::string &data) {
  const uint8_t *b = (const uint8_t *)rx.data();
  size_t n = rx.size();
  for (size_t i = 0; i + 4 <= n; i++) {
    if (b[i] != 0xDD || b[i + 1] != cmd) continue;
    size_t len = b[i + 3], total = len + 7;
    if (i + total > n) return false;
    if (b[i + total - 1] != 0x77 || b[i + 2] != 0) continue;
    unsigned sum = 0;
    for (size_t k = 2; k < 4 + len; k++) sum += b[i + k];
    if (((0x10000 - sum) & 0xFFFF) != (unsigned)(b[i + 4 + len] << 8 | b[i + 5 + len])) continue;
    data.assign((const char *)b + i + 4, len);
    return true;
  }
  return false;
}

// JK02: 55 AA EB 90 TYP …, 300 Byte, Byte 299 = Summe der Bytes 0..298 (unteres Byte).
// TYP 2 = Zelldaten, 3 = Geraeteinfo (Firmware ab Byte 30)
static uint8_t s_jk_type = 0x02;
static bool jk_frame(const std::string &rx, std::string &data) {
  const uint8_t *b = (const uint8_t *)rx.data();
  size_t n = rx.size();
  for (size_t i = 0; i + 300 <= n; i++) {
    if (b[i] != 0x55 || b[i + 1] != 0xAA || b[i + 2] != 0xEB || b[i + 3] != 0x90 || b[i + 4] != s_jk_type) continue;
    uint8_t sum = 0;
    for (size_t k = 0; k < 299; k++) sum += b[i + k];
    if (sum != b[i + 299]) continue;
    data.assign((const char *)b + i, 300);
    return true;
  }
  return false;
}

// ANT: 7E A1 TYP ADR(2) LEN DATEN CRC(2, Modbus ueber TYP..DATEN, LE) AA 55; Antwort auf Status: TYP 0x11
static bool ant_frame(const std::string &rx, std::string &data) {
  const uint8_t *b = (const uint8_t *)rx.data();
  size_t n = rx.size();
  for (size_t i = 0; i + 10 <= n; i++) {
    if (b[i] != 0x7E || b[i + 1] != 0xA1 || b[i + 2] != 0x11) continue;
    size_t len = (size_t)b[i + 5] + 10;
    if (i + len > n) return false;
    if (b[i + len - 2] != 0xAA || b[i + len - 1] != 0x55) continue;
    uint16_t c = mb_crc(b + i + 1, len - 5);
    if (b[i + len - 4] != (c & 0xFF) || b[i + len - 3] != (c >> 8)) continue;
    data.assign((const char *)b + i, len);
    return true;
  }
  return false;
}

#if BMS_WATTCYCLE_ON
// WattCycle "WATT" (BETA): Antwort HEAD (7E/1E) VERSION ADDR FUNC REG(2) LEN(2) DATEN CRC(2) 0D, Laenge = LEN + 11, alles
// Big-Endian. CRC-16/Modbus ueber alles vor der Pruefsumme – die App haengt sie mit dem High-Byte zuerst an, ein am Akku
// getestetes ESPHome-Projekt mit dem Low-Byte zuerst: beides annehmen. FUNC 0x86 = Fehler -> true mit leerem out.
static uint16_t s_wc_reg = 140;   // erwartetes Register der laufenden Anfrage
static uint8_t s_wc_ver = 0;      // VERSION-Byte der letzten Antwort (Register 30: neues Framing ab 1)
static bool wc_frame(const std::string &rx, std::string &out) {
  const uint8_t *b = (const uint8_t *)rx.data();
  size_t n = rx.size();
  for (size_t i = 0; i + 8 <= n; i++) {
    if ((b[i] != 0x7E && b[i] != 0x1E) || (b[i + 3] != 0x03 && b[i + 3] != 0x86)) continue;
    if ((uint16_t)(b[i + 4] << 8 | b[i + 5]) != s_wc_reg) continue;
    size_t len = (size_t)b[i + 6] << 8 | b[i + 7], total = len + 11;
    if (len > 500) continue;
    if (i + total > n) return false;   // noch nicht alles da (Antwort kommt in mehreren Notify-Paketen)
    if (b[i + total - 1] != 0x0D) continue;
    uint16_t c = mb_crc(b + i, total - 3);
    uint8_t h = b[i + total - 3], l = b[i + total - 2];
    if (!((h == (c >> 8) && l == (c & 0xFF)) || (h == (c & 0xFF) && l == (c >> 8)))) continue;
    s_wc_ver = b[i + 1];
    if (b[i + 3] == 0x86) out.clear();
    else out.assign((const char *)b + i + 8, len);
    return true;
  }
  return false;
}
#endif

// Anfrage senden, auf passende Antwort warten (Puffer gehoert dem Akku, gefuellt per Notify).
// kind: 0 Power Quarry binaer (cmd = Befehl), 1 Power Quarry ASCII, 2 Modbus (cmd = erwartete Datenlaenge),
//       3 JBD (cmd), 4 JK (Zelldaten-Rahmen), 5 LiTime (Antwort ab cmd*2 Byte, dann kurz ruhig), 7 ANT,
//       8 Berger ASCII (":0154…~"), 9 SmartBat, 10 WattCycle (Register in s_wc_reg), 11 BT-Battery (bms_btbat.h)
static bool pq_ask(const std::string &mac, NimBLERemoteCharacteristic *wr, const uint8_t *req, size_t n, int kind,
                   uint8_t cmd, std::string &out, uint32_t timeout_ms) {
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    b->rx.clear();
  }
  bool resp = false;
  {
    Lock l;
    Bat *b = find_mac(mac);
    resp = b && b->wr_resp;
  }
  if (!pq_write(wr, req, n, resp)) {
    pq_note(req, n, false, "");
    return false;
  }
  uint32_t t0 = millis();
  while (millis() - t0 < timeout_ms) {
    delay(20);
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    bool got = false;
    switch (kind) {
      case 1: got = pq_ascii_frame(b->rx, out); break;
      case 2: got = mb_frame(b->rx, cmd, out); break;
      case 3: got = jbd_frame(b->rx, cmd, out); break;
      case 4: got = jk_frame(b->rx, out); break;
      case 7: got = ant_frame(b->rx, out); break;
      case 8: got = berger_frame(b->rx, out); break;
#if BMS_BTBAT_ON
      case 11: got = btbat_frame(b->rx, out); break;
#endif
#if BMS_SMARTBAT_ON
      case 9: got = sb_frame(b->rx, cmd, out); break;
#endif
#if BMS_WATTCYCLE_ON
      case 10: got = wc_frame(b->rx, out); break;
#endif
      case 5: {   // LiTime: kein Rahmen, feste Laenge – warten bis genug da ist und 150 ms nichts mehr kommt
        static size_t last_n = 0;
        static uint32_t last_ms = 0;
        if (b->rx.size() != last_n) {
          last_n = b->rx.size();
          last_ms = millis();
        } else if (last_n >= (size_t)cmd * 2 && millis() - last_ms > 150) {
          out = b->rx;
          last_n = 0;
          got = true;
        }
        break;
      }
      default: got = pq_hex_frame(b->rx, cmd, out);
    }
    if (got) return true;
  }
  Lock l;
  Bat *b = find_mac(mac);
  pq_note(req, n, true, b ? b->rx : std::string());
  return false;
}

#if BMS_JBD_ON
// CS-BATTERIES Smart Connect / neuere JBD-BMS: Anmeldung FF AA CMD 07 K0..K5 81 SUM.
// Ki = (MAC[i] ^ Zeichen[i]) + 0x81 (MAC in Schreibreihenfolge), SUM = Summe Byte 2..10 (unteres Byte).
// CMD 0x21 = App-Key "721747" (fest in der App), 0x18 = Benutzerpasswort (6 Zeichen, vom Besitzer gesetzt).
// Antwort FF AA CMD LEN STATUS …, Status 0 = angenommen. Nach Auswertung der App 2.3 – am Akku noch ungetestet.
static bool cs_mac(const std::string &mac, uint8_t m[6]) {
  unsigned v[6];
  if (sscanf(mac.c_str(), "%x:%x:%x:%x:%x:%x", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) != 6) return false;
  for (int i = 0; i < 6; i++) m[i] = (uint8_t)v[i];
  return true;
}
// -2 nicht gesendet, -1 keine Antwort, sonst Status aus der Antwort
static int cs_auth_send(const std::string &mac, NimBLERemoteCharacteristic *wr, uint8_t cmd, const std::string &pw, bool rev) {
  uint8_t m[6];
  if (pw.size() != 6 || !cs_mac(mac, m)) return -2;
  uint8_t p[12] = {0xFF, 0xAA, cmd, 0x07};
  for (int i = 0; i < 6; i++) p[4 + i] = (uint8_t)((m[rev ? 5 - i : i] ^ (uint8_t)pw[i]) + 0x81);
  p[10] = 0x81;
  uint8_t sum = 0;
  for (int i = 2; i < 11; i++) sum += p[i];
  p[11] = sum;
  bool resp = false;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return -2;
    b->rx.clear();
    resp = b->wr_resp;
  }
  if (!pq_write(wr, p, sizeof(p), resp)) return -2;
  uint32_t t0 = millis();
  while (millis() - t0 < 1500) {
    delay(20);
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return -2;
    const uint8_t *r = (const uint8_t *)b->rx.data();
    size_t n = b->rx.size();
    for (size_t i = 0; i + 5 <= n; i++)
      if (r[i] == 0xFF && r[i + 1] == 0xAA && r[i + 2] == cmd) return r[i + 4];
  }
  Lock l;
  Bat *b = find_mac(mac);
  if (b && !b->rx.empty()) {   // etwas anderes kam zurueck: fuers Protokoll (enthaelt kein Passwort)
    char t[80];
    int k = 0;
    for (size_t i = 0; i < b->rx.size() && i < 16; i++) k += snprintf(t + k, sizeof(t) - k, " %02X", (uint8_t)b->rx[i]);
    logf("%s: Antwort auf Anmeldung 0x%02X:%s", b->name.c_str(), cmd, t);
  }
  return -1;
}
static void cs_status(const std::string &mac, const char *st, bool need_pw) {
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return;
  b->status = st;
  if (need_pw) b->pw_need = true;
  s_ver++;
}
// Vor den Abfragen: false = nicht weiter abfragen (Status ist gesetzt)
static bool jbd_login(const std::string &mac, NimBLERemoteCharacteristic *wr) {
  int8_t mode, rev;
  std::string pw, name;
  bool pw_bad;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    mode = b->cs_auth;
    rev = b->cs_rev;
    pw = b->pin;
    pw_bad = b->cs_pw_bad;
    name = b->name;
  }
  if (mode == 0) return true;   // gewoehnlicher JBD ohne Anmeldung
  static const std::string APP_KEY = "721747";
  int st = cs_auth_send(mac, wr, 0x21, APP_KEY, rev == 1);
  if (st > 0 && rev < 0 && cs_auth_send(mac, wr, 0x21, APP_KEY, true) == 0) {
    st = 0;
    rev = 1;
  }
  if (st > 0) {
    logf("%s: App-Key abgelehnt (Status %d)", name.c_str(), st);
    cs_status(mac, "Anmeldung abgelehnt – dieser Akku wird noch nicht unterstuetzt", false);
    return false;
  }
  if (st == 0) {
    Lock l;
    Bat *b = find_mac(mac);
    if (b && b->cs_auth != 1) {
      logf("%s: App-Key angenommen%s", name.c_str(), rev == 1 ? " (MAC umgedreht)" : "");
      b->cs_auth = 1;
      b->cs_rev = rev == 1 ? 1 : 0;
    }
  }
  if (pw.empty()) return true;
  if (pw_bad) {
    cs_status(mac, "Passwort abgelehnt – bitte neu eintragen", true);
    return false;
  }
  if (pw.size() != 6) {
    cs_status(mac, "Das Passwort muss 6 Zeichen haben", true);
    return false;
  }
  int sp = cs_auth_send(mac, wr, 0x18, pw, rev == 1);
  if (sp > 0) {
    logf("%s: Passwort abgelehnt (Status %d)", name.c_str(), sp);
    {
      Lock l;
      if (Bat *b = find_mac(mac)) b->cs_pw_bad = true;
    }
    cs_status(mac, "Passwort abgelehnt – bitte neu eintragen", true);
    return false;
  }
  if (sp == 0) {
    Lock l;
    Bat *b = find_mac(mac);
    if (b && b->pw_need) {
      b->pw_need = false;
      logf("%s: Passwort angenommen", name.c_str());
    }
  }
  return true;
}
#endif

static bool pq_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *ws = c->getService(NimBLEUUID((uint16_t)0xFFE5));
  NimBLERemoteService *ns = c->getService(NimBLEUUID((uint16_t)0xFFE0));
  NimBLERemoteCharacteristic *wr = ws ? ws->getCharacteristic(NimBLEUUID((uint16_t)0xFFE9)) : nullptr;
  NimBLERemoteCharacteristic *nt = ns ? ns->getCharacteristic(NimBLEUUID((uint16_t)0xFFE4)) : nullptr;
  if (!wr || !nt) {
    logf("%s: Dienste FFE5/FFE9 bzw. FFE0/FFE4 fehlen", b.name.c_str());
    return false;
  }
  if (!b.has)
    logf("%s: FFE9 %s%s, FFE4 %s%s", b.name.c_str(), wr->canWriteNoResponse() ? "ohne-Antw " : "",
         wr->canWrite() ? "mit-Antw" : "", nt->canNotify() ? "notify " : "", nt->canIndicate() ? "indicate" : "");
  b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();
  std::string mac = b.mac;
  bool use_notify = nt->canNotify() || !nt->canIndicate();
  if (!nt->subscribe(use_notify, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true)) {
    logf("%s: Notify nicht abonnierbar", b.name.c_str());
    return false;
  }
  b.wr = wr;
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden, Protokoll %s", b.name.c_str(), b.model == BMS_PQ_ASCII ? "ASCII" : "binaer");
  return true;
}

// Bulltron: Dienst 0xFFF0, Antworten 0xFFF1 (Notify), Anfragen 0xFFF2 (die App schreibt mit Bestaetigung und
// abonniert auch dort Notify). Ohne Pairing.
// Gemeinsam fuer JBD/JK/LiTime: Dienst + Notify-/Schreib-Characteristic suchen, Notify abonnieren
static bool generic_connect(Bat &b, NimBLEClient *c, uint16_t svc_id, uint16_t rx_id, uint16_t tx_id, const char *what) {
  NimBLERemoteService *svc = c->getService(NimBLEUUID(svc_id));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID(rx_id)) : nullptr;
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID(tx_id)) : nullptr;
  if (!nt || !wr) return false;
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true)) {
    logf("%s: Notify nicht abonnierbar", b.name.c_str());
    return false;
  }
  b.wr = wr;
  b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (%s)", b.name.c_str(), what);
  return true;
}

static bool jbd_connect(Bat &b, NimBLEClient *c) {
  // Berger LFP (App "Berger LFP", Name "11608…"/"BER11608…"): Dienst FFF0, Notify FFF2, Schreiben FFF1 (BETA)
  std::string un = b.name;
  for (auto &ch : un) ch = toupper((unsigned char)ch);
  bool ber = un.rfind("11608", 0) == 0 || un.rfind("BER11608", 0) == 0;
  if (ber && generic_connect(b, c, 0xFFF0, 0xFFF2, 0xFFF1, "JBD, Berger FFF0")) return true;
  if (generic_connect(b, c, 0xFF00, 0xFF01, 0xFF02, "JBD")) return true;
  if (generic_connect(b, c, 0xFFF0, 0xFFF1, 0xFFF2, "JBD, Variante FFF0")) return true;   // z. B. DH04
  if (generic_connect(b, c, 0xFFE0, 0xFFE1, 0xFFE1, "JBD, Variante FFE0")) return true;   // CS-BATTERIES u. a.
  if (!ber && generic_connect(b, c, 0xFFF0, 0xFFF2, 0xFFF1, "JBD, Berger FFF0")) return true;   // umbenannt
  logf("%s: JBD-Dienst FF00/FFF0/FFE0 fehlt", b.name.c_str());
  return false;
}

#if BMS_BTBAT_ON
// "BT-Battery" (PowerBoozt, Wattstunde Nova): Dienst FFF0, Antworten FFF1. Anfragen an FFF1 bei MAC 10:23:81/60:6E:41
// (Nova; auch ein PowerBoozt 200 Ah mit 10:23:81 antwortet so), sonst an FFF2. Bleibt die Antwort aus, probiert die
// Abfrage die andere.
static bool btbat_fff1(const std::string &mac) {
  return !strncasecmp(mac.c_str(), "10:23:81", 8) || !strncasecmp(mac.c_str(), "60:6E:41", 8);
}
static bool btbat_connect(Bat &b, NimBLEClient *c) {
  uint16_t first = btbat_fff1(b.mac) ? 0xFFF1 : 0xFFF2;
  if (generic_connect(b, c, 0xFFF0, 0xFFF1, first, "BT-Battery")) return true;
  if (generic_connect(b, c, 0xFFF0, 0xFFF1, first == 0xFFF1 ? 0xFFF2 : 0xFFF1, "BT-Battery")) return true;
  logf("%s: Dienst FFF0 mit FFF1 fehlt", b.name.c_str());
  return false;
}
#endif

#if BMS_BERGER_ON
// Berger-Akku (App "Berger"): Dienst FFF0 mit FFF6 (Schreiben und Notify), sonst 6E40FFF0 (Schreiben 6E40FFF2,
// Notify 6E40FFF1). Nur Protokollwissen aus der App, eigene Umsetzung. BETA, ungetestet.
static bool berger_connect(Bat &b, NimBLEClient *c) {
  if (generic_connect(b, c, 0xFFF0, 0xFFF6, 0xFFF6, "Berger FFF6")) return true;
  NimBLERemoteService *svc = c->getService(NimBLEUUID("6e40fff0-b5a3-f393-e0a9-e50e24dcca9e"));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID("6e40fff1-b5a3-f393-e0a9-e50e24dcca9e")) : nullptr;
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID("6e40fff2-b5a3-f393-e0a9-e50e24dcca9e")) : nullptr;
  if (!nt || !wr) {
    logf("%s: Berger-Dienst FFF0/FFF6 bzw. 6E40FFF0 fehlt", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true))
    return false;
  b.wr = wr;
  b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (Berger, 6E40FFF0)", b.name.c_str());
  return true;
}
#endif

#if BMS_AQUAMETER_ON
// AquaMeter: Nordic UART – Notify 6E400003, Schreiben 6E400002 (ohne Bestaetigung). Kein Koppeln, kein Passwort.
static bool aq_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *svc = c->getService(NimBLEUUID("6e400001-b5a3-f393-e0a9-e50e24dcca9e"));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID("6e400003-b5a3-f393-e0a9-e50e24dcca9e")) : nullptr;
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID("6e400002-b5a3-f393-e0a9-e50e24dcca9e")) : nullptr;
  if (!nt || !wr) {
    logf("%s: AquaMeter-Dienst 6E400001 (Nordic UART) fehlt", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true))
    return false;
  b.wr = wr;
  b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (AquaMeter)", b.name.c_str());
  return true;
}
#endif

static bool jk_connect(Bat &b, NimBLEClient *c) {
  if (generic_connect(b, c, 0xFFE0, 0xFFE1, 0xFFE1, "JK02")) return true;
  logf("%s: JK-Dienst FFE0/FFE1 fehlt", b.name.c_str());
  return false;
}

// Renogy: Antworten auf 0xFFF1 (Dienst 0xFFF0), Anfragen auf 0xFFD1 (Dienst 0xFFD0)
static bool renogy_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *rs = c->getService(NimBLEUUID((uint16_t)0xFFF0));
  NimBLERemoteService *ts = c->getService(NimBLEUUID((uint16_t)0xFFD0));
  NimBLERemoteCharacteristic *nt = rs ? rs->getCharacteristic(NimBLEUUID((uint16_t)0xFFF1)) : nullptr;
  NimBLERemoteCharacteristic *wr = ts ? ts->getCharacteristic(NimBLEUUID((uint16_t)0xFFD1)) : nullptr;
  if (!nt || !wr) {
    logf("%s: Renogy-Dienste FFF0/FFF1 bzw. FFD0/FFD1 fehlen", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true))
    return false;
  b.wr = wr;
  b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();
  b.next_poll = millis() + 300;
  if (b.model == BMS_RENOGY_INV) {   // Wechselrichter: wie renogy-ble zuerst 0xFFD4 lesen (weckt die Schnittstelle)
    NimBLERemoteCharacteristic *ini = ts->getCharacteristic(NimBLEUUID((uint16_t)0xFFD4));
    delay(300);
    if (ini && ini->canRead()) ini->readValue();
  }
  if (!b.has) logf("%s: verbunden (%s)", b.name.c_str(), bms_model_text(b.model));
  return true;
}

// Renogy Smart Shunt 300: schickt seine Werte von selbst (Notify 0xC411), geschrieben wird nichts
static bool rshunt_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteCharacteristic *nt = nullptr;
  for (auto *s : c->getServices(true)) {
    nt = s->getCharacteristic(NimBLEUUID((uint16_t)0xC411));
    if (nt) break;
  }
  if (!nt) {
    logf("%s: Smart-Shunt-Kanal C411 fehlt", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true))
    return false;
  b.wr = nt;   // nur Merker "bereit zur Abfrage"
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (Renogy Smart Shunt)", b.name.c_str());
  return true;
}

#include "bms_ps.inc"   // Power Stations (Bluetti, Allpowers, Anker, EcoFlow)
#include "bms_indus.inc"   // Thetford iNDUS

// Eco-Worthy: jeder Notify ist ein ganzer Rahmen, beginnend mit A1/A2 (Version 1) oder MAC + A1/A2 (Version 2),
// am Ende CRC-16/Modbus (Little Endian). Version 2 wird um 2 Byte vorne aufgefuellt, dann gelten dieselben Positionen.
static void eco_rx(const std::string &mac, const uint8_t *d, size_t n) {
  if (n < 10) return;
  uint16_t c = mb_crc(d, n - 2);
  if (d[n - 2] != (c & 0xFF) || d[n - 1] != (c >> 8)) return;
  uint8_t m[6];
  if (sscanf(mac.c_str(), "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx", &m[0], &m[1], &m[2], &m[3], &m[4], &m[5]) != 6) return;
  bool v2 = n > 7 && memcmp(d, m, 6) == 0 && (d[6] == 0xA1 || d[6] == 0xA2);
  bool v1 = d[0] == 0xA1 || d[0] == 0xA2;
  if (!v1 && !v2) return;
  std::string f = v2 ? std::string(2, '\0') + std::string((const char *)d, n) : std::string((const char *)d, n);
  uint8_t typ = v2 ? d[6] : d[0];
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return;
  (typ == 0xA1 ? b->eco_a1 : b->eco_a2) = f;
}

static bool eco_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xFFF0));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF1)) : nullptr;
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF2)) : nullptr;
  if (!nt || !wr) {
    logf("%s: Eco-Worthy-Dienst FFF0 mit FFF1/FFF2 fehlt", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { eco_rx(mac, d, n); }, true))
    return false;
  b.wr = wr;
  b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (Eco-Worthy)", b.name.c_str());
  return true;
}

static bool ant_connect(Bat &b, NimBLEClient *c) {
  if (generic_connect(b, c, 0xFFE0, 0xFFE1, 0xFFE1, "ANT")) return true;
  logf("%s: ANT-Dienst FFE0/FFE1 fehlt", b.name.c_str());
  return false;
}

// Vatrer: Nordic UART (6e400001 / Notify 6e400003 / Schreiben 6e400002)
static bool vatrer_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *svc = c->getService(NimBLEUUID("6e400001-b5a3-f393-e0a9-e50e24dcca9e"));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID("6e400003-b5a3-f393-e0a9-e50e24dcca9e")) : nullptr;
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID("6e400002-b5a3-f393-e0a9-e50e24dcca9e")) : nullptr;
  if (!nt || !wr) {
    logf("%s: Vatrer-Dienst (Nordic UART) fehlt", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true))
    return false;
  b.wr = wr;
  b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (Vatrer)", b.name.c_str());
  return true;
}

// SuperSense Tankmodul: Dienst und Kanaele pruefen, Befehlskanal merken (Abfrage in bms_poll_now)
static bool ss_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *s = c->getService(SS_SERVICE);
  NimBLERemoteCharacteristic *cmd = s ? s->getCharacteristic(SS_CMD) : nullptr;
  NimBLERemoteCharacteristic *dat = s ? s->getCharacteristic(SS_DATA) : nullptr;
  if (!cmd || !dat) {
    logf("%s: SuperSense-Dienst bzw. Kanaele fehlen – kein Tankmodul?", b.name.c_str());
    return false;
  }
  b.wr = cmd;
  b.wr_resp = true;
  b.next_poll = millis();
  if (b.model_text.empty()) b.model_text = bms_model_text(b.model);
  return true;
}

#if BMS_HEATER_ON
// Dieselheizung: Vevor/Hcalory FFE0 (FFE1 Notify+Schreiben, manche Notify FFE2), sonst HeaterCC/AirHeater FFF0
// (Notify FFF1, Schreiben FFF2). Variante steht danach in b.hv (1 Vevor, 2 ABBA; 3 = V2.1, erkannt in heater_poll).
static bool heater_connect(Bat &b, NimBLEClient *c) {
#if BMS_AUTOTERM_ON
  // Autoterm-Bluetooth-Adapter (ST BlueNRG "Serial Port over BLE"): Merkmale nach Eigenschaften waehlen
  if (NimBLERemoteService *svc = c->getService(NimBLEUUID(ATP_BLE_SVC))) {
    NimBLERemoteCharacteristic *nt = nullptr, *wr = nullptr;
    for (auto *ch : svc->getCharacteristics(true)) {
      if (!nt && (ch->canNotify() || ch->canIndicate())) nt = ch;
      if (!wr && (ch->canWrite() || ch->canWriteNoResponse())) wr = ch;
    }
    std::string mac = b.mac;
    if (!nt || !wr ||
        !nt->subscribe(nt->canNotify(), [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true)) {
      logf("%s: Autoterm-Adapter – Merkmale fehlen bzw. Notify nicht abonnierbar", b.name.c_str());
      return false;
    }
    b.wr = wr;
    b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();
    b.hv = 5;
    b.model_text = "Autoterm (Bluetooth-Adapter)";
    b.next_poll = millis() + 300;
    if (!b.has) logf("%s: verbunden (Autoterm-Bluetooth-Adapter)", b.name.c_str());
    return true;
  }
#endif
  if (generic_connect(b, c, 0xFFE0, 0xFFE1, 0xFFE1, "Dieselheizung FFE0") ||
      generic_connect(b, c, 0xFFE0, 0xFFE2, 0xFFE1, "Dieselheizung FFE0/FFE2")) {
    if (b.hv != 3) b.hv = 1;   // schon als V2.1 erkannt: dabei bleiben
    return true;
  }
  if (generic_connect(b, c, 0xFFF0, 0xFFF1, 0xFFF2, "Dieselheizung FFF0")) {
    b.hv = 2;
    return true;
  }
  // Hcalory "MVP2" (TB3, HBU1S, Name "Heater####"): Dienst BD39; die App schreibt auf BDF8 (dort auch die Meldungen),
  // aeltere Beschreibungen nennen BDF7 zum Schreiben
  if (generic_connect(b, c, 0xBD39, 0xBDF8, 0xBDF8, "Hcalory MVP2") ||
      generic_connect(b, c, 0xBD39, 0xBDF8, 0xBDF7, "Hcalory MVP2, BDF7")) {
    b.hv = 4;
    return true;
  }
  logf("%s: Dienst FFE0/FFF0/BD39 fehlt – andere Heizungs-Variante (Sunster) noch nicht unterstuetzt", b.name.c_str());
  return false;
}
#endif
#if BMS_FRIDGE_ON
// Kuehlbox (Alpicool-Protokoll): Dienst 1234, Schreiben 1235, Notify 1236
static bool fridge_connect(Bat &b, NimBLEClient *c) {
  if (generic_connect(b, c, 0x1234, 0x1236, 0x1235, "Kühlbox")) return true;
  logf("%s: Kuehlbox-Dienst 1234 fehlt – anderes Protokoll?", b.name.c_str());
  return false;
}
#endif
#if BMS_CFX_ON
// ---- Dometic CFX (Protokoll: docs/protokolle/dometic_ddm.md; Protokollwissen aus icodeforyou/ha-dometic-ddm und
// philippe-a11y/home-assistant-dometic-cfx, beide MIT, eigene Umsetzung). Rahmen [Aktion][Thema 4 Byte][Wert].
// DDM1 (CFX3): Dienst 537a0300, Aktionen 00 Melden/Schreiben, 01 Abonnieren, 02 PING, 03 HELLO, 04 ACK; Ablauf PING ->
// ACK -> HELLO -> ACK, dann abonnieren; jede Meldung und jedes PING der Box mit ACK beantworten (sonst schweigt sie).
// DDM2 (CFX5): Dienst 537a0400, 10 Meldung, 11 Setzen, 12 Abonnieren, kein Handshake, Werte int32 LE je Fach.
// Beide nur mit Kopplung (Bluetooth-Kopplung im Menue der Box starten, Symbol blinkt etwa 1 Minute).
static const char *CFX1_SVC = "537a0300-0995-481f-926c-1604e23fd515", *CFX1_W = "537a0301-0995-481f-926c-1604e23fd515",
                  *CFX1_N = "537a0302-0995-481f-926c-1604e23fd515";
static const char *CFX2_SVC = "537a0400-0995-481f-926c-1604e23fd515", *CFX2_W = "537a0401-0995-481f-926c-1604e23fd515",
                  *CFX2_N = "537a0402-0995-481f-926c-1604e23fd515";
static int16_t cfx_i16(const uint8_t *p) { return (int16_t)(p[0] | (p[1] << 8)); }
static int32_t cfx_i32(const uint8_t *p) { return (int32_t)((uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24); }
// Meldung auswerten (NimBLE-Task): nur Felder setzen, Antworten (ACK) sendet cfx_poll
static void cfx_rx(const std::string &mac, uint8_t proto, const uint8_t *d, size_t n) {
  if (!n) return;
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return;
  if (proto == 1) {
    if (n == 1) {
      if (d[0] == 0x04) {   // ACK: Handshake weiter
        if (b->cf_st == 1) b->cf_st = 2;
        else if (b->cf_st == 3) b->cf_st = 4;
      } else if (d[0] == 0x02 && b->cf_acks < 8) {
        b->cf_acks++;   // PING der Box
      }
      return;
    }
    if (d[0] != 0x00 || n < 5) return;
    if (b->cf_acks < 8) b->cf_acks++;
    uint8_t inst = d[1], par = d[2], cls = d[3], grp = d[4];
    const uint8_t *v = d + 5;
    size_t vn = n - 5;
    int z = inst == 0x10 ? 1 : 0;
    if (grp != 0x01) return;
    if (cls == 0x01 && (inst == 0x00 || inst == 0x10)) {   // Fach
      if (par == 0x01 && vn >= 2) {
        int16_t t = cfx_i16(v);
        if (t != -32768) b->cf_cur[z] = t / 10.0f;
        if (z + 1 > b->cf_zones) b->cf_zones = z + 1;
      } else if (par == 0x02 && vn >= 2) {
        b->cf_set[z] = cfx_i16(v) / 10.0f;
      } else if (par == 0x80 && vn >= 4) {
        b->cf_min[z] = cfx_i16(v) / 10.0f;
        b->cf_max[z] = cfx_i16(v + 2) / 10.0f;
      }
    } else if (cls == 0x03 && inst == 0x00) {   // Versorgung
      if (par == 0x00 && vn >= 1) b->cf_on = v[0] ? 1 : 0;
      else if (par == 0x01 && vn >= 2) b->volt = (uint16_t)cfx_i16(v) / 10.0f;
    }
  } else {
    if (d[0] != 0x10 || n < 5 || d[3] != 0x00 || d[4] != 0x1A) return;
    const uint8_t *v = d + 5;
    size_t vn = n - 5;
    int cnt = (int)(vn / 4) > 2 ? 2 : (int)(vn / 4);
    switch (d[1]) {
      case 0x04:   // Innentemperatur je Fach (m°C)
        for (int z = 0; z < cnt; z++) b->cf_cur[z] = cfx_i32(v + 4 * z) / 1000.0f;
        if (cnt > b->cf_zones) b->cf_zones = cnt;
        break;
      case 0x05:
        for (int z = 0; z < cnt; z++) b->cf_set[z] = cfx_i32(v + 4 * z) / 1000.0f;
        break;
      case 0x08:   // Bereich: min, max je Fach
        for (int z = 0; z < 2 && vn >= (size_t)(8 * z + 8); z++) {
          b->cf_min[z] = cfx_i32(v + 8 * z) / 1000.0f;
          b->cf_max[z] = cfx_i32(v + 8 * z + 4) / 1000.0f;
        }
        break;
      case 0x0B: if (vn >= 4) b->cf_on = cfx_i32(v) ? 1 : 0; break;
      case 0x0C: if (vn >= 4) b->volt = cfx_i32(v) / 1000.0f; break;
      default: return;
    }
  }
  b->cf_rx_ms = millis();
  s_ver++;
}
static bool cfx_connect(Bat &b, NimBLEClient *c) {
  if (!c->getConnInfo().isEncrypted() && !c->secureConnection()) {
    logf("%s: Kopplung abgelehnt – an der CFX die Bluetooth-Kopplung starten (Menue, Symbol blinkt)", b.name.c_str());
    return false;
  }
  uint8_t proto = 1;
  NimBLERemoteService *svc = c->getService(NimBLEUUID(CFX1_SVC));
  if (!svc) {
    svc = c->getService(NimBLEUUID(CFX2_SVC));
    proto = 2;
  }
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID(proto == 1 ? CFX1_W : CFX2_W)) : nullptr;
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID(proto == 1 ? CFX1_N : CFX2_N)) : nullptr;
  if (!wr || !nt) {
    logf("%s: Dometic-Dienst 537a0300/0400 fehlt", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac, proto](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { cfx_rx(mac, proto, d, n); }, true)) {
    logf("%s: Notify nicht abonnierbar", b.name.c_str());
    return false;
  }
  b.wr = wr;
  b.wr_resp = wr->canWrite();
  b.cf_proto = proto;
  b.cf_st = proto == 1 ? 0 : 4;   // DDM2: kein Handshake
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (Dometic CFX, %s)", b.name.c_str(), proto == 1 ? "DDM1" : "DDM2");
  return true;
}
#endif
#if BMS_TRUMA_COOLER_ON
// Truma Cooler C44/C69: Dienst FFF0, Schreiben ueber Handle 0x0012, Antworten per Notify auf 0x0015. Die UUIDs der
// beiden Merkmale sind nicht dokumentiert: erst nach Handle, sonst nach Eigenschaft (schreibbar / Notify) waehlen.
static bool tc_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xFFF0));
  if (!svc) {
    logf("%s: Truma-Cooler-Dienst FFF0 fehlt", b.name.c_str());
    return false;
  }
  NimBLERemoteCharacteristic *nt = nullptr, *wr = nullptr;
  for (auto *ch : svc->getCharacteristics(true)) {
    if (ch->getHandle() == 0x0012) wr = ch;
    if (ch->getHandle() == 0x0015) nt = ch;
  }
  for (auto *ch : svc->getCharacteristics(false)) {
    if (!wr && (ch->canWriteNoResponse() || ch->canWrite())) wr = ch;
    if (!nt && (ch->canNotify() || ch->canIndicate())) nt = ch;
  }
  if (!nt || !wr) {
    logf("%s: Truma-Cooler-Merkmale fehlen", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(nt->canNotify(), [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true)) {
    logf("%s: Notify nicht abonnierbar", b.name.c_str());
    return false;
  }
  b.wr = wr;
  b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();   // die Box erwartet "ohne Bestaetigung"
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (Truma Cooler)", b.name.c_str());
  return true;
}
#endif
#if BMS_ENGEL_ON
// Engel MT35/MT45: Dienst 0x1000, Notify 0x1002 (Status), Schreiben 0x1001 ohne Bestaetigung. Keine Kopplung.
static bool engel_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0x1000));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0x1002)) : nullptr;
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0x1001)) : nullptr;
  if (!nt || !wr) {
    logf("%s: Engel-Dienst 0x1000 bzw. Merkmale 0x1001/0x1002 fehlen", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(nt->canNotify(), [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true)) {
    logf("%s: Notify nicht abonnierbar", b.name.c_str());
    return false;
  }
  b.wr = wr;
  b.wr_resp = false;
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (Engel)", b.name.c_str());
  return true;
}
#endif
#if BMS_ICECO_ON
// Iceco: Dienst FFF0, Notify FFF4 (ASCII-Zeilen), Schreiben FFF1 OHNE Bestaetigung (mit wird verworfen). Keine Kopplung.
// Dauerverbindung: ein neuer Verbindungsaufbau schaltet eine ausgeschaltete Box wieder ein.
static bool iceco_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xFFF0));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF4)) : nullptr;
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF1)) : nullptr;
  if (!nt || !wr) {
    logf("%s: Iceco-Dienst FFF0 bzw. Merkmale FFF1/FFF4 fehlen", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true)) {
    logf("%s: Notify nicht abonnierbar", b.name.c_str());
    return false;
  }
  b.wr = wr;
  b.wr_resp = false;
  b.next_poll = millis() + 500;
  if (!b.has) logf("%s: verbunden (Iceco)", b.name.c_str());
  return true;
}
#endif

// 8 Byte BCD -> 4 Werte (9999 = kein Sensor -> -1); false = Laenge falsch oder keine BCD-Ziffern
static bool ss_bcd4(const std::string &d, int out[BMS_TANKS]) {
  if (d.size() != 8) return false;
  for (int i = 0; i < BMS_TANKS; i++) {
    int v = 0;
    for (int k = 0; k < 2; k++) {
      uint8_t x = (uint8_t)d[2 * i + k];
      if ((x >> 4) > 9 || (x & 0x0F) > 9) return false;
      v = v * 100 + (x >> 4) * 10 + (x & 0x0F);
    }
    out[i] = v == 9999 ? -1 : v;
  }
  return true;
}

static bool litime_connect(Bat &b, NimBLEClient *c) {
  if (generic_connect(b, c, 0xFFE0, 0xFFE1, 0xFFE2, "LiTime")) return true;
  logf("%s: LiTime-Dienst FFE0 mit FFE1/FFE2 fehlt", b.name.c_str());
  return false;
}

static bool bt_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xFFF0));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF1)) : nullptr;
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF2)) : nullptr;
  if (!nt || !wr) {
    logf("%s: Dienst FFF0 mit FFF1/FFF2 fehlt", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  auto cb = [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); };
  if (!nt->subscribe(true, cb, true)) {
    logf("%s: Notify auf FFF1 nicht abonnierbar", b.name.c_str());
    return false;
  }
  if (wr->canNotify()) wr->subscribe(true, cb, true);
  b.wr = wr;
  b.wr_resp = wr->canWrite();
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (Modbus)", b.name.c_str());
  return true;
}

#if BMS_WATTCYCLE_ON
// WattCycle: Dienst FFF0, Antworten FFF1 (Notify), Anfragen FFF2. Vorher wie die App "HiLink" an FFFA schreiben (die App
// sucht FFFA in allen Diensten; mit Bestaetigung, sonst ohne). Keine Kopplung, kein Passwort.
static bool wc_connect(Bat &b, NimBLEClient *c) {
  // erst alle Dienste einlesen (getServices(true) loescht vorher geholte Zeiger), dann FFF0 und FFFA suchen
  NimBLERemoteCharacteristic *au = nullptr;
  for (auto *s : c->getServices(true))
    if (!au) au = s->getCharacteristic(NimBLEUUID((uint16_t)0xFFFA));
  NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xFFF0));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF1)) : nullptr;
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0xFFF2)) : nullptr;
  if (!nt || !wr) {
    bool ff00 = c->getService(NimBLEUUID((uint16_t)0xFF00)) != nullptr;
    logf("%s: WattCycle-Dienst FFF0 mit FFF1/FFF2 fehlt%s", b.name.c_str(),
         ff00 ? " – Dienst FF00 vorhanden: bitte von Hand als JBD zuordnen" : "");
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true)) {
    logf("%s: Notify auf FFF1 nicht abonnierbar", b.name.c_str());
    return false;
  }
  static const uint8_t HILINK[6] = {'H', 'i', 'L', 'i', 'n', 'k'};
  if (au) {
    bool sent = au->writeValue(HILINK, sizeof(HILINK), true) || au->writeValue(HILINK, sizeof(HILINK), false);
    if (!b.has || !sent) logf("%s: Freischalten (\"HiLink\" an FFFA) %s", b.name.c_str(), sent ? "gesendet" : "fehlgeschlagen");
  } else if (!b.has) {
    logf("%s: FFFA fehlt – ohne Freischalten weiter", b.name.c_str());
  }
  delay(200);
  b.wr = wr;
  b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();   // die App schreibt ohne Bestaetigung
  b.next_poll = millis() + 300;
  if (!b.has) logf("%s: verbunden (WattCycle)", b.name.c_str());
  return true;
}
#endif

#if BMS_BUETTNER_ON
// ---- Büttner / Dometic N-BUS über Bluetooth (Telit Terminal I/O, Dienst FEFB). NUR LESEN.
// Protokollwissen aus der App-Auswertung (privat) und aiobmsble dometic_bms / MartinusTech / nbus-esp32 (eigene
// Umsetzung, kein Code uebernommen). Ablauf: MTU zuruecksetzen + Kredite geben -> nach 700 ms APP+AEN=<Token> ->
// MST+AEN -> APP+NET -> APP+RDN=1 -> alle 8 s APP+NET. Werte als 8-Byte-Rahmen '#' Familie 85 (TEMPRA-Akku).
// Gefaehrliche Schreibbefehle (PWR=, IMP= B0/B2/B4/B5, RFT/EFL/STP/TFR=/DGR=/RPA) sind bewusst NICHT eingebaut.
// Basis-UUID des Terminal-I/O-Profils: 0000xxxx-0000-1000-8000-008025000000
static NimBLEUUID bu_uuid(uint16_t x) {
  char s[37];
  snprintf(s, sizeof(s), "0000%04x-0000-1000-8000-008025000000", x);
  return NimBLEUUID(s);
}
static const uint32_t BU_POLL_MS = 1000;   // Zustandsautomat/Keepalive-Takt (feiner ueber bu_t0)
#endif   // BMS_BUETTNER_ON – reiner Bluetooth-Teil

// Die Familie-85-Auswertung teilen sich Bluetooth- und Kabel-Weg (N-BUS). Darum auch dann bauen, wenn nur der N-BUS an ist.
#if BMS_BUETTNER_ON || (WITH_NBUS && BMS_NBUS_ON)
// Ein Messwert der Familie 85 (TEMPRA-Akku): Datentyp reg, vier Wertbytes v[0..3]. Gemeinsam fuer den Bluetooth-Weg
// (8-Byte-'#'-Rahmen) und den Kabel-Weg (N-BUS, nbus.cpp) – die Codes sind dieselben. b ist unter Lock.
static void bu_apply85(Bat *b, uint8_t reg, const uint8_t *v) {
  uint16_t w12 = (uint16_t)v[0] << 8 | v[1], w34 = (uint16_t)v[2] << 8 | v[3];
  auto cur = [](uint16_t raw) -> float {   // Strom: Vorzeichen + Betrag (Bit 15 = negativ/Entladen)
    if (raw == 0 || raw == 0xFFFF) return NAN;
    return (raw & 0x8000 ? -(float)(raw & 0x7FFF) : (float)raw) / 100.0f;
  };
  switch (reg) {
    case 0x02:   // Aufbaubatterie: Spannung W1W2, Strom W3W4
      if (w12 && w12 != 0xFFFF && w12 > 500) b->volt = w12 / 100.0f;
      { float a = cur(w34); if (isfinite(a)) b->amp = a; }
      break;
    case 0x07: if (w34 && w34 != 0xFFFF) b->cap_ah = w34; break;   // Nennkapazitaet Ah
    case 0x0B: if (v[0] <= 100) b->soc = v[0]; break;              // Ladezustand %
    case 0x0C: if (!b->bu_t14 && w12 && w12 != 0xFFFF) b->temp = ((int)w12 - 500) / 10.0f; break;   // Packtemperatur (traege)
    case 0x0E: if (v[0] <= 100) b->soh = v[0]; break;             // Gesundheit %
    case 0x14:   // drei Temperaturfuehler (°C = Byte - 50); der erste als Live-Temperatur, loest 0x0C ab
      b->bu_t14 = true;
      if (v[0] != 0xFF) b->temp = (int)v[0] - 50;
      break;
    case 0x34:   // Zeit bis voll (W1W2) / bis leer (W3W4) in Minuten, FFFF = inaktiv
      if (w34 != 0xFFFF) b->ttg = (int32_t)w34 * 60;
      else if (w12 != 0xFFFF) b->ttg = (int32_t)w12 * 60;
      break;
    case 0x36: break;   // Restenergie Wh (W1W2) – derzeit keine eigene Kachelzeile
    case 0x56:          // Zellen 1 + 2 (mV -> V)
      if (b->cell_mv.size() < 2) b->cell_mv.resize(2, 0);
      if (w12 && w12 != 0xFFFF) b->cell_mv[0] = w12;
      if (w34 && w34 != 0xFFFF) b->cell_mv[1] = w34;
      if (b->cells < 2) b->cells = 2;
      break;
    case 0x57:          // Zellen 3 + 4
      if (b->cell_mv.size() < 4) b->cell_mv.resize(4, 0);
      if (w12 && w12 != 0xFFFF) b->cell_mv[2] = w12;
      if (w34 && w34 != 0xFFFF) b->cell_mv[3] = w34;
      if (b->cells < 4) b->cells = 4;
      break;
    case 0x60: {   // Status: W1 Bits 7-6 = Zustand (1 ein, 2 Standby), W2 Bit 1 DC-DC-Lader, Bit 0 Heizung
      uint8_t z = v[0] >> 6;
      b->bt_note = z == 1 ? std::string("Ein") : z == 2 ? std::string("Standby") : std::string("Aus");
      if (v[1] & 0x02) b->bt_note += ", Ladebooster aktiv";
      if (v[1] & 0x01) b->bt_note += ", Heizung ein";
      break;
    }
    case 0xF0: case 0xF1: case 0xF2:   // Alarm-/Fehlerbits (32 Bit); am Kabel bisher nie gesetzt beobachtet
      b->alarms = (uint32_t)v[0] << 24 | (uint32_t)v[1] << 16 | (uint32_t)v[2] << 8 | v[3];
      break;
    default: break;
  }
}
#endif   // Familie-85-Auswertung (Bluetooth oder N-BUS)

#if BMS_BUETTNER_ON
// Bluetooth: ein 8-Byte-'#'-Rahmen (0x23, Familie, Unteradresse, Datentyp, 4 Wertbytes). b ist unter Lock.
static void bu_frame85(Bat *b, const uint8_t *d) { bu_apply85(b, d[3], d + 4); }

// Notify auf 0002 (Daten): jede Notify einzeln auswerten. '#'-Rahmen (0x23) sind 8 Byte (koennen mehrfach in einer
// Notify stehen), MST+-Koepfe sind Textantworten, "+++" = das Geraet hat getrennt. Laeuft im BLE-Stack-Task.
static void bu_rx(const std::string &mac, const uint8_t *d, size_t n) {
  Lock l;
  Bat *b = find_mac(mac);
  if (!b || n == 0) return;
  b->bu_rxc--;   // diese Notify hat einen unserer Kredite verbraucht
  if (b->bu_rxc < 0) b->bu_rxc = 0;
  if (n >= 3 && d[0] == '+' && d[1] == '+' && d[2] == '+') { b->bu_bye = true; return; }
  if (n >= 7 && d[0] == 'M' && d[1] == 'S' && d[2] == 'T' && d[3] == '+') {
    char a = d[4], c = d[5], e = d[6];
    if (a == 'A' && c == 'E' && e == 'N') b->bu_auth = 1;        // MST+AEN: Zugang erteilt
    else if (a == 'A' && c == 'N' && e == 'E') b->bu_auth = 2;   // MST+ANE: abgelehnt
    else if (a == 'W' && c == 'A' && e == 'I') b->bu_auth = 3;   // MST+WAI: Geraet beschaeftigt (Display/Einstellungen)
    if (!b->has && b->bu_auth)
      logf("%s: MST+%c%c%c", b->name.c_str(), a, c, e);
    return;
  }
  bool any = false;
  for (size_t i = 0; i + 8 <= n;) {
    if (d[i] != '#') { i++; continue; }   // nicht ausgerichtet: ein Byte weiterrücken
    if (d[i + 1] == 0x85) { bu_frame85(b, d + i); any = true; }
    // andere Familien (81 Solar, 83/84 DC-DC, 86 Netzlader, 87 Wechselrichter) derzeit nicht ausgewertet
    i += 8;
  }
  if (any) {
    if (!b->has) logf("%s: erste Werte (Büttner TEMPRA)", b->name.c_str());
    b->has = true;
    b->last_ms = millis();
    b->status = "Verbunden";
    s_ver++;
  }
}

// Indicate auf 0004: Kredite vom Geraet (1 Byte, addieren, Deckel 255). BLE-Stack-Task.
static void bu_crd_cb(const std::string &mac, const uint8_t *d, size_t n) {
  if (n < 1) return;
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return;
  int v = b->bu_tx + d[0];
  b->bu_tx = v > 255 ? 255 : v;
}

// Indicate auf 000A: UART-MTU des Geraets (2 Byte, Little Endian) – wird auf 0009 zurueckgeschrieben. BLE-Stack-Task.
static void bu_mtu_cb(const std::string &mac, const uint8_t *d, size_t n) {
  if (n < 2) return;
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return;
  b->bu_mtuval = (uint16_t)d[0] | (uint16_t)d[1] << 8;
  b->bu_mtu_echo = true;
}

static bool bu_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0xFEFB));
  if (!svc) {
    logf("%s: Telit-Dienst FEFB fehlt – anderes Geraet?", b.name.c_str());
    return false;
  }
  NimBLERemoteCharacteristic *wr = svc->getCharacteristic(bu_uuid(0x0001));
  NimBLERemoteCharacteristic *nt = svc->getCharacteristic(bu_uuid(0x0002));
  NimBLERemoteCharacteristic *cr = svc->getCharacteristic(bu_uuid(0x0003));
  NimBLERemoteCharacteristic *ci = svc->getCharacteristic(bu_uuid(0x0004));
  NimBLERemoteCharacteristic *mw = svc->getCharacteristic(bu_uuid(0x0009));
  NimBLERemoteCharacteristic *mi = svc->getCharacteristic(bu_uuid(0x000A));
  if (!wr || !nt || !cr || !ci) {
    logf("%s: Telit-Merkmale 0001..0004 fehlen", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  // Reihenfolge wie die App: erst MTU-Indicate, dann Kredit-Indicate, dann Daten-Notify
  if (mi && (mi->canIndicate() || mi->canNotify()))
    mi->subscribe(mi->canNotify(), [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { bu_mtu_cb(mac, d, n); }, true);
  if (!ci->subscribe(ci->canNotify(), [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { bu_crd_cb(mac, d, n); }, true))
    logf("%s: Kredit-Indicate (0004) nicht abonnierbar", b.name.c_str());
  if (!nt->subscribe(nt->canNotify(), [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { bu_rx(mac, d, n); }, true)) {
    logf("%s: Daten-Notify (0002) nicht abonnierbar", b.name.c_str());
    return false;
  }
  b.wr = wr;
  b.bu_crd = cr;
  b.bu_mtu = mw;
  b.wr_resp = !wr->canWriteNoResponse() && wr->canWrite();   // 0001 schreibt die App ohne Antwort
  if (b.model_text.empty()) b.model_text = "Büttner / Dometic (Bluetooth)";
  b.next_poll = millis() + 200;
  if (!b.has) logf("%s: verbunden (Büttner / Dometic N-BUS)", b.name.c_str());
  return true;
}
#endif

static int16_t le16s(const uint8_t *p) { return (int16_t)(p[0] | p[1] << 8); }
static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static int16_t be16s(const uint8_t *p) { return (int16_t)(p[0] << 8 | p[1]); }

void ClientCB::onDisconnect(NimBLEClient *c, int reason) {
  Lock l;
  for (auto &b : s_bats)
    if (b.client == c) {
      b.connected = false;
      b.next_try = millis() + RECONNECT_MS;
      if (!b.foreign) b.status = "Verbindung getrennt";   // der Hinweis "gehoert zu den Gassensoren" bleibt stehen
      s_ver++;
      if (reason == 0x205 || reason == 0x206) b.auth_fail = true;   // Kopplung passt nicht (mehr)
      logf("%s: getrennt (Grund %d) nach %lu s, Signal zuletzt %d dBm", b.name.c_str(), reason,
           (unsigned long)((millis() - b.conn_ms) / 1000), b.rssi);
      // Kopplung abgelehnt und keine PIN eingetragen: Akku verlangt vermutlich eine (gilt fuer alle Typen). Ab dem
      // naechsten Versuch PIN-Eingabe erlauben (wants_pin_io) – fragt der Akku dann wirklich, meldet onPassKeyEntry.
      if (b.auth_fail && b.pin.empty()) {
        b.pin_need = true;
        b.status = "Kopplung abgelehnt – braucht der Akku eine PIN?";
      }
    }
}

void ClientCB::onAuthenticationComplete(NimBLEConnInfo &ci) {
  logf("%s: Kopplung %s (verschluesselt %d, authentifiziert %d, gespeichert %d, Schluessel %d Byte)",
       ci.getAddress().toString().c_str(), ci.isEncrypted() ? "ok" : "FEHLGESCHLAGEN", ci.isEncrypted(),
       ci.isAuthenticated(), ci.isBonded(), ci.getSecKeySize());
}
void ClientCB::onPassKeyEntry(NimBLEConnInfo &ci) {
  std::string pin, name;
  {
    Lock l;
    for (auto &b : s_bats)
      if (b.client && b.client->getConnHandle() == ci.getConnHandle()) {
        b.pin_need = true;
        pin = b.pin;
        name = b.name;
        if (pin.empty()) b.status = "Akku verlangt eine Kopplungs-PIN – bitte eintragen";
        s_ver++;
      }
  }
  if (pin.empty()) {
    logf("%s: Akku verlangt eine PIN – bitte beim Akku eintragen (steht auf dem Akku bzw. in der Anleitung)", name.c_str());
    NimBLEDevice::injectPassKey(ci, 0);   // ohne PIN schlaegt die Kopplung fehl
    return;
  }
  bool ok = NimBLEDevice::injectPassKey(ci, (uint32_t)strtoul(pin.c_str(), nullptr, 10));
  logf("%s: gebe Kopplungs-PIN ein (%s)", name.c_str(), ok ? "angenommen" : "vom Bluetooth-Stack abgelehnt");
}
void ClientCB::onConfirmPasskey(NimBLEConnInfo &ci, uint32_t pin) {
  logf("%s: Geraet will Zahlenvergleich %06lu", ci.getAddress().toString().c_str(), (unsigned long)pin);
  NimBLEDevice::injectConfirmPasskey(ci, true);
}

// Waehrend der Verbindung zu einem Akku mit PIN darf NimBLE eine PIN abfragen (onPassKeyEntry); sonst Just Works
struct IoCapGuard {
  bool on;
  explicit IoCapGuard(bool o) : on(o) {
    if (on) NimBLEDevice::setSecurityIOCap(BLE_HS_IO_KEYBOARD_ONLY);
  }
  ~IoCapGuard() {
    if (on) NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
  }
};
// PIN-Eingabe erlauben: Akku mit eingetragener PIN, Super B (Epsilon V2 verlangt immer eine) oder ein Akku, der die
// Kopplung ohne PIN abgelehnt hat (JBD, JK, Daly … mit gesetzter Bluetooth-PIN)
static bool wants_pin_io(const std::string &mac) {
  Lock l;
  Bat *b = find_mac(mac);
  return b && ((!b->pin.empty() && b->model != BMS_JBD && b->model != BMS_CTEK) || b->pin_need || b->model == BMS_SUPERB);
}

// Client vom Akku loesen (unter der Sperre) und erst danach ausserhalb der Sperre trennen/loeschen:
// die Trennmeldung von NimBLE (onDisconnect) braucht dieselbe Sperre.
static NimBLEClient *detach(Bat &b) {
  NimBLEClient *c = b.client;
  b.client = nullptr;
  b.connected = false;
  b.wr = nullptr;
  return c;
}
static void kill(NimBLEClient *c) {
  if (!c) return;
  if (c->isConnected()) c->disconnect();
  NimBLEDevice::deleteClient(c);
}

// Renogy: Name bzw. Hersteller-ID -> Geraeteart. Praefixe und Reihenfolge wie die Renogy-App 1.10.86 ("FindDevice"),
// ergaenzt um IAmTheMitchell/renogy-ble (Hersteller-ID 0xE14C)
static bool starts_any(const std::string &u, std::initializer_list<const char *> l) {
  for (const char *p : l)
    if (u.rfind(p, 0) == 0) return true;
  return false;
}
static BmsModel renogy_detect(const std::string &un, uint16_t mid) {
  // Laderegler / DC-DC-Lader mit eingebautem Bluetooth: Modell lesen (renogy_resolve)
  if (starts_any(un, {"RNGRBC2150DS", "RNGRBC2160DS"})) return BMS_RENOGY_DCC;
  if (starts_any(un, {"RNGRCC", "RNGRCB", "RNGP2830", "RNGREGO23MPPT", "RNGCCM30REGO"})) return BMS_RENOGY_BT;
  // Akku mit eingebautem Bluetooth (Adresse 0xFF, Modell in 0x1402)
  if (starts_any(un, {"RNGUSBATC150", "RNGBGBATT", "RNGBGBATB", "RNGRBP", "RNGPRO12BAT", "RNGPRO125BAT", "RNGPR0125BAT",
                      "RNGTM", "RNGSSL121BAT"}))
    return BMS_RENOGY_PRO;
  if (starts_any(un, {"BTRIL23", "BTRI213", "BTRIC", "BTRIV", "RNGRIU", "RNGRIH", "RNG13ECH1S", "RNG12ECH1S", "RNGINV4835",
                      "RNG13PCH1S", "RNG12PCH1S"}))
    return BMS_RENOGY_INV;
  if (un.rfind("RNGRPS", 0) == 0) return BMS_RENOGY_PS;   // Powerstation "PEX" (typeId 20)
  if (un.rfind("RNGSHUNT500", 0) == 0) return BMS_RENOGY_SHUNT500;
  if (un.rfind("RTMSHUNT", 0) == 0) return BMS_RENOGY_SHUNT;
  if (un.rfind("RNGPRO", 0) == 0) return BMS_RENOGY_PRO;
  if (un.rfind("RNGC", 0) == 0 || mid == 0xE14C) return BMS_RENOGY_PRO;
  if (un.rfind("BT-TH-", 0) == 0) return un.find("BATT", 6) != std::string::npos ? BMS_RENOGY : BMS_RENOGY_BT;
  return BMS_UNKNOWN;
}

// ---------------------------------------------------------------- Bluetooth-Ablauf (Scan-Task von truma.cpp)
#if BMS_SIMARINE_ON || BMS_BTHOME_ON
#include <mbedtls/ccm.h>
#endif
#if BMS_RUUVI_ON || BMS_SWITCHBOT_ON || BMS_BTHOME_ON
// Ruuvi (offizielle Doku "Data formats"): Herstellerdaten 99 04 FORMAT …, Werte Big Endian.
// Format 5 (Tag, 24 Byte): 1-2 °C int16 x 0,005, 3-4 % rF x 0,0025, 5-6 Pa - 50000, 13-14 Batterie (11 Bit, mV - 1600).
// Format 3 (aeltere Firmware, 14 Byte): 1 % rF x 0,5, 2 °C ganzzahlig (Bit 7 = minus), 3 Hundertstel, 4-5 Pa - 50000,
// 12-13 Batterie mV. Format 6 (Ruuvi Air, 20 Byte): wie 5 bis Byte 6, 7-8 PM2,5 x 0,1 µg/m³, 9-10 CO2 ppm.
namespace {   // dateilokal (ODR)
struct RuuviVals {
  float t = NAN, h = NAN, p = NAN, bat = NAN, pm = NAN;
  float acc[3] = {NAN, NAN, NAN};   // g (Format 5, Byte 7-12, mg int16)
  int co2 = -1;
};
}  // namespace
static bool ruuvi_parse(const std::string &md, RuuviVals &r) {
  if (md.size() < 3 || (uint8_t)md[0] != 0x99 || (uint8_t)md[1] != 0x04) return false;
  const uint8_t *d = (const uint8_t *)md.data() + 2;
  size_t n = md.size() - 2;
  auto u16 = [&](int o) -> uint16_t { return (uint16_t)(d[o] << 8 | d[o + 1]); };
  switch (d[0]) {
    case 5:
    case 6:
      if (n < (d[0] == 5 ? 24u : 20u)) return false;
      if (u16(1) != 0x8000) r.t = (int16_t)u16(1) * 0.005f;
      if (u16(3) != 0xFFFF) r.h = u16(3) * 0.0025f;
      if (u16(5) != 0xFFFF) r.p = (u16(5) + 50000) / 100.0f;
      if (d[0] == 5) {
        uint16_t mv = u16(13) >> 5;
        if (mv != 2047) r.bat = (mv + 1600) / 1000.0f;
        for (int k = 0; k < 3; k++)
          if (u16(7 + 2 * k) != 0x8000) r.acc[k] = (int16_t)u16(7 + 2 * k) / 1000.0f;
      } else {
        if (u16(7) != 0xFFFF) r.pm = u16(7) * 0.1f;
        if (u16(9) != 0xFFFF) r.co2 = u16(9);
      }
      return true;
    case 3:
      if (n < 14) return false;
      r.h = d[1] * 0.5f;
      r.t = ((d[2] & 0x7F) + d[3] / 100.0f) * ((d[2] & 0x80) ? -1.0f : 1.0f);
      r.p = (u16(4) + 50000) / 100.0f;
      r.bat = u16(12) / 1000.0f;
      return true;
    default:
      return false;
  }
}
#endif
#if BMS_SWITCHBOT_ON
// SwitchBot Meter ('T'), Meter Plus ('i'), Outdoor Meter ('w'): Dienstdaten 0xFD3D (aeltere Geraete 0x0D00)
//   [0] Typ (Bit 0..6), [2] Batterie % (Bit 0..6), [3] Zehntel °C (Bit 0..3), [4] °C (Bit 7: 1 = plus), [5] % rF (Bit 0..6).
// Neuere Firmware sendet dieselben 3 Byte auch in den Herstellerdaten 0x0969 (nach ID und MAC, Byte 10..12) – die
// kommen schon beim passiven Lauschen, die Dienstdaten (mit Batterie) erst bei aktiver Suche.
static bool sbot_type(uint8_t t) {
  t &= 0x7F;
  return t == 'T' || t == 'i' || t == 'w';
}
static bool sbot_temp(const uint8_t *p, RuuviVals &r) {   // p: 3 Byte wie oben [3..5]
  if ((p[2] & 0x7F) > 100) return false;
  float t = (p[1] & 0x7F) + (p[0] & 0x0F) / 10.0f;
  r.t = (p[1] & 0x80) ? t : -t;
  r.h = p[2] & 0x7F;
  return true;
}
// type_ok: Dienstdaten mit passendem Typ gesehen (sicherer Treffer fuer die Suche)
static bool sbot_parse(const NimBLEAdvertisedDevice *dev, RuuviVals &r, int &batt, bool &type_ok) {
  batt = -1;
  type_ok = false;
  bool got = false;
  for (uint16_t u : {(uint16_t)0xFD3D, (uint16_t)0x0D00}) {
    std::string sd = dev->getServiceData(NimBLEUUID(u));
    if (sd.size() >= 6 && sbot_type((uint8_t)sd[0])) {
      type_ok = true;
      batt = (uint8_t)sd[2] & 0x7F;
      got = sbot_temp((const uint8_t *)sd.data() + 3, r);
      break;
    }
  }
  if (dev->haveManufacturerData()) {
    std::string md = dev->getManufacturerData();
    if (md.size() >= 13 && (uint8_t)md[0] == 0x69 && (uint8_t)md[1] == 0x09) {
      RuuviVals m;
      if (sbot_temp((const uint8_t *)md.data() + 10, m)) {
        r.t = m.t;
        r.h = m.h;
        got = true;
      }
    }
  }
  return got || type_ok;
}
#endif
#if BMS_RUUVI_ON || BMS_SWITCHBOT_ON || BMS_BTHOME_ON
// Werte eines eingerichteten Ruuvi uebernehmen (unter Lock). Neue Version nur bei spuerbarer Aenderung, die Sensoren
// senden etwa jede Sekunde.
static void ruuvi_take(Bat &b, const RuuviVals &v, int rssi) {
  auto moved = [](float a, float b, float d) { return isfinite(a) != isfinite(b) || (isfinite(a) && fabsf(a - b) >= d); };
  bool ch = !b.has || moved(v.t, b.temp, 0.05f) || moved(v.h, b.hum, 0.5f) || moved(v.p, b.press, 0.5f) ||
            moved(v.pm, b.pm25, 0.5f) || v.co2 != b.co2 ||
            moved(v.acc[0], b.acc[0], 0.004f) || moved(v.acc[1], b.acc[1], 0.004f) || moved(v.acc[2], b.acc[2], 0.004f) || !b.last_ms || millis() - b.last_ms > 60000;
  if (!b.has) logf("%s: %.1f °C, %.0f %%, %.0f hPa", b.name.c_str(), v.t, v.h, v.p);
  b.temp = v.t;
  b.hum = v.h;
  b.press = v.p;
  b.volt = v.bat;
  b.pm25 = v.pm;
  b.co2 = v.co2;
  for (int k = 0; k < 3; k++) b.acc[k] = v.acc[k];
  b.rssi = rssi;
  b.has = true;
  b.flags = 0x01;
  b.status = "OK";
  b.last_ms = millis();
  if (ch) s_ver++;
}
#endif

#if BMS_SIMARINE_ON
// Simarine STRx (oeffentliche Spezifikation "STRx BLE advertising" v1.0.0), Werte Little Endian.
// Werbepaket, Dienstdaten ea4a9703-…, 10 Byte: [0..2] Folgenummer, [3..4] Fuellstand in Promille (bzw. verschluesselt),
//   [5..8] Pruefwert (offen: 0), [9] Konfigurationszaehler (Bit 0..3).
// Scan-Antwort, Dienstdaten ea4a96f3-…: [0] Produkt (1 STR1, 2 STR2, 3 STR3), [1..2] Protokoll Haupt/Neben, [3..4] Serien-
//   nummer (letzte 4 Ziffern), [5] Modus (Bit 0..3: 0 aus, 1 hoch, 2 mittel, 3 niedrig, 4 offen), [6..7] Startzaehler,
//   [8..9] Inhalt l (0xFFFF unbekannt), [10] Tankart (0xFF unbekannt).
// Verschluesselt: AES-128-CCM, 2 Byte, Pruefwert 4 Byte, Nonce 13 Byte = Serie LE16, Start LE16, Folge LE24, Konfig, 5x 0;
//   Zusatzdaten 1 Byte = Modus.
static const char *SM_ADV_UUID = "ea4a9703-a497-42a7-a177-f5a0b3214a0e";
static const char *SM_META_UUID = "ea4a96f3-a497-42a7-a177-f5a0b3214a0e";
static bool sm_key(const std::string &hex, uint8_t key[16]) {
  if (hex.size() != 32) return false;
  for (int i = 0; i < 16; i++) {
    unsigned v;
    if (sscanf(hex.c_str() + i * 2, "%2x", &v) != 1) return false;
    key[i] = (uint8_t)v;
  }
  return true;
}
// Werbepaket eines eingerichteten STRx auswerten (unter Lock); meta = Scan-Antwort (leer, wenn nicht dabei)
static void sm_take(Bat &b, const std::string &adv, const std::string &meta, int rssi) {
  const uint8_t *m = (const uint8_t *)meta.data();
  if (meta.size() >= 11) {
    if (m[1] != 1) {   // anderes Protokoll: nicht raten
      b.sm_err = "Unbekannte Protokollversion " + std::to_string(m[1]) + "." + std::to_string(m[2]);
      b.sm_meta = false;
    } else {
      b.sm_prod = m[0];
      b.sm_serial = m[3] | m[4] << 8;
      b.sm_mode = m[5] & 0x0F;
      b.sm_boot = m[6] | m[7] << 8;
      b.sm_cap = m[8] | m[9] << 8;
      b.sm_kind = m[10];
      b.sm_meta = true;
      b.sm_meta_ms = millis();
      if (b.sm_mode >= 1 && b.sm_mode <= 3) b.sm_secure = true;
    }
  }
  if (adv.size() != 10) return;
  const uint8_t *a = (const uint8_t *)adv.data();
  uint8_t cfg = a[9] & 0x0F;
  if (b.sm_cfg != 0xFF && cfg != b.sm_cfg) b.sm_meta = false;   // Einstellungen geaendert: neue Metadaten abwarten
  b.sm_cfg = cfg;
  b.rssi = rssi;
  bool zero_tag = !a[5] && !a[6] && !a[7] && !a[8];
  uint8_t key[16];
  bool has_key = sm_key(b.pin, key);
  uint16_t lvl = 0xFFFF;
  if (zero_tag && (!b.sm_meta || b.sm_mode == 4)) {   // offen
    if (b.sm_secure || has_key) {
      b.sm_err = "Unverschluesselt, obwohl ein Schluessel eingetragen ist – Paket verworfen";
      return;
    }
    lvl = a[3] | a[4] << 8;
  } else {
    if (!has_key) {
      b.sm_err = "Verschluesselt – Schluessel aus der Simarine-App (32 Zeichen) als PIN / Passwort eintragen";
      return;
    }
    if (!b.sm_meta) {
      b.sm_err = "Warte auf Geraetedaten …";
      return;
    }
    uint32_t seq = a[0] | a[1] << 8 | (uint32_t)a[2] << 16;
    uint64_t full = (uint64_t)b.sm_boot << 24 | seq;
    if (b.sm_seen && full <= b.sm_last) return;   // Wiederholung
    uint8_t nonce[13] = {(uint8_t)b.sm_serial, (uint8_t)(b.sm_serial >> 8), (uint8_t)b.sm_boot, (uint8_t)(b.sm_boot >> 8),
                         a[0], a[1], a[2], cfg, 0, 0, 0, 0, 0};
    uint8_t mode = b.sm_mode, plain[2];
    mbedtls_ccm_context c;
    mbedtls_ccm_init(&c);
    int rc = mbedtls_ccm_setkey(&c, MBEDTLS_CIPHER_ID_AES, key, 128);
    if (!rc) rc = mbedtls_ccm_auth_decrypt(&c, 2, nonce, 13, &mode, 1, a + 3, plain, a + 5, 4);
    mbedtls_ccm_free(&c);
    if (rc) {
      b.sm_err = "Schluessel passt nicht";
      return;
    }
    b.sm_seen = true;
    b.sm_last = full;
    lvl = plain[0] | plain[1] << 8;
  }
  if (lvl > 1000) {
    b.sm_err = "Kein gueltiger Fuellstand";
    return;
  }
  bool ch = !b.has || lvl != b.sm_permille || !b.last_ms || millis() - b.last_ms > 60000;
  if (!b.has) logf("%s: Fuellstand %.1f %%", b.name.c_str(), lvl / 10.0f);
  b.sm_permille = lvl;
  b.sm_err.clear();
  b.has = true;
  b.flags = 0x01;
  b.status = "OK";
  b.last_ms = millis();
  if (ch) s_ver++;
}
#endif

#if BMS_LIONTRON_ON
// Liontron EKOcast: Herstellerdaten 11 02 (Telink 0x0211, LE) + 27 Byte, Werte Big Endian. Index p[] ohne die ID
// (Liontron-Doku zaehlt mit ID: dort +2). Bedeutung von Schutz-, FET- und Skalierungsbits aus der Liontron-Android-App
// 1.6 (nur Protokollwissen, docs/protokolle/liontron_ekocast.md):
//   p[2..3] Schutzbits wie JBD (Bit 0 Zelle zu hoch, 1 Zelle zu tief, 2 Pack zu hoch, 3 Pack zu tief, 4/6 zu warm,
//   5/7 zu kalt, 8 Ueberstrom Laden, 9 Ueberstrom Entladen, 12 Sperre); Bit 14 = eigene PIN gesetzt (kein Schutzbit);
//   p[4..5] Spannung: obere 13 Bit x 0,01 V, untere 2 Bit FET (Bit 0 Laden, Bit 1 Entladen erlaubt);
//   p[6..7] Strom (roh - 32767) x 0,01 A; p[8..9] Rest-Ah x 0,01; p[10..11] Nenn-Ah x 0,01 – Strom und beide
//   Kapazitaeten x 10, wenn p[15] Bit 0 und 1 gesetzt sind; p[12] Bit 1..7 SoC %; Temperatur 6 Bit (p[12] Bit 0 oben,
//   p[13] Bit 3..7) x 2 - 30 °C – laut Liontron im Funk FEST, daher nicht angezeigt; p[13] Bit 0..2 Zellen - 1;
//   Zyklen p[14] << 6 | p[15] >> 2; p[17..24] Zellen je (roh x 10 + 1500) mV; p[25] BMS-Version; p[26] Bit 0..3
//   ADV-Version, Bit 4..6 Chip-Typ. Dienstdaten 0x262A: Firmware (Buchstabe, Haupt-, Unterversion; „B“ = noch die
//   Grund-Firmware ohne EKOcast). Neuere Firmware sendet zusaetzlich BLE5-Rahmen (>= 60 Byte, p[0] = 0x01) mit anderem
//   Aufbau – undokumentiert, wird ignoriert (auch von Liontron selbst).
namespace {   // dateilokal (ODR)
struct LtVals {
  float v = NAN, a = NAN, rem = NAN, cap = NAN, ntc = NAN;
  int soc = -1, cells = 0, cycles = -1, fet = -1, lock = -1, ver = -1, chip = -1;
  bool x10 = false;
  uint16_t cell_mv[8] = {0};
};
}  // namespace
// 1 = gueltig, 0 = keine Liontron-Werte, -1 = BLE5-Rahmen (Liontron, aber nicht lesbar)
static int lt_parse(const std::string &md, LtVals &o) {
  if (md.size() < 2 || (uint8_t)md[0] != 0x11 || (uint8_t)md[1] != 0x02) return 0;
  const uint8_t *p = (const uint8_t *)md.data() + 2;
  size_t n = md.size() - 2;
  if (n >= 60 && p[0] == 0x01) return -1;
  if (n < 27) return 0;
  uint16_t vr = p[4] << 8 | p[5];
  o.v = (vr >> 3) / 100.0f;
  o.fet = p[5] & 0x03;
  o.x10 = (p[15] & 0x03) == 0x03;   // grosse Akkus: Strom und Kapazitaeten in 0,1 statt 0,01
  float k = o.x10 ? 10.0f : 1.0f;
  o.a = ((int32_t)(p[6] << 8 | p[7]) - 32767) / 100.0f * k;
  o.rem = (p[8] << 8 | p[9]) / 100.0f * k;
  o.cap = (p[10] << 8 | p[11]) / 100.0f * k;
  o.soc = p[12] >> 1;
  o.ntc = (((p[13] & 0xF8) >> 3) | ((p[12] & 0x01) << 5)) * 2 - 30;
  o.cells = (p[13] & 0x07) + 1;
  o.cycles = p[14] << 6 | p[15] >> 2;
  o.lock = p[2] << 8 | p[3];
  o.ver = p[25];
  o.chip = (p[26] >> 4) & 0x07;
  for (int i = 0; i < o.cells; i++) o.cell_mv[i] = p[17 + i] * 10 + 1500;
  // Telink-ID teilen sich viele Geraete: nur plausible Akku-Werte gelten
  if (o.soc > 100 || o.v < 2.0f || o.v > 70.0f) return 0;
  float per_cell = o.v / o.cells;
  if (per_cell < 2.0f || per_cell > 4.0f) return 0;
  return 1;
}
static std::string lt_hex(const std::string &md) {
  std::string s;
  char h[4];
  for (size_t i = 0; i < md.size(); i++) {
    snprintf(h, sizeof(h), "%02X", (uint8_t)md[i]);
    s += h;
  }
  return s;
}
// Schutzbits als Text fuers Protokoll (wie die Liontron-App)
static std::string lt_prot_text(int prot) {
  static const struct { uint16_t bit; const char *t; } P[] = {
      {0x0001, "Zelle zu hoch (Ausgleich)"}, {0x0002, "Zelle zu tief"}, {0x0004, "Akku zu hoch"},
      {0x0008, "Akku zu tief"}, {0x0050, "zu warm"}, {0x00A0, "zu kalt"}, {0x0100, "Ueberstrom Laden"},
      {0x0200, "Ueberstrom Entladen"}, {0x1000, "gesperrt"}};
  std::string s;
  for (auto &e : P)
    if (prot & e.bit) s += (s.empty() ? "" : ", ") + std::string(e.t);
  int rest = prot & ~0x13FF;
  if (rest) {
    char h[16];
    snprintf(h, sizeof(h), "0x%04X", rest);
    s += (s.empty() ? "" : ", ") + std::string(h);
  }
  return s.empty() ? "keine" : s;
}
// Werte eines eingerichteten Liontron uebernehmen (unter Lock). Der Akku sendet mehrmals je Sekunde: neue Version nur
// bei spuerbarer Aenderung oder nach einer Minute. fw = Dienstdaten 0x262A (Firmware), leer wenn nicht gesendet.
static void lt_take(Bat &b, const LtVals &v, const std::string &md, int rssi, const std::string &fw) {
  int prot = v.lock & 0x3FFF;   // Bit 14 = eigene PIN gesetzt, kein Schutzbit
  if (!b.has || v.fet != b.lt_fet || v.lock != b.lt_lock) {   // bei Aenderung ins Protokoll
    logf("%s: %.2f V %.2f A %d %% %.1f/%.1f Ah%s, %d Zellen, %d Zyklen, Laden %s, Entladen %s, Schutz: %s, PIN %s, "
         "BMS %d, Chip %d, Funk-Temp. %.0f °C",
         b.name.c_str(), v.v, v.a, v.soc, v.rem, v.cap, v.x10 ? " (x10)" : "", v.cells, v.cycles,
         (v.fet & 1) ? "an" : "aus", (v.fet & 2) ? "an" : "aus", lt_prot_text(prot).c_str(),
         (v.lock & 0x4000) ? "eigene" : "ab Werk", v.ver, v.chip, v.ntc);
    if (fw.size() >= 3)
      logf("%s: Firmware %c %d.%d%s", b.name.c_str(), isprint((uint8_t)fw[0]) ? fw[0] : '?', (uint8_t)fw[1],
           (uint8_t)fw[2], fw[0] == 'B' ? " (Grund-Firmware – laut Liontron mit LIONFlash neu aufspielen)" : "");
    logf("%s: roh %s", b.name.c_str(), lt_hex(md).c_str());
  }
  bool ch = !b.has || v.soc != b.soc || !isfinite(b.volt) || fabsf(v.v - b.volt) >= 0.01f || !isfinite(b.amp) ||
            fabsf(v.a - b.amp) >= 0.05f || v.fet != b.lt_fet || (uint32_t)prot != b.alarms || !b.last_ms ||
            millis() - b.last_ms > 60000;
  b.volt = v.v;
  b.amp = v.a;
  b.soc = v.soc;
  b.cap_ah = (int)lroundf(v.cap);
  b.cycles = v.cycles;
  b.temp = NAN;   // Funk-Temperatur ist laut Liontron fest, kein Messwert
  b.cell_mv.assign(v.cell_mv, v.cell_mv + v.cells);
  b.lt_fet = v.fet;
  b.lt_lock = v.lock;
  b.alarms = (uint32_t)prot;
  b.ttg = -1;
  if (isfinite(v.rem) && v.a <= -0.5f) b.ttg = (int32_t)(v.rem / -v.a * 3600.0f);
  // gemeinsame Flags: ok, entlaedt, laedt, niedrig, Laden erlaubt, Entladen erlaubt. Bit 0 (Zelle zu hoch) zeigt die
  // Liontron-App nicht als Fehler – es tritt beim Ausgleichen voller Zellen auf.
  b.flags = ((prot & ~0x0001) ? 0 : 0x01) | (v.a < -0.2f ? 0x02 : 0) | (v.a > 0.2f ? 0x04 : 0) |
            (v.soc <= 10 ? 0x08 : 0) | ((v.fet & 1) ? 0x10 : 0) | ((v.fet & 2) ? 0x20 : 0);
  b.rssi = rssi;
  b.has = true;
  b.status = "OK";
  b.last_ms = millis();
  if (ch) s_ver++;
}
#endif

#if WITH_CAN && BMS_CANBAT_ON
// Akku am CAN-Bus, Wechselrichter-Protokoll (Pylontech/SMA, 11-Bit-Kennungen, Little Endian):
//   0x351 Ladespannung 0,1 V, Ladestrom 0,1 A, Entladestrom 0,1 A, Entladespannung 0,1 V (Grenzen)
//   0x355 SoC %, SoH %;  0x356 Spannung 0,01 V, Strom 0,1 A (+ laden), Temperatur 0,1 °C
//   0x359 Pylontech: [0..1] Schutz (abgeschaltet), [2..3] Warnungen;  0x35A SMA: [0..3] Alarme, [4..7] Warnungen,
//         je 2 Bit (01 = aktiv);  0x35C [0] Bit 7 Laden erlaubt, Bit 6 Entladen erlaubt;  0x35E Hersteller (ASCII)
// Laeuft im CAN-Task: kurz halten. Nachrichten kommen etwa jede Sekunde.
static uint32_t s_cb_seen_ms = 0;   // letzte Akku-Nachricht (0x355/0x356) – fuer die Suche
static std::string s_cb_maker;      // 0x35E
static uint16_t le16u(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }   // le16s gibt es schon (oben)

static void cb_found() {   // waehrend der Suche: Akku am CAN-Bus anbieten (unter Lock)
  for (auto &f : s_found)
    if (f.mac == BMS_CAN_KEY) return;
  if (s_found.size() >= 12) return;
  BmsFound f;
  f.mac = BMS_CAN_KEY;
  f.name = s_cb_maker.empty() ? std::string("Akku am CAN-Bus") : s_cb_maker;
  f.model = BMS_CANBAT;
  f.service = true;   // eindeutig
  f.configured = find_mac(BMS_CAN_KEY) != nullptr;
  s_found.push_back(f);
  s_ver++;
  logf("Gefunden: Akku am CAN-Bus%s%s", s_cb_maker.empty() ? "" : " – ", s_cb_maker.c_str());
}

static void cb_frame(const CanFrame &f) {
  if (f.ext || f.rtr || f.len < 2) return;
  const uint8_t *d = f.data;
  Lock l;
  if (f.id == 0x35E) {
    std::string m;
    for (int i = 0; i < f.len && d[i]; i++)
      if (d[i] >= 0x20 && d[i] < 0x7F) m += (char)d[i];
    while (!m.empty() && m.back() == ' ') m.pop_back();
    s_cb_maker = m;
  }
  if (f.id == 0x355 || f.id == 0x356) {
    s_cb_seen_ms = millis() | 1;
    if (s_disc_until) cb_found();
  }
  Bat *b = find_mac(BMS_CAN_KEY);
  if (!b || b->remove || b->model != BMS_CANBAT) return;
  bool ch = false;
  switch (f.id) {
    case 0x351:
      if (f.len < 8) return;
      b->lim_cv = le16u(d) / 10.0f;
      b->lim_cc = le16s(d + 2) / 10.0f;
      b->lim_dc = le16s(d + 4) / 10.0f;
      b->lim_dv = le16u(d + 6) / 10.0f;
      return;
    case 0x355: {
      if (f.len < 4) return;
      int soc = le16u(d), soh = le16u(d + 2);
      if (soc > 100) return;
      ch = soc != b->soc;
      b->soc = soc;
      b->soh = soh <= 100 ? soh : -1;
      b->cb_seen |= 0x01;
      break;
    }
    case 0x356: {
      if (f.len < 6) return;
      float v = le16s(d) / 100.0f, a = le16s(d + 2) / 10.0f, t = le16s(d + 4) / 10.0f;
      ch = !isfinite(b->volt) || fabsf(v - b->volt) >= 0.01f || !isfinite(b->amp) || fabsf(a - b->amp) >= 0.1f;
      b->volt = v;
      b->amp = a;
      b->temp = t > -60 && t < 120 ? t : NAN;
      b->cb_seen |= 0x02;
      break;
    }
    case 0x359:
      if (f.len < 4) return;
      b->cb_a359 = (uint32_t)d[0] | (uint32_t)d[1] << 8 | (uint32_t)d[2] << 16 | (uint32_t)d[3] << 24;
      b->cb_seen |= 0x04;
      break;
    case 0x35A:
      if (f.len < 4) return;
      b->cb_a35a = ((uint32_t)d[0] | (uint32_t)d[1] << 8 | (uint32_t)d[2] << 16 | (uint32_t)d[3] << 24) & 0x55555555u;
      b->cb_seen |= 0x08;
      break;
    case 0x35C:
      b->chg_on = d[0] & 0x80;
      b->dis_on = d[0] & 0x40;
      b->cb_seen |= 0x10;
      break;
    case 0x35E:
      if (!s_cb_maker.empty()) b->model_text = "Akku am CAN-Bus (" + s_cb_maker + ")";
      return;
    default:
      return;
  }
  if ((b->cb_seen & 0x03) != 0x03) return;   // erst mit Ladezustand und Spannung/Strom
  bool first = !b->has;
  // Schutz (0x359 Byte 0..1) bzw. SMA-Alarm (0x35A) = Akku hat abgeschaltet; Warnungen nur als Alarmcode
  bool prot = (b->cb_a359 & 0xFFFF) || b->cb_a35a;
  uint32_t alarms = b->cb_a359 ? b->cb_a359 : b->cb_a35a;
  ch |= first || alarms != b->alarms || !b->last_ms || millis() - b->last_ms > 60000;
  b->alarms = alarms;
  float a = b->amp;
  b->flags = (prot ? 0 : 0x01) | (a < -0.2f ? 0x02 : 0) | (a > 0.2f ? 0x04 : 0) | (b->soc <= 10 ? 0x08 : 0) |
             (b->chg_on ? 0x10 : 0) | (b->dis_on ? 0x20 : 0);
  b->has = true;
  b->status = "OK";
  b->last_ms = millis();
  if (first)
    logf("%s: %d %% %.2f V %.1f A %.1f °C (CAN%s%s)", b->name.c_str(), b->soc, b->volt, b->amp, b->temp,
         s_cb_maker.empty() ? "" : ", ", s_cb_maker.c_str());
  if (ch) s_ver++;
}

// Suche unter Akkus: CAN mit 500 kbit/s und nur mithoeren einschalten (wie die Suche Bluetooth einschaltet)
static void cb_discovery() {
  if (!can_available()) return;
  CanConfig c = can_config();
  CanStatus st = can_status();
  if (!c.on && (c.tx < 0 || c.rx < 0)) return;   // kein CAN-Anschluss eingetragen: nur Bluetooth suchen
  if (!c.on && st.usb_shared) {   // 7"/7B: CAN wuerde USB trennen – nur bewusst in den Einstellungen einschalten
    logf("CAN ist aus – für Akkus am CAN-Bus in den Einstellungen einschalten (Buchse „USB“ dann aus, Flashen über „UART“)");
    return;
  }
  if (!c.on) {
    c.on = true;
    c.bitrate = 500000;
    c.listen_only = !c.inv_reply;   // „Panel antwortet“ bleibt, wie in der Weboberflaeche eingestellt
    can_set_config(c);
    logf(c.inv_reply ? "CAN eingeschaltet (500 kbit/s, Panel antwortet wie ein Wechselrichter) – für Akkus am CAN-Bus"
                     : "CAN eingeschaltet (500 kbit/s, nur mithören) – für Akkus am CAN-Bus");
  } else if (c.bitrate != 500000) {
    logf("CAN läuft mit %lu kbit/s – Akkus mit Pylontech-Protokoll senden mit 500 kbit/s",
         (unsigned long)(c.bitrate / 1000));
  }
  Lock l;
  if (s_cb_seen_ms && millis() - s_cb_seen_ms < 10000) cb_found();
}
#endif

#if WITH_RS485 && BMS_RS485_ON
// Akku am RS485-Kabel: rs485.cpp fragt ab (Modus "Akku (BMS)", ein Akku je Anschluss) und liefert hier die Werte.
// Waehrend der Suche erscheint der Akku in der Fundliste, eingerichtet wird er wie ein Bluetooth-Akku.
static uint32_t s_rw_seen_ms[RS485_BUSES] = {};   // letzte gueltige Antwort je Anschluss
static uint8_t s_rw_proto[RS485_BUSES] = {};

static std::string rw_key(int bus) {
  char k[24];
  snprintf(k, sizeof(k), BMS_RS485_KEY_FMT, bus + 1);
  return k;
}

static void rw_found(int bus) {   // waehrend der Suche anbieten (unter Lock)
  std::string key = rw_key(bus);
  for (auto &f : s_found)
    if (f.mac == key) return;
  if (s_found.size() >= 12) return;
  BmsFound f;
  f.mac = key;
  char n[48];
  snprintf(n, sizeof(n), "%s an RS485 %d", bms_wire_name(s_rw_proto[bus]), bus + 1);
  f.name = n;
  f.model = BMS_RS485;
  f.service = true;   // eindeutig
  f.configured = find_mac(key) != nullptr;
  s_found.push_back(f);
  s_ver++;
  logf("Gefunden: %s", n);
}

static void rw_discovery() {
  Lock l;
  for (int bus = 0; bus < RS485_BUSES; bus++)
    if (s_rw_seen_ms[bus] && millis() - s_rw_seen_ms[bus] < 20000) rw_found(bus);
}

void bms_wire_feed(int bus, uint8_t proto, const BmsWireVals &v) {
  if (!s_mtx || bus < 0 || bus >= RS485_BUSES) return;
  Lock l;
  s_rw_seen_ms[bus] = millis() | 1;
  s_rw_proto[bus] = proto;
  if (s_disc_until) rw_found(bus);
  Bat *b = find_mac(rw_key(bus));
  if (!b || b->remove || b->model != BMS_RS485) return;
  bool first = !b->has;
  b->model_text = std::string("Akku an RS485 (") + bms_wire_name(proto) + ")";
  if (v.soc >= 0) b->soc = v.soc;
  b->volt = v.volt;
  b->amp = v.amp;
  if (isfinite(v.temp)) b->temp = v.temp;
  if (v.cycles >= 0) b->cycles = v.cycles;
  if (v.cap_ah > 0) b->cap_ah = v.cap_ah;
  if (!v.cells_mv.empty()) b->cell_mv = v.cells_mv;
  b->alarms = v.alarms;
  b->chg_on = v.chg_on;
  b->dis_on = v.dis_on;
  float a = b->amp;
  int soc = b->soc;
  b->ttg = -1;
  if (isfinite(a) && a <= -0.5f) {
    float rem = isfinite(v.rem_ah) && v.rem_ah > 0 ? v.rem_ah : b->cap_ah > 0 && soc >= 0 ? soc / 100.0f * b->cap_ah : NAN;
    if (isfinite(rem)) b->ttg = (int32_t)(rem / -a * 3600.0f);
  }
  b->flags = (b->alarms ? 0 : 0x01) | (a < -0.2f ? 0x02 : 0) | (a > 0.2f ? 0x04 : 0) | (soc >= 0 && soc <= 10 ? 0x08 : 0) |
             (b->chg_on ? 0x10 : 0) | (b->dis_on ? 0x20 : 0);
  b->has = true;
  b->last_ms = millis();
  b->status = "OK";
  if (first)
    logf("%s: %d %% %.2f V %.2f A %.1f °C, %u Zellen (RS485 %d, %s)", b->name.c_str(), b->soc, b->volt, b->amp, b->temp,
         (unsigned)b->cell_mv.size(), bus + 1, bms_wire_name(proto));
  s_ver++;
}
#endif

#if WITH_NBUS && BMS_NBUS_ON
// Büttner / Dometic am N-BUS-Kabel (LIN 19200, passiv mithören). nbus.cpp liefert je Diagnose-Rahmen das Gerät (NAD),
// die Messgröße (reg) und 4 Wertbytes; die Codes sind dieselben wie beim Bluetooth-Gateway, darum wertet bu_apply85
// beide Wege aus. v1: nur der erste TEMPRA-Aufbauakku (NAD 0x85); mehrere Akkus am selben Bus sind offen (siehe Doku/Wiki).
static uint32_t s_nb_seen_ms = 0;   // letzte Akku-Antwort (NAD 0x85) – für die Suche

static void nb_found() {   // während der Suche: Akku am N-BUS anbieten (unter Lock)
  for (auto &f : s_found)
    if (f.mac == BMS_NBUS_KEY) return;
  if (s_found.size() >= 12) return;
  BmsFound f;
  f.mac = BMS_NBUS_KEY;
  f.name = "Büttner-Akku am N-BUS";
  f.model = BMS_NBUS;
  f.service = true;   // eindeutig
  f.configured = find_mac(BMS_NBUS_KEY) != nullptr;
  s_found.push_back(f);
  s_ver++;
  logf("Gefunden: Büttner-Akku am N-BUS-Kabel");
}

static void nb_discovery() {
  Lock l;
  if (s_nb_seen_ms && millis() - s_nb_seen_ms < 20000) nb_found();
}

// Ein Diagnose-Rahmen vom N-BUS-Kabel. Läuft im N-BUS-Task: kurz halten.
static void nb_frame(uint8_t nad, uint8_t reg, const uint8_t *v4) {
  if (nad != 0x85) return;   // nur der TEMPRA-Aufbauakku (Solar 0x81 usw. hier nicht ausgewertet)
  if (!s_mtx) return;
  Lock l;
  s_nb_seen_ms = millis() | 1;
  if (s_disc_until) nb_found();
  Bat *b = find_mac(BMS_NBUS_KEY);
  if (!b || b->remove || b->model != BMS_NBUS) return;
  bool first = !b->has;
  b->model_text = "Büttner / Dometic (N-BUS-Kabel)";
  bu_apply85(b, reg, v4);
  if (!isfinite(b->volt)) return;   // erst mit Spannung als „verbunden“ zählen
  float a = b->amp;
  int soc = b->soc;
  b->flags = (b->alarms ? 0 : 0x01) | (isfinite(a) && a < -0.2f ? 0x02 : 0) | (isfinite(a) && a > 0.2f ? 0x04 : 0) |
             (soc >= 0 && soc <= 10 ? 0x08 : 0);
  b->has = true;
  b->last_ms = millis();
  b->status = "OK";
  if (first) logf("%s: %d %% %.2f V %.2f A (N-BUS-Kabel)", b->name.c_str(), b->soc, b->volt, b->amp);
  s_ver++;
}
#endif

#if BMS_CTEK_ON
// CTEK Battery Sense (12-V-Batteriewächter): kurz verbinden, freischalten, Spannung + Temperatur lesen, trennen (polled).
// Protokollwissen und der feste Freischalt-Salt stammen aus dtech77pl/esphome-ctek-battery-sense (MIT) und
// Danw33/py-ctek-battery-sense (Apache-2.0) – eigene Umsetzung, kein Code übernommen. Nur LESEN.
static const NimBLEUUID CTEK_SVC("812ca8ed-a177-4d74-aefa-70098c5416af");
static const NimBLEUUID CTEK_UNLOCK("a1d67c01-fe3f-01bf-7d49-7dbdc43b02a6");
static const NimBLEUUID CTEK_VOLT("631994f8-fd2e-48bf-af8f-e86320e17d94");
static const NimBLEUUID CTEK_TEMP("b5634099-97c4-4f37-adf3-771246e77754");

// Aufkleber-Code auf 16 Zeichen bringen: Leerzeichen weg, Großbuchstaben; die 11-stellige Sender-ID bekommt das
// Produkt-Präfix "40149" vorangestellt (dtech77pl / py-ctek). Liefert "" bei unpassender Länge.
static std::string ctek_code(const std::string &pin) {
  std::string s;
  for (char ch : pin)
    if (!isspace((unsigned char)ch)) s += (char)toupper((unsigned char)ch);
  if (s.size() == 11) s = "40149" + s;
  return s.size() == 16 ? s : std::string();
}

static bool ctek_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *svc = c->getService(CTEK_SVC);
  if (!svc) { logf("%s: CTEK-Dienst fehlt – anderes Gerät?", b.name.c_str()); return false; }
  NimBLERemoteCharacteristic *unlock = svc->getCharacteristic(CTEK_UNLOCK);
  if (!unlock) { logf("%s: CTEK-Freischalt-Merkmal fehlt", b.name.c_str()); return false; }
  std::string code = ctek_code(b.pin);
  if (code.empty()) {
    Lock l;
    if (Bat *bb = find_mac(b.mac)) bb->status = "Aufkleber-Code (11 oder 16 Zeichen) ins Feld PIN eintragen";
    logf("%s: CTEK-Code fehlt/ungültig – Aufkleber-Code (11 oder 16 Zeichen) ins Feld PIN", b.name.c_str());
    return false;
  }
  // Freischalt-Wert: MD5(Salt + Code-ASCII) -> 16 rohe Bytes auf das Unlock-Merkmal (mit Bestätigung).
  static const uint8_t SALT[16] = {0xE1, 0xDA, 0x71, 0x95, 0xEC, 0xED, 0x40, 0xE4,
                                   0xBC, 0x16, 0x55, 0x9E, 0x9D, 0xE7, 0x3B, 0xA4};
  uint8_t buf[32], md[16];
  memcpy(buf, SALT, 16);
  memcpy(buf + 16, code.data(), 16);
  mbedtls_md5(buf, 32, md);
  if (!unlock->writeValue(md, 16, true)) { logf("%s: CTEK-Freischaltung nicht schreibbar", b.name.c_str()); return false; }
  vTaskDelay(pdMS_TO_TICKS(600));
  // Erst jetzt koppeln (Just Works) – ohne Verschlüsselung liefern die Lese-Merkmale nur Fehler.
  if (!c->getConnInfo().isEncrypted() && !c->secureConnection()) {
    int e = c->getLastError();
    logf("%s: CTEK-Kopplung fehlgeschlagen, Fehler %d (%s)", b.name.c_str(), e, NimBLEUtils::returnCodeToString(e));
    Lock l;
    if (Bat *bb = find_mac(b.mac)) bb->status = "Kopplung fehlgeschlagen – Code prüfen";
    return false;
  }
  vTaskDelay(pdMS_TO_TICKS(300));
  float volt = NAN, temp = NAN;
  if (NimBLERemoteCharacteristic *cv = svc->getCharacteristic(CTEK_VOLT))
    if (cv->canRead()) {
      NimBLEAttValue v = cv->readValue();
      const uint8_t *p = v.data();
      if (v.length() >= 2) volt = ((uint16_t)p[0] | (uint16_t)p[1] << 8) / 2048.0f;   // 2 B LE / 2048 = V
    }
  if (NimBLERemoteCharacteristic *ct = svc->getCharacteristic(CTEK_TEMP))
    if (ct->canRead()) {
      NimBLEAttValue v = ct->readValue();
      if (v.length() >= 1) temp = (int8_t)v.data()[0] / 2.0f;   // 1 B signed / 2 = °C
    }
  if (!isfinite(volt)) { logf("%s: CTEK liefert keine Spannung", b.name.c_str()); return false; }
  // Diese drei Felder propagiert der Copy-back nach dem Connect. wr nur setzen, damit die Poll-Schleife das Gerät
  // aufgreift und die AfterPoll-Logik es wieder trennt (polled) – geschrieben wird darauf nie; next_poll sofort fällig.
  b.model_text = "CTEK Battery Sense";
  b.wr = unlock;
  b.next_poll = millis();
  Lock l;
  Bat *bb = find_mac(b.mac);
  if (!bb) return false;
  bool first = !bb->has;
  bb->volt = volt;
  if (isfinite(temp)) bb->temp = temp;
  // Ladezustand grob aus der Spannung (lineare OCV-Kurve der App: 11,55 V ~ 0 %, 12,83 V ~ 100 %) – nur Schätzung.
  int soc = (int)lroundf((volt - 11.55f) * 78.0f);
  bb->soc = soc < 0 ? 0 : soc > 100 ? 100 : soc;
  bb->flags = 0x01 | (bb->soc <= 10 ? 0x08 : 0);
  bb->has = true;
  bb->status = "OK";
  bb->last_ms = millis();
  if (first) logf("%s: %.2f V %.1f °C, ~%d %% (CTEK)", bb->name.c_str(), bb->volt, bb->temp, bb->soc);
  s_ver++;
  return true;
}
#endif

#if BMS_INTACT_ON
// intAct Battery-Guard GL10 (BETA, an keinem Geraet getestet). Reiner Spannungssender: SIG-Dienst 1814 (Running Speed
// and Cadence), Merkmal 2A53 (Notify). Byte 1-2 = Spannung in mV (Little Endian), Byte 0 = Flags (ignoriert).
// Nur Notify abonnieren; die Abfrage liest den letzten Wert aus b->rx. EIGENE Umsetzung aus dem App-Protokollwissen.
static bool intact_connect(Bat &b, NimBLEClient *c) {
  std::string mac = b.mac;
  NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0x1814));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0x2A53)) : nullptr;
  if (!nt || !(nt->canNotify() || nt->canIndicate()) ||
      !nt->subscribe(nt->canNotify(), [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true)) {
    Lock l;
    if (Bat *bb = find_mac(mac)) bb->status = "Kein 1814/2A53-Notify-Kanal";
    logf("%s: intAct – Dienst 1814 / Merkmal 2A53 fehlt", b.name.c_str());
    return false;
  }
  b.wr = nt;   // nur damit die Poll-Schleife das Geraet aufgreift; geschrieben wird nie
  b.next_poll = millis();
  b.model_text = "intAct Battery-Guard";
  logf("%s: intAct Battery-Guard verbunden (1814/2A53)", b.name.c_str());
  return true;
}
#endif

#if BMS_ECTIVE_ON
// ECTIVE / Olys / Antarion Solar (BETA, an keinem Gerät getestet). Transport aus der App com.xuaya.olyssolar
// dekompiliert (jadx): serielles BLE-Profil Dienst 0x18F0, Notify 0x2AF0, Schreiben 0x2AF1. Notify abonnieren,
// Schreibkanal merken. Die Abfrage (bms_poll_now) schreibt "OK" an 2AF1; der Regler streamt daraufhin einen
// 39-stelligen ASCII-Dezimalrahmen (20+19 Zeichen) – EIGENE Umsetzung aus dem Protokollwissen (kein fremder Code).
static bool ective_connect(Bat &b, NimBLEClient *c) {
  std::string mac = b.mac;
  NimBLERemoteService *svc = c->getService(NimBLEUUID((uint16_t)0x18F0));
  NimBLERemoteCharacteristic *nt = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0x2AF0)) : nullptr;
  NimBLERemoteCharacteristic *wr = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)0x2AF1)) : nullptr;
  if (!nt || !(nt->canNotify() || nt->canIndicate()) ||
      !nt->subscribe(nt->canNotify(), [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true)) {
    Lock l;
    if (Bat *bb = find_mac(mac)) bb->status = "Kein 18F0/2AF0-Notify-Kanal";
    logf("%s: ECTIVE – Dienst 18F0 / Merkmal 2AF0 fehlt", b.name.c_str());
    return false;
  }
  b.wr = wr;             // propagiert per Copy-back; Poll-Schleife greift das Gerät auf, AfterPoll trennt wieder
  b.next_poll = millis();
  b.model_text = "ECTIVE / Olys / Antarion Solar";
  logf("%s: ECTIVE verbunden (18F0/2AF0), Schreibkanal %s", b.name.c_str(), wr ? "2AF1" : "fehlt");
  return true;
}
#endif

#if BMS_TBS_ON
// Enerdrive ePRO / TBS Dashboard, Weg B (QuickLink ueber den Dongle, BETA, an keinem Geraet getestet):
// Dienst 65333333-A115-11E2-9E9A-0800200CA100, Merkmale …CA101/…CA102 (welches schreibt und welches meldet, ist
// offen -> alle Notify/Indicate abonnieren, Schreibkanal = ein canWrite-Merkmal, bevorzugt …CA101). Die Abfrage
// (bms_poll_now) sendet NAME-Request + "alles senden" und wertet die Live-PGNs aus (tbsq, eigene Umsetzung).
// Weg A (TBS Omnicharge Solar) ist der Renogy-Modbus-Weg -> als „Renogy Laderegler" von Hand hinzufügen.
static NimBLEUUID tbs_uuid(uint8_t last) {   // 65333333-a115-11e2-9e9a-0800200ca1xx
  char s[37];
  snprintf(s, sizeof(s), "65333333-a115-11e2-9e9a-0800200ca1%02x", last);
  return NimBLEUUID(s);
}

// QuickLink (J1939-artig) – EIGENE Umsetzung aus dem Protokollwissen (dekompilierte App, nur privat abgelegt):
// Rahmen AA | esc(SRC DST PGNlo PGNhi LEN DATA… CHK) | 99; Escape A9 (naechstes Byte XOR 0x20); PGN 16 Bit LE,
// Werte >= 0xF000 auf Datenseite 1 (+0x10000); CHK = Zweierkomplement der 8-Bit-Summe SRC..DATA (Summe inkl. CHK = 0).
// NUR LESEN: NAME-Request + "alles senden"; KEINE Reset/Installer-Lock/Schreib-Befehle (Sicherheitsregel).
namespace tbsq {
static const uint8_t QL_START = 0xAA, QL_END = 0x99, QL_ESC = 0xA9, QL_EXOR = 0x20, QL_SRC = 0xFD;
static size_t encode(uint8_t dst, uint32_t pgn, const uint8_t *data, uint8_t n, uint8_t *out) {
  uint8_t raw[6 + 16];
  if (n > 16) return 0;
  raw[0] = QL_SRC; raw[1] = dst; raw[2] = pgn & 0xFF; raw[3] = (pgn >> 8) & 0xFF; raw[4] = n;
  for (uint8_t i = 0; i < n; i++) raw[5 + i] = data[i];
  uint8_t sum = 0;
  for (size_t i = 0; i < 5u + n; i++) sum += raw[i];
  raw[5 + n] = (uint8_t)(0u - sum);
  size_t o = 0;
  out[o++] = QL_START;
  for (size_t i = 0; i < 6u + n; i++) {
    uint8_t b = raw[i];
    if (b == QL_START || b == QL_END || b == QL_ESC) { out[o++] = QL_ESC; out[o++] = (uint8_t)(b ^ QL_EXOR); }
    else out[o++] = b;
  }
  out[o++] = QL_END;
  return o;
}
static size_t nameReq(uint8_t *o) { const uint8_t d[3] = {0x00, 0xEE, 0x00}; return encode(0, 59904, d, 3, o); }
static size_t sendAllNew(uint8_t *o) { return encode(0, 61184, nullptr, 0, o); }
static size_t sendAllOld(uint8_t *o) {
  const uint8_t ff[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  return encode(0, 126979, ff, 8, o);
}
struct Bank { bool valid = false; float v = NAN, a = NAN, temp = NAN, soc = NAN, soh = NAN; uint16_t cap = 0, trem = 0xFFFF; };
struct Dev { Bank bank[3]; uint16_t devid = 0; uint8_t errc = 0, err[16] = {0}; int frames = 0; };
static inline uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static inline uint32_t le24(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16); }
static void applyFrame(uint32_t pgn, const uint8_t *x, uint8_t len, Dev &d) {
  if (pgn >= 127000 && pgn < 127030 && len >= 8) {   // Bank 1..3 (je +10)
    int b = (int)((pgn - 127000) / 10), k = (int)((pgn - 127000) % 10);
    if (b < 0 || b > 2) return;
    Bank &B = d.bank[b];
    if (k == 0) {
      if (le16(x + 2) != 0xFFFF) B.v = le16(x + 2) * 0.01f;
      if (le24(x + 4) != 0xFFFFFF) B.a = (float)(le24(x + 4) * 0.01 - 80000.0);
      B.temp = x[7] >= 0xFE ? NAN : x[7] * 0.5f - 40.0f;
      B.valid = true;
    } else if (k == 2) {
      B.soc = le16(x + 2) * 0.01f; B.soh = le16(x + 4) * 0.01f; B.trem = le16(x + 6);
    } else if (k == 8) {
      B.cap = le16(x + 4);
    }
    return;
  }
  if (pgn == 60928 && len >= 8) d.devid = le16(x + 6) & 0x1FFF;             // Address Claim -> Geraete-ID
  else if (pgn == 126994 && len >= 1) {                                    // aktive Fehler
    d.errc = x[0] > 16 ? 16 : x[0];
    for (int i = 0; i < d.errc && i + 1 < len; i++) d.err[i] = x[i + 1];
  }
}
// Puffer nach Rahmen durchsuchen (de-escapen, Pruefsumme pruefen, anwenden).
static void parse(const std::string &rx, Dev &d) {
  bool active = false, esc = false;
  uint8_t sum = 0, lo = 0, len = 0, data[16];
  uint32_t pgn = 0;
  size_t cnt = 0;
  for (size_t i = 0; i < rx.size(); i++) {
    uint8_t b = (uint8_t)rx[i];
    if (b == QL_START) { active = true; esc = false; cnt = 0; sum = 0; len = 0; pgn = 0; continue; }
    if (!active) continue;
    if (b == QL_END) {
      active = false;
      if (cnt == (size_t)len + 6 && sum == 0) { applyFrame(pgn, data, len, d); d.frames++; }
      continue;
    }
    if (b == QL_ESC) { esc = true; continue; }
    if (esc) { b ^= QL_EXOR; esc = false; }
    switch (cnt) {
      case 0: break;   // SRC
      case 1: break;   // DST
      case 2: lo = b; break;
      case 3: { uint32_t p = (uint32_t)lo | ((uint32_t)b << 8); if (p >= 0xF000) p |= 0x10000; pgn = p; } break;
      case 4: len = b; break;
      default: if (cnt - 5 < len && cnt - 5 < 16) data[cnt - 5] = b; break;   // CHK liegt bei cnt == len+5
    }
    sum += b;
    cnt++;
  }
}
static const char *errorText(uint8_t code) {
  switch (code) {
    case 1: return "Wandler-Überlast";
    case 2: return "Wandler-Übertemperatur";
    case 10: return "Tiefentladeschutz";
    case 11: return "Batteriespannung zu niedrig";
    case 12: return "Batteriespannung zu hoch";
    case 15: return "Restwelligkeit zu hoch";
    case 16: return "Batterietemperatur zu niedrig";
    case 17: return "Batterietemperatur zu hoch";
    case 20: return "Batterie verpolt";
    case 51: return "AC-Eingang Unterspannung";
    case 52: return "AC-Eingang Überspannung";
    case 79: return "Ladeprogramm-Fehler";
    case 93: return "Sicherung defekt";
    case 98: return "Hardwarefehler";
    default: return "Fehler";
  }
}
}  // namespace tbsq

static bool tbs_connect(Bat &b, NimBLEClient *c) {
  std::string mac = b.mac;
  NimBLERemoteService *svc = c->getService(tbs_uuid(0x00));
  if (!svc) {
    Lock l;
    if (Bat *bb = find_mac(mac)) bb->status = "Kein TBS-Dienst 65333333-…CA100";
    logf("%s: TBS – Dienst 65333333-…CA100 fehlt (Weg-A-Geräte als Renogy Laderegler hinzufügen)", b.name.c_str());
    return false;
  }
  NimBLERemoteCharacteristic *wr = nullptr;
  int subs = 0;
  for (auto *ch : svc->getCharacteristics(true)) {
    if ((ch->canNotify() || ch->canIndicate()) &&
        ch->subscribe(ch->canNotify(), [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true))
      subs++;
    if ((ch->canWrite() || ch->canWriteNoResponse()) && (!wr || ch->getUUID() == tbs_uuid(0x01)))
      wr = ch;
  }
  if (!subs) {
    Lock l;
    if (Bat *bb = find_mac(mac)) bb->status = "Kein Notify-Kanal im TBS-Dienst";
    logf("%s: TBS – kein Notify-Kanal im Dienst 65333333-…", b.name.c_str());
    return false;
  }
  b.wr = wr;             // propagiert per Copy-back; Poll-Schleife greift das Gerät auf, AfterPoll trennt wieder
  b.next_poll = millis();
  b.model_text = "Enerdrive / TBS Dashboard";
  logf("%s: TBS verbunden, %d Notify-Kanäle, Schreibkanal %s (QuickLink)", b.name.c_str(), subs, wr ? "da" : "fehlt");
  return true;
}
#endif

#if BMS_BTHOME_ON
#if !BMS_SIMARINE_ON
static bool sm_key(const std::string &hex, uint8_t key[16]) {   // 32 Hex-Zeichen -> 16 Byte
  if (hex.size() != 32) return false;
  for (int i = 0; i < 16; i++) {
    unsigned v;
    if (sscanf(hex.c_str() + i * 2, "%2x", &v) != 1) return false;
    key[i] = (uint8_t)v;
  }
  return true;
}
#endif
// BTHome v2: Dienstdaten 0xFCD2 = [Geraeteinfo][ID Wert]… (LE). Laenge je ID, 0 = unbekannt (Rest nicht lesbar),
// 0xFF = Laenge im ersten Byte (Text/Rohdaten). Nach bthome.io bzw. Bluetooth-Devices/bthome-ble (MIT).
static uint8_t bth_len(uint8_t id) {
  static const uint8_t L[0x66] = {
      1, 1, 2, 2, 3, 3, 2, 2, 2, 1, 3, 3, 2, 2, 2, 1,   // 0x00
      1, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0x10
      1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,   // 0x20
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 4, 2,   // 0x30 (0x3B Befehl: 2)
      2, 2, 3, 2, 2, 2, 1, 2, 2, 2, 2, 3, 4, 4, 4, 4,   // 0x40
      4, 2, 2, 0xFF, 0xFF, 4, 2, 1, 1, 1, 2, 4, 4, 2, 2, 2,   // 0x50
      1, 2, 4, 4, 1, 1};                                // 0x60
  if (id < 0x66) return L[id];
  if (id == 0xF0) return 2;
  if (id == 0xF1) return 4;
  if (id == 0xF2) return 3;
  return 0;
}
static int32_t bth_val(const uint8_t *p, int n, bool sign) {
  uint32_t v = 0;
  for (int i = n - 1; i >= 0; i--) v = v << 8 | p[i];
  if (sign && n < 4 && (v & (1u << (n * 8 - 1)))) v |= ~0u << (n * 8);
  return (int32_t)v;
}
// Werte auswerten (Objekte ab p, Laenge n). Liefert false bei unbekannter ID (dann nur bis dorthin gelesen).
static bool bth_parse(const uint8_t *p, size_t n, RuuviVals &r, int &batt, std::string &note, int &pid) {
  auto add = [&](const char *t) {
    if (!note.empty()) note += "  ·  ";
    note += t;
  };
  size_t i = 0;
  while (i < n) {
    uint8_t id = p[i++], len = bth_len(id);
    if (len == 0xFF) {   // Text/Rohdaten: Laenge im naechsten Byte
      if (i >= n) return false;
      i += 1 + p[i];
      continue;
    }
    if (!len || i + len > n) return false;
    const uint8_t *q = p + i;
    i += len;
    uint8_t b = q[0];
    switch (id) {
      case 0x00: pid = b; break;
      case 0x01: batt = b; break;
      case 0x02: r.t = bth_val(q, 2, true) * 0.01f; break;
      case 0x45: r.t = bth_val(q, 2, true) * 0.1f; break;
      case 0x57: r.t = (int8_t)b; break;
      case 0x58: r.t = (int8_t)b * 0.35f; break;
      case 0x03: r.h = bth_val(q, 2, false) * 0.01f; break;
      case 0x2E: r.h = b; break;
      case 0x04: r.p = bth_val(q, 3, false) * 0.01f; break;
      case 0x0C: r.bat = bth_val(q, 2, false) * 0.001f; break;
      case 0x4A: r.bat = bth_val(q, 2, false) * 0.1f; break;
      case 0x0D: r.pm = bth_val(q, 2, false); break;
      case 0x12: r.co2 = bth_val(q, 2, false); break;
      case 0x11:   // offen
      case 0x1A:   // Tuer
      case 0x1B:   // Garagentor
      case 0x2D:   // Fenster
        add(id == 0x2D ? (b ? "Fenster offen" : "Fenster zu") : (b ? "Tür offen" : "Tür zu"));
        break;
      case 0x21:
      case 0x23:
      case 0x25: add(b ? "Bewegung" : "keine Bewegung"); break;
      case 0x20: if (b) add("Nässe!"); break;
      case 0x29: if (b) add("Rauch!"); break;
      case 0x17: if (b) add("CO!"); break;
      case 0x1C: if (b) add("Gas!"); break;
      case 0x15: if (b) add("Batterie schwach"); break;
      case 0x2B: if (b) add("Manipulation"); break;
      case 0x2C: if (b) add("Erschütterung"); break;
      case 0x3A: {   // Taster-Ereignis
        static const char *EV[] = {"", "Taster: kurz", "Taster: doppelt", "Taster: dreifach", "Taster: lang",
                                   "Taster: sehr lang", "Taster: lang doppelt", "Taster: lang dreifach"};
        if (b && b < 8) add(EV[b]);
        break;
      }
      default: break;
    }
  }
  return true;
}
// Paket eines eingerichteten BTHome-Geraets uebernehmen (unter Lock)
static void bth_take(Bat &b, const std::string &sd, int rssi) {
  if (sd.size() < 2) return;
  uint8_t info = (uint8_t)sd[0];
  if ((info >> 5) != 2) {
    b.sm_err = "Kein BTHome v2";
    return;
  }
  std::string plain;
  if (info & 1) {   // verschluesselt: [info][Daten…][Zaehler 4][MIC 4]
    uint8_t key[16];
    if (!sm_key(b.pin, key)) {
      b.sm_err = "Verschluesselt – Schluessel (32 Zeichen) als PIN / Passwort eintragen";
      return;
    }
    if (sd.size() < 1 + 8 + 1) return;
    size_t dn = sd.size() - 9;
    const uint8_t *cnt = (const uint8_t *)sd.data() + 1 + dn;
    uint32_t c = cnt[0] | cnt[1] << 8 | cnt[2] << 16 | (uint32_t)cnt[3] << 24;
    if (b.bt_cnt && c <= b.bt_cnt) return;   // Wiederholung
    unsigned m[6];
    if (sscanf(b.mac.c_str(), "%x:%x:%x:%x:%x:%x", &m[0], &m[1], &m[2], &m[3], &m[4], &m[5]) != 6) return;
    uint8_t nonce[13] = {(uint8_t)m[0], (uint8_t)m[1], (uint8_t)m[2], (uint8_t)m[3], (uint8_t)m[4], (uint8_t)m[5],
                         0xD2, 0xFC, info, cnt[0], cnt[1], cnt[2], cnt[3]};
    plain.resize(dn);
    mbedtls_ccm_context ctx;
    mbedtls_ccm_init(&ctx);
    int rc = mbedtls_ccm_setkey(&ctx, MBEDTLS_CIPHER_ID_AES, key, 128);
    if (!rc) rc = mbedtls_ccm_auth_decrypt(&ctx, dn, nonce, 13, nullptr, 0, (const uint8_t *)sd.data() + 1,
                                           (uint8_t *)&plain[0], cnt + 4, 4);
    mbedtls_ccm_free(&ctx);
    if (rc) {
      b.sm_err = "Schluessel passt nicht";
      return;
    }
    b.bt_cnt = c;
  } else {
    if (!b.pin.empty()) {   // Schluessel eingetragen, Paket aber offen: nicht annehmen
      b.sm_err = "Unverschluesselt, obwohl ein Schluessel eingetragen ist – Paket verworfen";
      return;
    }
    plain = sd.substr(1);
  }
  RuuviVals v;
  int batt = -1, pid = -1;
  std::string note;
  bth_parse((const uint8_t *)plain.data(), plain.size(), v, batt, note, pid);
  if (pid >= 0 && pid == b.bt_pid) {   // gleiches Paket nochmal
    b.rssi = rssi;
    b.last_ms = millis();
    return;
  }
  b.bt_pid = pid;
  // Nur gemeldete Werte ueberschreiben (Geraete senden je Paket oft nur einen Teil)
  if (!isfinite(v.t)) v.t = b.temp;
  if (!isfinite(v.h)) v.h = b.hum;
  if (!isfinite(v.p)) v.p = b.press;
  if (!isfinite(v.bat)) v.bat = b.volt;
  if (!isfinite(v.pm)) v.pm = b.pm25;
  if (v.co2 < 0) v.co2 = b.co2;
  bool ch = note != b.bt_note || (batt >= 0 && batt != b.soc);
  if (!note.empty()) b.bt_note = note;
  if (batt >= 0) b.soc = batt;
  b.sm_err.clear();
  if (ch) s_ver++;
  ruuvi_take(b, v, rssi);
}
#endif

bool bms_on_adv(const NimBLEAdvertisedDevice *dev) {
  bool ruuvi = false;
#if BMS_RUUVI_ON
  if (dev->haveManufacturerData()) {
    RuuviVals rv;
    if (ruuvi_parse(dev->getManufacturerData(), rv)) {
      std::string mac = lower(dev->getAddress().toString());
      {
        Lock l;
        Bat *b = find_mac(mac);
        if (b) {
          if (b->model == BMS_RUUVI && !b->remove) ruuvi_take(*b, rv, dev->getRSSI());
          if (!s_disc_until) return true;
        }
      }
      if (!s_disc_until) return true;
      ruuvi = true;
    }
  }
#endif
  bool sbot = false;
#if BMS_SWITCHBOT_ON
  if (!ruuvi) {
    RuuviVals sv;
    int batt = -1;
    bool type_ok = false;
    if (sbot_parse(dev, sv, batt, type_ok)) {
      std::string mac = lower(dev->getAddress().toString());
      Lock l;
      Bat *b = find_mac(mac);
      if (b && b->model == BMS_SWITCHBOT && !b->remove) {
        if (isfinite(sv.t)) {
          sv.bat = NAN;
          ruuvi_take(*b, sv, dev->getRSSI());
        }
        if (batt >= 0) b->soc = batt;
        return true;
      }
      if (b) return false;   // anderes eingerichtetes Geraet
      if (!s_disc_until) return false;
      sbot = type_ok;        // fuer die Suche nur mit eindeutigem Typ (Herstellerdaten allein: alle SwitchBot-Geraete)
    }
  }
#endif
  bool strx = false;
#if BMS_SIMARINE_ON
  if (!ruuvi && !sbot && dev->haveServiceData()) {
    std::string adv = dev->getServiceData(NimBLEUUID(SM_ADV_UUID)), meta = dev->getServiceData(NimBLEUUID(SM_META_UUID));
    if (!adv.empty() || !meta.empty()) {
      std::string mac = lower(dev->getAddress().toString());
      {
        Lock l;
        Bat *b = find_mac(mac);
        if (b) {
          if (b->model == BMS_SIMARINE && !b->remove) sm_take(*b, adv, meta, dev->getRSSI());
          return true;
        }
      }
      if (!s_disc_until) return true;
      strx = true;
    }
  }
#endif
  bool bth = false;
#if BMS_BTHOME_ON
  if (!ruuvi && !sbot && !strx && dev->haveServiceData()) {
    std::string sd = dev->getServiceData(NimBLEUUID((uint16_t)0xFCD2));
    if (!sd.empty()) {
      std::string mac = lower(dev->getAddress().toString());
      {
        Lock l;
        Bat *b = find_mac(mac);
        if (b) {
          if (b->model == BMS_BTHOME && !b->remove) bth_take(*b, sd, dev->getRSSI());
          return true;
        }
      }
      if (!s_disc_until) return true;
      bth = ((uint8_t)sd[0] >> 5) == 2;
      if (!bth) return true;
    }
  }
#endif
  bool lion = false;
#if BMS_LIONTRON_ON
  if (!ruuvi && !sbot && !strx && !bth && dev->haveManufacturerData()) {
    std::string md = dev->getManufacturerData();
    LtVals lv;
    int r = lt_parse(md, lv);
    if (r != 0) {
      std::string mac = lower(dev->getAddress().toString());
      {
        Lock l;
        Bat *b = find_mac(mac);
        if (b) {
          if (r > 0 && b->model == BMS_LIONTRON && !b->remove) {
            // Firmware-Dienstdaten nur holen, wenn lt_take ohnehin ins Protokoll schreibt
            bool logs = !b->has || lv.fet != b->lt_fet || lv.lock != b->lt_lock;
            lt_take(*b, lv, md, dev->getRSSI(),
                    logs ? dev->getServiceData(NimBLEUUID((uint16_t)0x262A)) : std::string());
          }
          return true;
        }
      }
      if (!s_disc_until) return true;
      lion = r > 0;
      if (!lion) return true;   // BLE5-Rahmen: der Akku sendet auch den lesbaren Rahmen
    }
  }
#endif
  if (!s_disc_until) return false;
  bool svc = dev->isAdvertisingService(NimBLEUUID(SB_SERVICE)) || dev->isAdvertisingService(NimBLEUUID(SB2_SERVICE));
  if (!svc && dev->haveManufacturerData()) {   // Epsilon V2: Hersteller-ID 0x50BE
    std::string md = dev->getManufacturerData();
    svc = md.size() >= 2 && (uint8_t)md[0] == 0xBE && (uint8_t)md[1] == 0x50;
  }
  std::string name = dev->haveName() ? dev->getName() : "";
  std::string ln = lower(name);
  bool hint = false;
  for (const char *h : SB_HINTS) hint |= ln.find(h) != std::string::npos;
  BmsModel model = BMS_SUPERB;
  const PqProduct *prod = nullptr;
  std::string ef_sn;   // EcoFlow: Seriennummer und Verschluesselungsart aus den Werbedaten
  uint8_t ef_enc = 7;
  bool ss = dev->isAdvertisingService(NimBLEUUID(SS_SERVICE)) || lower(name).rfind("ssbt", 0) == 0;
  if (ss) model = BMS_SS_TANK;   // SuperSense Tankmodul (Name "SSBT…" bzw. Dienst)
  bool indus = dev->isAdvertisingService(NimBLEUUID(IN_SERVICE));   // Thetford iNDUS (nur am Dienst erkennbar)
  if (indus) model = BMS_INDUS;
  if (ruuvi) model = BMS_RUUVI;
  if (sbot) model = BMS_SWITCHBOT;
  if (strx) model = BMS_SIMARINE;
  if (bth) model = BMS_BTHOME;
  if (lion) model = BMS_LIONTRON;
  if (!svc && !hint && !ss && !indus && !ruuvi && !sbot && !strx && !bth && !lion) {
    model = pq_detect(name, dev->haveManufacturerData() ? dev->getManufacturerData() : std::string(), &prod);
    std::string un = name;
    for (auto &ch : un) ch = toupper((unsigned char)ch);
    bool ff00 = dev->isAdvertisingService(NimBLEUUID((uint16_t)0xFF00));
    // eindeutige Merkmale nach aiobmsble zuerst: Hersteller-IDs und Namensanfaenge
    uint16_t mid = 0;
    if (dev->haveManufacturerData()) {
      std::string md = dev->getManufacturerData();
      if (md.size() >= 2) mid = (uint8_t)md[0] | (uint8_t)md[1] << 8;
    }
#if BMS_AQUAMETER_ON
    if (model == BMS_UNKNOWN && un.find("AQUAMETER") != std::string::npos) model = BMS_AQUAMETER;   // sonst von Hand
#endif
#if BMS_WATTCYCLE_ON
    // vor Daly/LiTime (deren Hersteller-IDs treffen sonst zufaellig die MAC vorn in den WattCycle-Herstellerdaten) und
    // vor der Kuehlbox ("WT-")
    if (model == BMS_UNKNOWN)
      model = wc_detect(un, dev->haveManufacturerData() ? dev->getManufacturerData() : std::string(), ff00);
#endif
    if (model == BMS_UNKNOWN && (un.rfind("DL-", 0) == 0 || un.rfind("DALY", 0) == 0 || mid == 0x102 || mid == 0x104 || mid == 0x107 ||
                                 mid == 0x302 || mid == 0x303 || mid == 0x402))
      model = BMS_BULLTRON;   // Daly (Name "DL-…" oder "DALY…", Issue #11)
    if (model == BMS_UNKNOWN && mid == 0x585A) model = BMS_LITIME;   // LiTime/Redodo
    if (model == BMS_UNKNOWN) model = renogy_detect(un, mid);
    if (model == BMS_UNKNOWN && bluetti_name(un)) model = BMS_BLUETTI;   // vor JBD (gleicher Dienst 0xFF00)
    if (model == BMS_UNKNOWN && un.find("ALLPOWERS") != std::string::npos) model = BMS_ALLPOWERS;
#if BMS_BRIGHTEMS_ON
    if (model == BMS_UNKNOWN && brightems_detect(un, dev->isAdvertisingService(NimBLEUUID((uint16_t)0xA002))))
      model = BMS_BRIGHTEMS;
#endif
    if (model == BMS_UNKNOWN) model = anker_detect(un, dev->haveManufacturerData() ? dev->getManufacturerData() : std::string());
#if BMS_ECOFLOW_ON
    if (model == BMS_UNKNOWN && mid == 0xB5B5) model = ecoflow_detect(dev->getManufacturerData(), ef_sn, ef_enc);
#endif
    if (model == BMS_UNKNOWN && (un.rfind("ECO-WORTHY", 0) == 0 || un.rfind("DCHOUSE", 0) == 0)) model = BMS_ECOWORTHY;
    if (model == BMS_UNKNOWN && un.find("SMARTBAT") != std::string::npos) model = BMS_SMARTBAT;   // App "LiFePO4 Power"
#if BMS_ECTIVE_ON
    if (model == BMS_UNKNOWN && un == "SOLAR REGULATOR") model = BMS_ECTIVE;   // ECTIVE/Olys/Antarion, sonst von Hand
#endif
#if BMS_HEATER_ON
    // Dieselheizung (wie homeassistant-diesel-heater): Namen bzw. Hersteller-ID 0xFF0E
    if (model == BMS_UNKNOWN &&
        (un.rfind("BYD-", 0) == 0 || un.rfind("HC-", 0) == 0 || un.rfind("BAC-", 0) == 0 || un.rfind("CRONUS", 0) == 0 ||
         un.rfind("HCALORY", 0) == 0 || un.rfind("BOYGU", 0) == 0 || un == "AIR HEATER" ||
         (un.rfind("HEATER", 0) == 0 && un.size() > 6 && isdigit((unsigned char)un[6])) || mid == 0xFF0E))
      model = BMS_HEATER;
#endif
#if BMS_AUTOTERM_ON
    // Autoterm-Bluetooth-Adapter: Namen aus der App "Autoterm Connect 2" bzw. beworbener Dienst d973f2e0;
    // "BLE-ADAPTER" ist zu allgemein und zaehlt nur zusammen mit dem Dienst
    if (model == BMS_UNKNOWN &&
        (un.rfind("AUTOTERM", 0) == 0 || un.rfind("BLE PULT", 0) == 0 || un.rfind("PU-28", 0) == 0 ||
         un.rfind("MODEM-ECO", 0) == 0 || dev->isAdvertisingService(NimBLEUUID(ATP_BLE_SVC))))
      model = BMS_HEATER;
#endif
#if BMS_FRIDGE_ON
    // Kompressor-Kuehlbox (Alpicool-Protokoll): "WT-", "A1-", "AK1-", "AK2-", "AK3-"
    if (model == BMS_UNKNOWN && (un.rfind("WT-", 0) == 0 || un.rfind("A1-", 0) == 0 || un.rfind("AK1-", 0) == 0 ||
                                 un.rfind("AK2-", 0) == 0 || un.rfind("AK3-", 0) == 0))
      model = BMS_FRIDGE;
#endif
#if BMS_BUETTNER_ON
    // Büttner / Dometic N-BUS (TEMPRA-Akku, SC-Laderegler …): Hersteller-ID 0x0845 mit Datenbeginn "14 85" (aiobmsble)
    // oder beworbener Telit-Dienst FEFB. Vor der CFX-Erkennung, die 0x0845 sonst allgemein faengt.
    if (model == BMS_UNKNOWN) {
      std::string md = dev->haveManufacturerData() ? dev->getManufacturerData() : std::string();
      bool m1485 = mid == 0x0845 && md.size() >= 4 && (uint8_t)md[2] == 0x14 && (uint8_t)md[3] == 0x85;
      if (m1485 || dev->isAdvertisingService(NimBLEUUID((uint16_t)0xFEFB))) model = BMS_BUETTNER;
    }
#endif
#if BMS_CFX_ON
    // Dometic CFX: Name "CFX3…" (DDM1) bzw. Hersteller-ID 0x0845 (DDM2; "SHE_…" = FreshJet-Klimaanlage, freshjet.cpp)
    if (model == BMS_UNKNOWN && (un.rfind("CFX", 0) == 0 || (mid == 0x0845 && un.rfind("SHE_", 0) != 0)))
      model = BMS_CFX;
#endif
#if BMS_TRUMA_COOLER_ON
    // Truma Cooler: Bluetooth-Name nicht sicher bekannt – "C44"/"C69" im Namen mit "TRUMA"/"COOLER", sonst von Hand
    if (model == BMS_UNKNOWN && (un.find("TRUMA") != std::string::npos || un.find("COOLER") != std::string::npos)) {
      if (un.find("C69") != std::string::npos) model = BMS_TRUMA_C69;
      else if (un.find("C44") != std::string::npos) model = BMS_TRUMA_C44;
    }
#endif
#if BMS_ENGEL_ON
    // Engel: Dienst 0x1000 (00001000-0000-1000-8000-00805f9b34fb) bzw. "ENGEL" im Namen
    if (model == BMS_UNKNOWN && (dev->isAdvertisingService(NimBLEUUID((uint16_t)0x1000)) || un.find("ENGEL") != std::string::npos))
      model = BMS_ENGEL;
#endif
#if BMS_ICECO_ON
    // Iceco: wirbt als "SimpleBLEPeripheral" (Vorgabename von TI) mit Dienst FFF0 – beides allein waere zu allgemein,
    // darum nur zusammen. Sonst von Hand als "Iceco" anlegen.
    if (model == BMS_UNKNOWN && un == "SIMPLEBLEPERIPHERAL" && dev->isAdvertisingService(NimBLEUUID((uint16_t)0xFFF0)))
      model = BMS_ICECO;
#endif
#if BMS_CTEK_ON
    // CTEK Battery Sense: beworbener Dienst 812CA8ED (zuverlaessig) bzw. Name "CTEK". Andere CTEK-Produkte werben andere
    // Dienste und werden hier bewusst nicht gefangen.
    if (model == BMS_UNKNOWN && (dev->isAdvertisingService(NimBLEUUID("812ca8ed-a177-4d74-aefa-70098c5416af")) ||
                                 un == "CTEK"))
      model = BMS_CTEK;
#endif
#if BMS_INTACT_ON
    // intAct Battery-Guard: Dienst 1814 (Running Speed and Cadence) UND Name "BLE-VoltageCheck". Der Dienst allein
    // wuerde echte Lauf-/Schrittsensoren fangen, darum zusaetzlich der exakte Name.
    if (model == BMS_UNKNOWN && un == "BLE-VoltageCheck" &&
        dev->isAdvertisingService(NimBLEUUID((uint16_t)0x1814)))
      model = BMS_INTACT;
#endif
#if BMS_BTBAT_ON
    // PowerBoozt / Wattstunde Nova: Name "BT-Battery" (oft mit Leerzeichen aufgefuellt) zusammen mit Dienst FFF0
    if (model == BMS_UNKNOWN && un.rfind("BT-BATTERY", 0) == 0 && dev->isAdvertisingService(NimBLEUUID((uint16_t)0xFFF0)))
      model = BMS_BTBAT;
#endif
    if (model == BMS_UNKNOWN && un.rfind("JK", 0) == 0) model = BMS_JK;   // "JK-B2A24S…", "JK_…"
    // ANT: "ANT-BLE24…", "ANT-BLE3…" (Zeichen 4 beliebig)
    if (model == BMS_UNKNOWN && un.size() >= 8 && un.rfind("ANT", 0) == 0 && un.compare(4, 3, "BLE") == 0) model = BMS_ANT;
    // Vatrer: 15 Zeichen JJMMTTVVVAAAAxx, z. B. "2403151280100A1" – Muster [2-9]???[0-3]?512??00?? + Nordic UART
    if (model == BMS_UNKNOWN && un.size() == 15 && un[0] >= '2' && un[0] <= '9' && un[4] >= '0' && un[4] <= '3' &&
        un.compare(6, 3, "512") == 0 && un.compare(11, 2, "00") == 0)
      model = BMS_VATRER;
    // LiTime / Redodo / PowerQueen: "L-12100…", "R-12…", "P-12…"
    if (model == BMS_UNKNOWN && un.size() >= 4 && (un[0] == 'L' || un[0] == 'R' || un[0] == 'P') && un[1] == '-' &&
        isdigit((unsigned char)un[2]) && isdigit((unsigned char)un[3]))
      model = BMS_LITIME;
    // JBD / Xiaoxiang: Dienst 0xFF00 oder typische Namen ("ISP_…" mit FF00 ist die CARAWATER-Pumpe, carawater.cpp)
    if (model == BMS_UNKNOWN && un.rfind("ISP_", 0) != 0 && (ff00 || un.rfind("JBD", 0) == 0 || un.find("XIAOXIANG") != std::string::npos ||
                                 un.rfind("11608", 0) == 0 || un.rfind("BER11608", 0) == 0 ||
                                 ((un.rfind("SP", 0) == 0 || un.rfind("DP", 0) == 0) && un.size() > 2 &&
                                  isdigit((unsigned char)un[2]))))
      model = BMS_JBD;
    if (model == BMS_UNKNOWN) {
      // Bulltron: "DL"/"JHB" im Namen; in den rohen Werbedaten "JHB" oder "DL" zusammen mit Dienst 0xFFF0
      // (zwei Buchstaben allein treffen zufaellig auch fremde Geraete)
      const std::vector<uint8_t> &pl = dev->getPayload();
      std::string raw(pl.begin(), pl.end());
      bool fff0 = dev->isAdvertisingService(NimBLEUUID((uint16_t)0xFFF0));
      if (name.find("DL") != std::string::npos || name.find("JHB") != std::string::npos ||
          raw.find("JHB") != std::string::npos || (fff0 && raw.find("DL") != std::string::npos))
        model = BMS_BULLTRON;
      else {
        // unbekannt: merken, damit es von Hand einem Typ zugeordnet werden kann (nur verbindbare Geraete mit Name
        // oder mit einem der ueblichen Akku-Dienste)
        std::string svcs;
        for (int i = 0; i < dev->getServiceUUIDCount() && i < 4; i++) {
          std::string u = dev->getServiceUUID(i).toString();
          if (u.rfind("0x", 0) == 0) u = u.substr(2);
          svcs += (svcs.empty() ? "" : " ") + u.substr(0, 8);
        }
        if (!dev->isConnectable() || (name.empty() && svcs.empty())) return false;
        // Rotarex DIMES (Gassensor) nicht zur Handzuordnung anbieten – er gehoert zu den Gas- und Tanksensoren
        // (Name kommt nur mit der Scan-Antwort -> zusaetzlich an der Dienst-UUID erkennen; schon Vermerktes entfernen)
        if (name.rfind("SRG-1-WAVE", 0) == 0 || svcs.find("2b67836a") != std::string::npos) {
          std::string rm = lower(dev->getAddress().toString());
          Lock l;
          for (auto it = s_seen.begin(); it != s_seen.end(); ++it)
            if (it->mac == rm) {
              s_seen.erase(it);
              s_ver++;
              break;
            }
          return false;
        }
        std::string mac = lower(dev->getAddress().toString());
        name = seen_name(name);
        Lock l;
        for (auto &x : s_seen)
          if (x.mac == mac) {
            x.rssi = dev->getRSSI();
            if (!name.empty()) x.name = name;
            return false;
          }
        if (s_seen.size() < 24) {
          BmsSeen x;
          x.mac = mac;
          x.name = name;
          x.svc = svcs;
          x.addr_type = dev->getAddress().getType();
          x.rssi = dev->getRSSI();
          x.mid = mid;
          s_seen.push_back(x);
          s_ver++;
        }
        return false;
      }
    }
  }
  {   // in dieser Firmware nicht eingebaute Typen nicht anbieten
    bool on = true;
    switch (model) {
      case BMS_SUPERB: on = BMS_SUPERB_ON; break;
      case BMS_PQ_HEX:
      case BMS_PQ_ASCII: on = BMS_PQ_ON; break;
      case BMS_BULLTRON: on = BMS_DALY_ON; break;
      case BMS_JBD: on = BMS_JBD_ON; break;
      case BMS_JK: on = BMS_JK_ON; break;
      case BMS_LITIME: on = BMS_LITIME_ON; break;
      case BMS_RENOGY:
      case BMS_RENOGY_PRO: on = BMS_RENOGY_ON; break;
      case BMS_RENOGY_BT: on = BMS_RENOGY_ON || BMS_RENOGY_DEV_ON; break;
      case BMS_RENOGY_SOLAR:
      case BMS_RENOGY_DCC:
      case BMS_RENOGY_INV:
      case BMS_RENOGY_PS:
      case BMS_RENOGY_SHUNT500:
      case BMS_RENOGY_SHUNT: on = BMS_RENOGY_DEV_ON; break;
      case BMS_BLUETTI: on = BMS_BLUETTI_ON; break;
      case BMS_ALLPOWERS: on = BMS_ALLPOWERS_ON; break;
      case BMS_BRIGHTEMS: on = BMS_BRIGHTEMS_ON; break;
      case BMS_ANKER:
      case BMS_ANKER_C300:
      case BMS_ANKER_G2:
      case BMS_ANKER_F3800: on = BMS_ANKER_ON; break;
      case BMS_ECOFLOW:
      case BMS_ECOFLOW_PB: on = BMS_ECOFLOW_ON; break;
      case BMS_ECOWORTHY: on = BMS_ECOWORTHY_ON; break;
      case BMS_ANT: on = BMS_ANT_ON; break;
      case BMS_VATRER: on = BMS_VATRER_ON; break;
      case BMS_SS_TANK: on = BMS_SUPERSENSE_ON; break;
      case BMS_RUUVI: on = BMS_RUUVI_ON; break;
      case BMS_SWITCHBOT: on = BMS_SWITCHBOT_ON; break;
      case BMS_SIMARINE: on = BMS_SIMARINE_ON; break;
      case BMS_HEATER: on = BMS_HEATER_ON; break;
      case BMS_FRIDGE: on = BMS_FRIDGE_ON; break;
      case BMS_TRUMA_C44:
      case BMS_TRUMA_C69: on = BMS_TRUMA_COOLER_ON; break;
      case BMS_CFX: on = BMS_CFX_ON; break;
      case BMS_ENGEL: on = BMS_ENGEL_ON; break;
      case BMS_ICECO: on = BMS_ICECO_ON; break;
      case BMS_BERGER: on = BMS_BERGER_ON; break;
      case BMS_BTBAT: on = BMS_BTBAT_ON; break;
      case BMS_OFFGRIDTEC: on = BMS_OFFGRIDTEC_ON; break;
      case BMS_SMARTBAT: on = BMS_SMARTBAT_ON; break;
      case BMS_WATTCYCLE: on = BMS_WATTCYCLE_ON; break;
      case BMS_AQUAMETER: on = BMS_AQUAMETER_ON; break;
      case BMS_BUETTNER: on = BMS_BUETTNER_ON; break;
      case BMS_CTEK: on = BMS_CTEK_ON; break;
      case BMS_INTACT: on = BMS_INTACT_ON; break;
      case BMS_ECTIVE: on = BMS_ECTIVE_ON; break;
      case BMS_TBS: on = BMS_TBS_ON; break;
      case BMS_INDUS: on = BMS_INDUS_ON; break;
      case BMS_BTHOME: on = BMS_BTHOME_ON; break;
      case BMS_LIONTRON: on = BMS_LIONTRON_ON; break;
      case BMS_CANBAT:
      case BMS_RS485:
      case BMS_NBUS: on = false; break;   // kommt nie per Bluetooth (Kabel)
      default: break;
    }
    if (!on) return false;
  }
  std::string mac = lower(dev->getAddress().toString());
  Lock l;
  for (auto &f : s_found)
    if (f.mac == mac) {
      f.rssi = dev->getRSSI();
      if (!name.empty()) f.name = name;
      f.service |= svc;
      return true;
    }
  if (s_found.size() >= 12) return true;
  BmsFound f;
  f.mac = mac;
  f.name = name;
  f.addr_type = dev->getAddress().getType();
  f.rssi = dev->getRSSI();
  f.model = model;
  f.service = svc;
  f.serial = ef_sn;
  f.enc = ef_enc;
  if (prod) {
    f.product = prod->name;
    f.capacity_ah = prod->ah;
    f.cells = prod->cells;
  }
  f.configured = find_mac(mac) != nullptr;
  s_found.push_back(f);
  s_ver++;
  logf("Gefunden: %s \"%s\" %d dBm, %s%s%s", mac.c_str(), name.c_str(), f.rssi, bms_model_text(model),
       svc ? " (Super-B-Dienst)" : "", model == BMS_PQ_ASCII ? " ASCII" : model == BMS_PQ_HEX ? " binaer" : "");
  if (model == BMS_BULLTRON) f.service = false;
  return true;
}

void bms_scan_wanted(bool &passive, bool &active) {
  if (s_mtx) {   // Ruuvi: Werte kommen nur ueber Werbepakete
    Lock l;
    uint32_t now = millis();
    for (auto &b : s_bats) {
      if (!b.adv_only() || b.wired() || b.remove) continue;
      passive = true;
      if (b.model == BMS_SWITCHBOT && (!b.last_ms || now - b.last_ms > 90000)) active = true;
      // Simarine: Metadaten (Inhalt, Modus, fuer die Entschluesselung) kommen nur in der Scan-Antwort
      if (b.model == BMS_SIMARINE && (!b.sm_meta || now - b.sm_meta_ms > 600000)) active = true;
    }
  }
  if (!s_disc_until) return;
  if ((int32_t)(millis() - s_disc_until) >= 0) {
    s_disc_until = 0;
    s_ver++;
    return;
  }
  active = true;
}

bool bms_want_connect() {
  std::vector<NimBLEClient *> dead;
  bool want = false;
  {
    Lock l;
    uint32_t now = millis();
    // Entfernte Akkus hier aufraeumen (Clients gehoeren dem Scan-Task)
    for (size_t i = 0; i < s_bats.size();) {
      if (s_bats[i].remove) {
        dead.push_back(detach(s_bats[i]));
        s_bats.erase(s_bats.begin() + i);
        s_ver++;
      } else {
        i++;
      }
    }
    for (auto &b : s_bats) {
      if (b.adv_only()) continue;   // nur Werbepakete, keine Verbindung
      if (!b.foreign && b.name.rfind("SRG-1-WAVE", 0) == 0) mark_foreign(b);   // Rotarex DIMES, falsch zugeordnet
      if (b.foreign) {   // nie verbinden; eine schon stehende Verbindung abbauen
        if (b.client) dead.push_back(detach(b));
        continue;
      }
      // Bezug: letzter Wert dieser Verbindung, sonst der Verbindungsaufbau (last_ms kann noch von davor stammen)
      uint32_t ref = b.last_ms && (int32_t)(b.last_ms - b.conn_ms) >= 0 ? b.last_ms : b.conn_ms;
      bool stale = b.connected && now - ref > STALE_MS;
      if (stale) {   // verbunden, aber stumm
        logf("%s: keine Werte mehr – verbinde neu", b.name.c_str());
        dead.push_back(detach(b));
        b.next_try = now;
      }
      if (!b.connected && (int32_t)(now - b.next_try) >= 0) want = true;
    }
    if (s_disc_until) want = false;   // waehrend der Suche nicht verbinden
  }
  for (auto *c : dead) kill(c);
  return want;
}

void bms_connect_now() {
  std::string mac;
  uint8_t type = 0;
  NimBLEClient *old = nullptr;
  {
    Lock l;
    uint32_t now = millis();
    for (auto &b : s_bats)
      if (!b.connected && !b.adv_only() && !b.foreign && (int32_t)(now - b.next_try) >= 0) {
        mac = b.mac;
        type = b.type;
        b.next_try = now + RETRY_MS;   // bis zum Ergebnis nicht erneut
        set_status(b, "Verbinde …");
        old = detach(b);
        break;
      }
  }
  kill(old);
  if (mac.empty()) return;
  NimBLEClient *c = NimBLEDevice::createClient();
  c->setClientCallbacks(&s_ccb, false);
  c->setConnectTimeout(8000);
  // Dauerverbindung neben WLAN (gemeinsames Funkteil): Takt 30–50 ms, Zeitgrenze 6 s statt knapper Vorgabe
  // (Power Quarry trennte sonst nach ~10 s mit "Grund 520" = Connection Timeout)
  c->setConnectionParams(24, 40, 0, 600);
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) {
      NimBLEDevice::deleteClient(c);
      return;
    }
    b->client = c;
  }
  bool quiet = false;
  {
    Lock l;
    Bat *b = find_mac(mac);
    quiet = b && b->polled() && b->has && !dbglog_on();   // Kurzverbindungen: nur beim ersten Mal, bei Fehlern und im Debug-Log
  }
  bool reset_bond = false;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (b && b->auth_fail) {
      b->auth_fail = false;
      reset_bond = true;
    }
  }
  NimBLEAddress addr(mac, type);
  bool bonded = NimBLEDevice::isBonded(addr);
  if (reset_bond && bonded) {
    bool del = NimBLEDevice::deleteBond(addr);
    logf("%s: Kopplung passte nicht – gespeicherte Kopplung %s, koppele neu", mac.c_str(), del ? "geloescht" : "nicht loeschbar");
    bonded = false;
  }
  if (!quiet) logf("Verbinde %s …%s", mac.c_str(), bonded ? " (gekoppelt)" : "");
  // Kopplung mit PIN-Eingabe erlauben (Akku mit PIN, Super B); danach wieder "ohne Ein-/Ausgabe"
  IoCapGuard io_guard(wants_pin_io(mac));
  bool ok = c->connect(addr, true);
  if (!ok) {
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        detach(*b);
        b->next_try = millis() + RETRY_MS;
        set_status(*b, "Nicht erreichbar – Akku in Reichweite? App geschlossen?");
      }
    }
    kill(c);
    logf("%s: Verbindung fehlgeschlagen", mac.c_str());
    return;
  }
  Bat copy;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return;
    b->connected = true;
    b->conn_ms = millis();
#if BMS_BUETTNER_ON
    if (b->model == BMS_BUETTNER) {   // Telit-Zustandsautomat vor dem (erneuten) Verbinden zuruecksetzen
      b->bu_st = 0; b->bu_auth = 0; b->bu_aen = 0; b->bu_mtuval = 0; b->bu_mtu_echo = false; b->bu_bye = false;
      b->bu_tx = 0; b->bu_rxc = 0; b->bu_t0 = millis(); b->bu_ka = 0;
    }
#endif
    // last_ms bleibt stehen: sonst gilt die Kachel bei jedem Abruf (verbinden, lesen, trennen) bis zum ersten Wert als
    // "kein Empfang" und wird kurz halb durchsichtig. Der Stumm-Waechter rechnet ab dem Verbinden (conn_ms).
    copy = *b;
  }
  // Akku mit PIN: selbst koppeln und auf das Ergebnis warten, bevor Kanaele abonniert werden. esp-nimble-cpp (P4) meldet
  // eine fehlgeschlagene Kopplung nicht an onAuthenticationComplete – so steht der Fehlercode im Protokoll.
  if (!copy.pin.empty() && (copy.model != BMS_JBD || copy.pin_need) && copy.model != BMS_CTEK &&
      !c->getConnInfo().isEncrypted()) {   // CTEK: erst Freischalt-Wert schreiben, dann koppeln (in ctek_connect)
    bool sec = c->secureConnection();
    NimBLEConnInfo ci = c->getConnInfo();
    if (sec)
      logf("%s: mit PIN gekoppelt (authentifiziert %d, gespeichert %d)", copy.name.c_str(), ci.isAuthenticated(), ci.isBonded());
    else
    {
      int e = c->getLastError();
      logf("%s: Kopplung mit PIN fehlgeschlagen, Fehler %d (%s)%s", copy.name.c_str(), e, NimBLEUtils::returnCodeToString(e),
           e == 0x504 || e == 0x50B ? " – PIN falsch?" : "");
      Lock l;
      if (Bat *bb = find_mac(copy.mac)) {
        bb->status = e == 0x504 || e == 0x50B ? "Kopplung abgelehnt – PIN pruefen" : "Kopplung fehlgeschlagen";
        // Mit gespeicherter Kopplung gescheitert: der Akku kennt die Schluessel nicht mehr (z. B. Funkteil gewechselt –
        // C6 <-> externes BT-Modul haben verschiedene Adressen; Super B bricht dann still ab, Grund 0x208) -> beim
        // naechsten Versuch alte Kopplung loeschen und neu koppeln
        if (bonded) bb->auth_fail = true;
      }
    }
  }
  bool good = false;
  switch (copy.model) {
#if BMS_SUPERB_ON
    case BMS_SUPERB: good = sb_connect(copy, c); break;
#endif
#if BMS_PQ_ON
    case BMS_PQ_HEX:
    case BMS_PQ_ASCII: good = pq_connect(copy, c); break;
#endif
#if BMS_DALY_ON
    case BMS_BULLTRON: good = bt_connect(copy, c); break;
#endif
#if BMS_JBD_ON
    case BMS_JBD: good = jbd_connect(copy, c); break;
#endif
#if BMS_JK_ON
    case BMS_JK: good = jk_connect(copy, c); break;
#endif
#if BMS_LITIME_ON
    case BMS_LITIME: good = litime_connect(copy, c); break;
#endif
#if BMS_RENOGY_ON
    case BMS_RENOGY:
    case BMS_RENOGY_PRO:
#endif
#if BMS_RENOGY_DEV_ON
    case BMS_RENOGY_SOLAR:
    case BMS_RENOGY_DCC:
    case BMS_RENOGY_INV:
    case BMS_RENOGY_PS:
    case BMS_RENOGY_SHUNT500:
#endif
#if BMS_RENOGY_ON || BMS_RENOGY_DEV_ON
    case BMS_RENOGY_BT: good = renogy_connect(copy, c); break;
#endif
#if BMS_RENOGY_DEV_ON
    case BMS_RENOGY_SHUNT: good = rshunt_connect(copy, c); break;
#endif
#if BMS_BLUETTI_ON
    case BMS_BLUETTI: good = bluetti_connect(copy, c); break;
#endif
#if BMS_ALLPOWERS_ON
    case BMS_ALLPOWERS: good = allpowers_connect(copy, c); break;
#endif
#if BMS_BRIGHTEMS_ON
    case BMS_BRIGHTEMS: good = brightems_connect(copy, c); break;
#endif
#if BMS_ANKER_ON
    case BMS_ANKER:
    case BMS_ANKER_C300:
    case BMS_ANKER_G2:
    case BMS_ANKER_F3800: good = anker_connect(copy, c); break;
#endif
#if BMS_ECOFLOW_ON
    case BMS_ECOFLOW:
    case BMS_ECOFLOW_PB: good = ecoflow_connect(copy, c); break;
#endif
#if BMS_ECOWORTHY_ON
    case BMS_ECOWORTHY: good = eco_connect(copy, c); break;
#endif
#if BMS_ANT_ON
    case BMS_ANT: good = ant_connect(copy, c); break;
#endif
#if BMS_VATRER_ON
    case BMS_VATRER: good = vatrer_connect(copy, c); break;
#endif
#if BMS_SUPERSENSE_ON
    case BMS_SS_TANK: good = ss_connect(copy, c); break;
#endif
#if BMS_HEATER_ON
    case BMS_HEATER: good = heater_connect(copy, c); break;
#endif
#if BMS_FRIDGE_ON
    case BMS_FRIDGE: good = fridge_connect(copy, c); break;
#endif
#if BMS_TRUMA_COOLER_ON
    case BMS_TRUMA_C44:
    case BMS_TRUMA_C69: good = tc_connect(copy, c); break;
#endif
#if BMS_CFX_ON
    case BMS_CFX: good = cfx_connect(copy, c); break;
#endif
#if BMS_ENGEL_ON
    case BMS_ENGEL: good = engel_connect(copy, c); break;
#endif
#if BMS_ICECO_ON
    case BMS_ICECO: good = iceco_connect(copy, c); break;
#endif
#if BMS_BERGER_ON
    case BMS_BERGER: good = berger_connect(copy, c); break;
#endif
#if BMS_BTBAT_ON
    case BMS_BTBAT: good = btbat_connect(copy, c); break;
#endif
#if BMS_OFFGRIDTEC_ON
    case BMS_OFFGRIDTEC: good = generic_connect(copy, c, 0xFFE0, 0xFFE4, 0xFFE4, "Offgridtec FFE0/FFE4"); break;
#endif
#if BMS_SMARTBAT_ON
    case BMS_SMARTBAT: good = generic_connect(copy, c, 0xFFF0, 0xFFF4, 0xFFF6, "SmartBat FFF0"); break;
#endif
#if BMS_WATTCYCLE_ON
    case BMS_WATTCYCLE: good = wc_connect(copy, c); break;
#endif
#if BMS_AQUAMETER_ON
    case BMS_AQUAMETER: good = aq_connect(copy, c); break;
#endif
#if BMS_BUETTNER_ON
    case BMS_BUETTNER: good = bu_connect(copy, c); break;
#endif
#if BMS_CTEK_ON
    case BMS_CTEK: good = ctek_connect(copy, c); break;
#endif
#if BMS_ECTIVE_ON
    case BMS_ECTIVE: good = ective_connect(copy, c); break;
#endif
#if BMS_TBS_ON
    case BMS_TBS: good = tbs_connect(copy, c); break;
#endif
#if BMS_INTACT_ON
    case BMS_INTACT: good = intact_connect(copy, c); break;
#endif
#if BMS_INDUS_ON
    case BMS_INDUS: good = indus_connect(copy, c); break;
#endif
    default: logf("%s: Akku-Typ %s ist in dieser Firmware nicht eingebaut", copy.name.c_str(), bms_model_text(copy.model));
  }
  NimBLEClient *dead = nullptr;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) {
      dead = c;   // waehrenddessen entfernt
    } else {
      b->model_text = copy.model_text;
      b->serial = copy.serial;
      b->firmware = copy.firmware;
      b->wr = copy.wr;
      b->next_poll = copy.next_poll;
      b->wr_resp = copy.wr_resp;
      b->cf_proto = copy.cf_proto;   // Dometic CFX
      b->cf_st = copy.cf_st;
      b->cf_sub = 0;
      b->cf_acks = 0;
      b->bu_crd = copy.bu_crd;   // Büttner: Kredit-/MTU-Schreibkanaele (bu_tx/bu_mtuval kommen per Indicate auf b)
      b->bu_mtu = copy.bu_mtu;
      if (copy.hv) b->hv = copy.hv;
      if (!good || !c->isConnected()) {
        dead = detach(*b);
        b->next_try = millis() + RETRY_MS;
        set_status(*b, "Verbunden, aber keine Werte – siehe Protokoll");
      } else if (!b->has) {
        set_status(*b, "Verbunden, warte auf Werte …");
      }
    }
  }
  kill(dead);
}

// Renogy-Modbus: Register lesen; Adresse 0xFF = Rundruf (das Geraet antwortet mit seiner eigenen Adresse)
static bool renogy_rd(const std::string &mac, NimBLERemoteCharacteristic *wr, uint8_t dev, uint16_t reg, uint16_t cnt,
                      std::string &d, int tries = 2) {
  s_mb_addr = dev == 0xFF ? 0 : dev;
  uint8_t req[8] = {dev, 0x03, (uint8_t)(reg >> 8), (uint8_t)reg, (uint8_t)(cnt >> 8), (uint8_t)cnt, 0, 0};
  uint16_t c = mb_crc(req, 6);
  req[6] = c & 0xFF;
  req[7] = c >> 8;
  for (int attempt = 0; attempt < tries; attempt++)
    if (pq_ask(mac, wr, req, 8, 2, (uint8_t)(cnt * 2), d, 2500)) return true;
  return false;
}

// Renogy-Modbus: ein Register schreiben (FC 06); die Antwort (Echo) wird nicht ausgewertet – danach zuruecklesen
static bool renogy_wr(const std::string &mac, NimBLERemoteCharacteristic *wr, uint8_t dev, uint16_t reg, uint16_t val) {
  uint8_t req[8] = {dev, 0x06, (uint8_t)(reg >> 8), (uint8_t)reg, (uint8_t)(val >> 8), (uint8_t)val, 0, 0};
  uint16_t c = mb_crc(req, 6);
  req[6] = c & 0xFF;
  req[7] = c >> 8;
  bool resp = false;
  {
    Lock l;
    Bat *b = find_mac(mac);
    resp = b && b->wr_resp;
  }
  return pq_write(wr, req, 8, resp);
}

static std::string renogy_text(const std::string &d) {   // Modellname aus Registern (Leerzeichen/Nullen weg)
  std::string s;
  for (char ch : d)
    if (ch > 0x20 && ch < 0x7F) s += ch;
    else if (ch == ' ' && !s.empty()) s += ch;
  while (!s.empty() && s.back() == ' ') s.pop_back();
  return s;
}

// Ladephase Renogy -> Victron-Nummerierung (victron_state_text). Werte wie die Renogy-App 1.10.86: Laderegler 0..14,
// DC-DC-Lader 0..10 (8 = nur Lichtmaschine, 9 = Rueckwaertsladen, 10 = Hybrid)
static int renogy_state(uint8_t s, bool dcc) {
  switch (s) {
    case 0: return 0;   // aus
    case 7: return 0;   // deaktiviert
    case 8: return dcc ? 3 : 0;   // DC-DC: nur Lichtmaschine -> Bulk; Laderegler: laedt nicht
    case 1:             // aktiv
    case 2:             // MPPT
    case 6:             // Strombegrenzung
    case 9:             // Bulk (DC-DC: Rueckwaertsladen)
    case 14: return 3;  // Konstantspannung/-strom
    case 10: return dcc ? 3 : 4;  // Absorption (DC-DC: Hybrid)
    case 3:
    case 12: return 7;  // Ausgleichsladung
    case 4: return 4;   // Boost -> Absorption
    case 5:
    case 13: return 5;  // Erhaltung
    default: return -1;
  }
}

static bool model_unread(const std::string &mac, BmsModel m) {   // Modellname noch nicht aus dem Geraet gelesen
  Lock l;
  Bat *b = find_mac(mac);
  return b && (b->model_text.empty() || b->model_text == bms_model_text(m));
}
static void set_model_text(const std::string &mac, const std::string &t) {
  if (t.empty()) return;
  Lock l;
  Bat *b = find_mac(mac);
  if (b) b->model_text = "Renogy " + t;
}

// Powerstation am Modellnamen: "RPS5080AA-PCS-G1-DE" (Renogy 500), Grossbuchstaben
static bool renogy_is_ps(const std::string &u) {
  return u.rfind("RPS", 0) == 0 || u.find("-PCS") != std::string::npos;
}

// BT-1/BT-2 bzw. Geraet mit eingebautem Bluetooth: Geraeteart klaeren wie die Renogy-App 1.10.86. Modell lesen
// (Register 12): RPS…/…-PCS-… Powerstation, RBC…/DCC… DC-DC-Lader, sonst Laderegler. Kein Modell: Wechselrichter
// suchen (Modell in 0x10D7 an Adresse 0xFF, 0x01, 0x20, enthaelt "IN"/"IV"), dann Akku-Register 0x13B2 an 0x30.
// Ergebnis wird gespeichert.
static BmsModel renogy_resolve(const std::string &mac, NimBLERemoteCharacteristic *wr, std::string &d) {
  BmsModel m = BMS_RENOGY_BT;
  std::string txt;
  uint8_t rid = 0;
  if (renogy_rd(mac, wr, 0xFF, 12, 8, d) && d.size() >= 16 && !renogy_text(d.substr(0, 16)).empty()) {
    txt = renogy_text(d.substr(0, 16));
    std::string u = upper(txt);
    bool dcc = u.rfind("DCC", 0) == 0 || u.rfind("RBC", 0) == 0;
    m = renogy_is_ps(u) ? BMS_RENOGY_PS : dcc ? BMS_RENOGY_DCC : BMS_RENOGY_SOLAR;
  } else {
    for (uint8_t a : {(uint8_t)0xFF, (uint8_t)0x01, (uint8_t)0x20}) {
      if (!renogy_rd(mac, wr, a, 0x10D7, 8, d, 1) || d.size() < 16) continue;
      std::string t = renogy_text(d.substr(0, 16)), u = upper(t);
      if (u.find("IN") == std::string::npos && u.find("IV") == std::string::npos) continue;
      m = BMS_RENOGY_INV;
      txt = t;
      rid = a;
      break;
    }
    if (m == BMS_RENOGY_BT && renogy_rd(mac, wr, 0x30, 0x13B2, 7, d, 1)) m = BMS_RENOGY;
  }
  if (m == BMS_RENOGY_BT) return m;
  Lock l;
  Bat *b = find_mac(mac);
  if (b) {
    b->model = m;
    if (rid) b->rid = rid;
    b->model_text = txt.empty() ? std::string(bms_model_text(m)) : "Renogy " + txt;
    save();
    s_ver++;
    logf("%s: erkannt als %s%s%s", b->name.c_str(), bms_model_text(m), txt.empty() ? "" : ", Modell ", txt.c_str());
  }
  return m;
}

// Bis 0.2.32 wurde eine Powerstation am BT-TH-Namen als Laderegler gespeichert: am Modellnamen erkennen und umstellen
static BmsModel renogy_solar_ps(const std::string &mac, NimBLERemoteCharacteristic *wr, std::string &d) {
  std::string txt;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return BMS_RENOGY_SOLAR;
    txt = b->model_text;
  }
  if (txt.empty() || txt == bms_model_text(BMS_RENOGY_SOLAR)) {   // Modell noch nicht gelesen
    if (!renogy_rd(mac, wr, 0xFF, 12, 8, d, 1) || d.size() < 16) return BMS_RENOGY_SOLAR;
    txt = renogy_text(d.substr(0, 16));
  } else if (txt.rfind("Renogy ", 0) == 0) {
    txt = txt.substr(7);
  }
  if (!renogy_is_ps(upper(txt))) return BMS_RENOGY_SOLAR;
  Lock l;
  Bat *b = find_mac(mac);
  if (b) {
    b->model = BMS_RENOGY_PS;
    b->model_text = "Renogy " + txt;
    save();
    s_ver++;
    logf("%s: erkannt als %s, Modell %s", b->name.c_str(), bms_model_text(BMS_RENOGY_PS), txt.c_str());
  }
  return BMS_RENOGY_PS;
}

// Diagnose "renogy scan": Registerbereiche der bekannten Renogy-Geraete (Laderegler, Akku, Wechselrichter) roh ins
// Debug-Log, je Zeile 16 Register hex. Fuer Geraete ohne bekannten Registerplan (z. B. Powerstations).
static volatile bool s_rn_scan = false;
void bms_renogy_scan() {
  s_rn_scan = true;
  logf("Renogy: Register werden beim naechsten Abruf eines Renogy-Geraets ausgelesen (dauert bis 1 min)");
}
static void renogy_scan_line(uint8_t dev, uint16_t reg, const std::string &d, int cnt) {
  char line[110];
  int n = snprintf(line, sizeof(line), "%04X:", reg);
  for (int k = 0; k < cnt && 2 * k + 1 < (int)d.size(); k++)
    n += snprintf(line + n, sizeof(line) - n, " %02X%02X", (uint8_t)d[2 * k], (uint8_t)d[2 * k + 1]);
  logf("  %02X/%s", dev, line);
}
// Je Block 32 Register; antwortet der Block nicht (ein ungueltiges Register verwirft die ganze Anfrage), in Stuecken zu
// 8 nachfragen. Dauert bei vielen leeren Bereichen einige Minuten (je Fehlversuch 2,5 s).
static void renogy_scan(const std::string &mac, NimBLERemoteCharacteristic *wr, std::string &d) {
  static const struct { uint8_t dev; uint16_t reg; } R[] = {
      {0xFF, 0x0000}, {0xFF, 0x0020}, {0xFF, 0x0040}, {0xFF, 0x0100}, {0xFF, 0x0120}, {0xFF, 0x0140}, {0xFF, 0x0160},
      {0xFF, 0x0200}, {0xFF, 0x0220}, {0xFF, 0x0300}, {0xFF, 0xE000}, {0xFF, 0xE020}, {0xFF, 0xE040}, {0xFF, 4000},
      {0xFF, 4300}, {0xFF, 4400}, {0xFF, 5000}, {0xFF, 5042}, {0x30, 5042}};
  logf("Renogy-Register (%s), je Zeile ab der genannten Adresse:", mac.c_str());
  // zuerst genau die Abfragen der Renogy-App fuer Powerstations ("Phoenix", typeId 20)
  static const struct { uint16_t reg, cnt; } P[] = {{0x000C, 16}, {0x001C, 2}, {0x0020, 9}, {0x0100, 33}, {0x0104, 33},
                                                     {0x0120, 1}, {0xE001, 17}, {0xE005, 13}};
  for (const auto &p : P) {
    if (!renogy_rd(mac, wr, 0xFF, p.reg, p.cnt, d, 1) || (int)d.size() < 2 * p.cnt) {
      logf("  FF/%04X x%u: keine Antwort", p.reg, p.cnt);
      continue;
    }
    for (int o = 0; o < p.cnt; o += 16)
      renogy_scan_line(0xFF, p.reg + o, d.substr(2 * o), p.cnt - o < 16 ? p.cnt - o : 16);
  }
  for (const auto &r : R) {
    if (renogy_rd(mac, wr, r.dev, r.reg, 32, d, 1) && d.size() >= 64) {
      renogy_scan_line(r.dev, r.reg, d.substr(0, 32), 16);
      renogy_scan_line(r.dev, r.reg + 16, d.substr(32, 32), 16);
      continue;
    }
    int got = 0;
    for (int p = 0; p < 4; p++) {
      uint16_t reg = r.reg + 8 * p;
      if (renogy_rd(mac, wr, r.dev, reg, 8, d, 1) && d.size() >= 16) {
        renogy_scan_line(r.dev, reg, d, 8);
        got++;
      }
    }
    if (!got) logf("  %02X/%04X..%04X: keine Antwort", r.dev, r.reg, r.reg + 31);
  }
  logf("Renogy-Register: fertig");
}

bool bms_want_poll() {
  if (!s_mtx) return false;
  Lock l;
  uint32_t now = millis();
  for (auto &b : s_bats)
    if (b.connected && b.wr && (int32_t)(now - b.next_poll) >= 0) return true;
  return false;
}

#if BMS_HEATER_ON
// ---- Dieselheizung (Protokoll: docs/protokolle/dieselheizung_ble.md; nach Spettacolo83/diesel-heater-ble, MIT)
// Sicherheit: nur Ein/Aus, Stufe, Solltemperatur; >= 600 ms zwischen Befehlen; bei Fehlercode nur noch "aus".
namespace {
struct HeatVals {
  int on = -1, step = -1, mode = -1, level = -1, set = -1, err = 0, co = -1;
  float volt = NAN, cab = NAN, kase = NAN;
};
}  // namespace
static int16_t s16(int v) { return (int16_t)(uint16_t)v; }
// Rahmen auswerten; false = kein bekannter Rahmen
static bool heat_parse(const std::string &rx, HeatVals &h) {
  std::string d = rx;
  size_t n = d.size();
  if (n < 17) return false;
  auto u = [&](int i) -> int { return (uint8_t)d[i]; };
  uint16_t head = u(0) << 8 | u(1);
  if (head == 0xABBA && n >= 21) {   // HeaterCC/AirHeater
    int st = u(4), mode = u(5);
    h.on = st == 0x01 ? 1 : 0;
    h.step = st == 0x01 ? 3 : st == 0x02 ? 4 : st == 0x04 ? 6 : 0;
    if (mode == 0xFF) {
      h.err = u(6);
    } else {
      h.mode = mode == 0 ? 1 : 2;
      if (h.mode == 1) h.level = u(6);
      else h.set = u(6);
    }
    h.volt = u(9);
    h.cab = u(11) - (u(10) == 1 ? 22 : 30);
    h.kase = u(12) << 8 | u(13);
    return true;
  }
  bool enc = false;
  if (n >= 48 && head != 0xAA55 && head != 0xAA66) {   // verschluesselt: 6 x 8 Byte XOR "password"
    static const uint8_t K[8] = {'p', 'a', 's', 's', 'w', 'o', 'r', 'd'};
    for (int i = 0; i < 48; i++) d[i] ^= K[i % 8];
    head = u(0) << 8 | u(1);
    enc = true;
    n = 48;
  }
  if (head != 0xAA55 && head != 0xAA66) return false;
  h.on = u(3);
  h.step = u(5);
  h.mode = u(8);
  if (!enc && head == 0xAA55) {
    h.err = u(4);
    if (h.mode == 1) h.level = u(9);
    else h.level = u(10) + 1;
    if (h.mode == 2) h.set = u(9);
    h.volt = (u(12) << 8 | u(11)) / 10.0f;
    h.kase = s16(u(14) << 8 | u(13));
    h.cab = s16(u(16) << 8 | u(15));
  } else if (!enc) {   // AA66
    h.err = u(4);
    if (h.mode == 1) h.level = u(9);
    if (h.mode == 2) h.set = u(9);
    h.volt = (u(12) << 8 | u(11)) / 10.0f;
    int kr = u(14) << 8 | u(13);
    h.kase = kr > 350 ? kr / 10.0f : kr;
    h.cab = u(15);
  } else {   // verschluesselt (AA55 bzw. AA66)
    h.err = head == 0xAA66 ? u(35) : u(4);
    h.level = u(10);
    h.set = u(9);
    if (head == 0xAA66 && u(27) == 1) h.set = (int)lroundf((h.set - 32) * 5 / 9.0f);
    h.volt = (u(11) << 8 | u(12)) / 10.0f;
    h.kase = s16(u(13) << 8 | u(14));
    h.cab = s16(u(32) << 8 | u(33)) / 10.0f;
    if (u(37) == 1) h.co = u(38) << 8 | u(39);
  }
  if (h.level < 1 || h.level > 10) h.level = -1;
  if (h.set < 8 || h.set > 36) h.set = -1;
  return true;
}
// ---- Booyood V2.1 "FE AA" (Nordkapp u. a., App Booyood): Protokollwissen aus der App, eigene Umsetzung.
// Erkennung: Auf die erste Abfrage (AA 55 …) antwortet die Heizung mit "AA 77 VER [GERAETETYP LE16 bei VER 10]".
// Rahmen: FE AA VER 00 LEN(LE16, ganzer Rahmen) CMD1 CMD2 [GERAETETYP LE16] DATEN SUM (Summe aller Bytes davor).
// Beide Richtungen doppelt XOR-verschluesselt: "passwordA2409PW" und die MAC der Heizung (gross, ohne Doppelpunkte).
// Antworten tragen CMD1 | 0x80. Befehle: 06 00 Anmelden (PIN%100, PIN/100; Antwort Byte 8 = 1 ok), 00 00 Status,
// 01 01 Ein bzw. Aendern (Modus, Parameter, Restlaufzeit LE16 FFFF = unbegrenzt), 01 00 Aus (mit 4 Byte: nur Startwerte).
static void v21_crypt(std::string &d, const std::string &mac) {
  static const char K1[] = "passwordA2409PW";   // 15 Zeichen
  char k2[13];
  size_t n2 = 0;
  for (char ch : mac)
    if (ch != ':' && n2 < 12) k2[n2++] = (char)toupper((unsigned char)ch);
  for (size_t i = 0; i < d.size(); i++) {
    d[i] ^= K1[i % 15];
    if (n2) d[i] ^= k2[i % n2];
  }
}
static std::string v21_frame(uint8_t ver, uint16_t dt, uint8_t c1, uint8_t c2, const uint8_t *data, size_t n) {
  size_t len = 8 + (dt ? 2 : 0) + n + 1;
  std::string f;
  f += (char)0xFE;
  f += (char)0xAA;
  f += (char)ver;
  f += (char)0;
  f += (char)(len & 0xFF);
  f += (char)(len >> 8);
  f += (char)c1;
  f += (char)c2;
  if (dt) {
    f += (char)(dt & 0xFF);
    f += (char)(dt >> 8);
  }
  if (n) f.append((const char *)data, n);
  unsigned s = 0;
  for (char ch : f) s += (uint8_t)ch;
  f += (char)(s & 0xFF);
  return f;
}
// Senden, auf die Antwort mit CMD1 | 0x80 warten (bis 2,5 s); out = entschluesselter Rahmen
static bool v21_ask(const std::string &mac, NimBLERemoteCharacteristic *wr, uint8_t ver, uint16_t dt, uint8_t c1,
                    uint8_t c2, const uint8_t *data, size_t n, std::string &out) {
  std::string f = v21_frame(ver, dt, c1, c2, data, n);
  v21_crypt(f, mac);
  bool resp;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    b->rx.clear();
    resp = b->wr_resp;
  }
  if (!pq_write(wr, (const uint8_t *)f.data(), f.size(), resp)) return false;
  uint32_t t0 = millis();
  std::string rx;
  while (millis() - t0 < 2500) {
    delay(30);
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return false;
      rx = b->rx;
    }
    if (rx.size() < 9) continue;
    std::string d = rx;
    v21_crypt(d, mac);   // jeder Rahmen beginnt beim Schluessel von vorn
    size_t len = (uint8_t)d[4] | (uint8_t)d[5] << 8;
    if ((uint8_t)d[0] != 0xFE || (uint8_t)d[1] != 0xAA || len < 9 || len > 300) break;   // kein V2.1-Rahmen
    if (d.size() < len) continue;                                                       // Rest kommt noch
    unsigned s = 0;
    for (size_t i = 0; i + 1 < len; i++) s += (uint8_t)d[i];
    if ((s & 0xFF) != (uint8_t)d[len - 1]) break;
    if ((uint8_t)d[6] != (uint8_t)(c1 | 0x80)) {   // anderer Rahmen (z. B. ungefragter Status): weglegen, weiter warten
      Lock l;
      Bat *b = find_mac(mac);
      if (b && b->rx.size() >= len) b->rx.erase(0, len);
      continue;
    }
    d.resize(len);
    out = d;
    return true;
  }
  pq_note((const uint8_t *)f.data(), f.size(), true, rx);
  return false;
}
// Status (Antwort 80 00): Byte-Nummern ab Rahmenbeginn; mit Geraetetyp ruecken die Daten ab Byte 8 um 2 weiter
static bool v21_status(const std::string &d, uint16_t dt, HeatVals &h) {
  size_t o = dt ? 2 : 0;
  if (d.size() < 30 + o) return false;
  auto u = [&](size_t i) -> int { return (uint8_t)d[i >= 8 ? i + o : i]; };
  auto le = [&](size_t i) -> int { return u(i) | u(i + 1) << 8; };
  int st = u(10), mode = u(11), par = u(12), step = u(14), fd = u(15), fc = u(16);
  bool fahrenheit = (u(17) & 0x0F) == 1;
  h.on = st == 2 || st == 5 || st == 6;   // wie die App: Ein, Standby, Fehler gelten als eingeschaltet
  h.step = st == 2 ? step : st == 3 ? 4 : 0;
  if (mode == 2 || mode == 5 || mode == 6) {   // Temperatur, Einmal, Konstanttemperatur
    h.mode = 2;
    h.set = fahrenheit ? (int)lroundf((par - 32) * 5 / 9.0f) : par;
  } else {                                      // Stufe, Lueftung, Plus
    h.mode = 1;
    h.level = par;
  }
  // fault_code >= 128 nennt nur die Fehlertabelle (XMZ/TY/JW), der Fehler selbst steht in fault_display Bit 0-5.
  // Code 0 = kein Fehler (Nordkapp meldet dauerhaft 0x81 mit Code 0, die App zeigt dann keinen Fehler – Issue #4).
  h.err = fc >= 128 ? (fd & 0x3F) : 0;
  float cab = (int16_t)le(18);
  h.cab = fahrenheit ? (cab - 32) * 5 / 9.0f : cab;
  int v = le(23);
  if (v && v != 0xFFFF) h.volt = v / 10.0f;   // 0 = meldet diese Heizung nicht (Nordkapp)
  h.kase = (int16_t)le(25) / 10.0f;
  int co = le(27);
  if (co && co != 0xFFFF) h.co = co / 10;
  if (h.level < 1 || h.level > 10) h.level = -1;
  if (h.set < 8 || h.set > 36) h.set = -1;
  return true;
}
// Schreiben, dann bis 2,5 s auf einen vollstaendigen Rahmen warten
static bool heat_ask(const std::string &mac, NimBLERemoteCharacteristic *wr, const uint8_t *req, HeatVals &h,
                     std::string *aa77 = nullptr) {
  bool resp;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    b->rx.clear();
    resp = b->wr_resp;
  }
  if (!pq_write(wr, req, 8, resp)) return false;
  uint32_t t0 = millis(), last = 0;
  size_t seen = 0;
  while (millis() - t0 < 2500) {
    delay(30);
    std::string rx;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return false;
      rx = b->rx;
    }
    if (rx.size() != seen) {
      seen = rx.size();
      last = millis();
    } else if (aa77 && seen >= 3 && (uint8_t)rx[0] == 0xAA && (uint8_t)rx[1] == 0x77 && millis() - last > 150) {
      *aa77 = rx;   // Booyood V2.1: Heizung spricht das neue Protokoll "FE AA"
      return false;
    } else if (seen >= 17 && millis() - last > 150) {   // Rahmen komplett (kurz nichts mehr gekommen)
      if (heat_parse(rx, h)) return true;
      pq_note(req, 8, true, rx);
      return false;
    }
  }
  Lock l;
  Bat *b = find_mac(mac);
  pq_note(req, 8, true, b ? b->rx : std::string());
  return false;
}
// Werte der Heizung uebernehmen und erledigte Wuensche loeschen (alle Protokolle)
static bool heat_store(const std::string &mac, const HeatVals &h, int w_pwr, int w_lvl, int w_tmp) {
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return false;
  if (b->want_pwr == w_pwr) b->want_pwr = -1;
  if (b->want_lvl == w_lvl) b->want_lvl = -1;
  if (b->want_tmp == w_tmp) b->want_tmp = -1;
  if (!b->has || h.err != b->ht_err) logf("%s: %s, Fehler %d, %.1f V, innen %.0f °C", b->name.c_str(), h.on ? "an" : "aus", h.err, h.volt, h.cab);
  b->ht_on = h.on;
  b->ht_step = h.step;
  if (h.mode >= 0) b->ht_mode = h.mode;
  if (h.level > 0) b->ht_level = h.level;
  if (h.set > 0) b->ht_set = h.set;
  b->ht_err = h.err;
  b->ht_co = h.co;
  b->ht_case = h.kase;
  b->temp = h.cab;
  b->volt = h.volt;
  return true;
}
// Diagnose (Beta): entschluesselten V2.1-Rahmen ins Protokoll (Fehlersuche), hoechstens 40 Byte
static void v21_dump(const char *what, const std::string &d) {
  char t[3 * 40 + 1];
  size_t k = 0;
  t[0] = 0;
  for (size_t i = 0; i < d.size() && i < 40; i++) k += snprintf(t + k, sizeof(t) - k, "%02X ", (uint8_t)d[i]);
  logf("Dieselheizung (V2.1) %s: %s", what, t);
}
// Booyood V2.1: anmelden, Status, gewuenschte Aenderungen senden
// pin: PIN aus dem Feld (-1 = keine). Anmelden erst damit, abgelehnt dann mit 1234 (ab Werk) – das Feld PIN dient auch
// der Bluetooth-Kopplung, die bei manchen Heizungen eine andere Zahl braucht (Nordkapp: 0000)
static bool heater_poll_v21(const std::string &mac, NimBLERemoteCharacteristic *wr, int pin, uint8_t ver, uint16_t dt,
                            int w_pwr, int w_lvl, int w_tmp) {
  std::string d;
  size_t o = dt ? 2 : 0;
  auto login = [&](int pk) {
    const uint8_t pw[2] = {(uint8_t)(pk % 100), (uint8_t)(pk / 100)};
    return v21_ask(mac, wr, ver, dt, 0x06, 0x00, pw, 2, d) && !(d.size() > 8 + o + 1 && (uint8_t)d[8 + o] != 1);
  };
  if (!(pin >= 0 && login(pin)) && !(pin != 1234 && login(1234))) {
    logf("Dieselheizung (V2.1): Anmeldung abgelehnt – im Feld PIN die PIN der Booyood-App eintragen (ab Werk 1234)");
    return false;
  }
  HeatVals h;
  if (!v21_ask(mac, wr, ver, dt, 0x00, 0x00, nullptr, 0, d) || !v21_status(d, dt, h)) return false;
  {
    bool neu;
    {
      Lock l;
      Bat *b = find_mac(mac);
      neu = b && (!b->has || b->ht_on != h.on || b->ht_err != h.err);
    }
    if (neu) v21_dump("Status", d);   // nur bei Aenderung An/Aus/Fehler – sonst laeuft das Protokoll voll
  }
  bool chg_t = w_tmp >= 8 && w_tmp <= 36, chg_l = !chg_t && w_lvl >= 1 && w_lvl <= 10;
  int mode = chg_t ? 2 : chg_l ? 1 : (h.mode == 2 ? 2 : 1);
  int par = chg_t ? w_tmp : chg_l ? w_lvl : (mode == 2 ? h.set : h.level);
  if (par < 1) par = mode == 2 ? 22 : 5;
  bool want_on = w_pwr >= 0 ? w_pwr == 1 : h.on == 1;
  const uint8_t run[4] = {(uint8_t)mode, (uint8_t)par, 0xFF, 0xFF};   // Restlaufzeit FFFF = unbegrenzt
  bool sent = true;
  if (want_on && h.err == 0 && (!h.on || chg_t || chg_l)) {   // einschalten bzw. Modus/Stufe/Temperatur aendern
    bool a = v21_ask(mac, wr, ver, dt, 0x01, 0x01, run, 4, d);
    logf("Dieselheizung (V2.1): %s, Modus %d, %d", h.on ? "aendern" : "einschalten", mode, par);
    if (a) v21_dump("Antwort", d);
    else logf("Dieselheizung (V2.1): keine Antwort auf den Befehl");
  } else if (!want_on && h.on && w_pwr == 0) {
    bool a = v21_ask(mac, wr, ver, dt, 0x01, 0x00, nullptr, 0, d);
    logf("Dieselheizung (V2.1): ausschalten");
    if (a) v21_dump("Antwort", d);
    else logf("Dieselheizung (V2.1): keine Antwort auf den Befehl");
  } else if (!want_on && (chg_t || chg_l)) {   // aus: nur Startwerte fuer das naechste Einschalten merken
    v21_ask(mac, wr, ver, dt, 0x01, 0x00, run, 4, d);
  } else {
    sent = false;
    if (want_on && !h.on && h.err && w_pwr == 1)
      logf("Dieselheizung (V2.1): Fehler %d aktiv – Einschalten gesperrt", h.err);
  }
  if (sent) {
    delay(700);
    if (v21_ask(mac, wr, ver, dt, 0x00, 0x00, nullptr, 0, d)) v21_status(d, dt, h);
  }
  return heat_store(mac, h, w_pwr, w_lvl, w_tmp);
}
// ---- Hcalory MVP2 (TB3, HBU1S …; Protokollwissen aus Justinwb86/hcalory-tb3-ble und Acropolis9064/hcalory-hbu1s-ble-
// control, beide MIT, eigene Umsetzung; docs/protokolle/dieselheizung_ble.md). Rahmen: 00 02 00 01 00 01 00 LEN KOERPER SUM,
// LEN = Laenge Koerper + 1, SUM = Summe Koerper & 0xFF. Koerper beginnt mit der Kennung (z. B. 04 00 00 09 = Aktion).
static std::string mvp_cmd(const uint8_t *body, size_t n) {
  std::string f("\x00\x02\x00\x01\x00\x01\x00", 7);
  f += (char)(n + 1);
  unsigned sum = 0;
  for (size_t i = 0; i < n; i++) {
    f += (char)body[i];
    sum += body[i];
  }
  f += (char)(sum & 0xFF);
  return f;
}
static std::string mvp_action(uint8_t a) {   // 00 Abfrage, 01 aus, 02 an, 05 Auto-Start-Stopp, 06 Temperatur-, 07 Stufenbetrieb
  uint8_t b[13] = {0x04, 0x00, 0x00, 0x09, 0, 0, 0, 0, 0, 0, 0, 0, a};
  return mvp_cmd(b, 13);
}
// Statusmeldung (43 Byte, 00 01 00 01 …) im Empfangspuffer suchen
static bool mvp_status(const std::string &rx, HeatVals &h) {
  for (size_t i = 0; i + 43 <= rx.size(); i++) {
    const uint8_t *d = (const uint8_t *)rx.data() + i;
    if (d[0] != 0x00 || d[1] != 0x01 || d[2] != 0x00 || d[3] != 0x01) continue;
    size_t total = 8 + d[7];
    if (total < 43 || i + total > rx.size()) continue;
    unsigned sum = 0;
    for (size_t k = 8; k + 1 < total; k++) sum += d[k];
    if ((sum & 0xFF) != d[total - 1]) continue;
    bool fahr = d[37] == 1;
    auto temp = [&](int sign, int at) {
      float v = (int16_t)(d[at] << 8 | d[at + 1]) / 10.0f;
      if (d[sign] == 1 && v > 0) v = -v;
      return fahr ? (v - 32) * 5 / 9 : v;
    };
    uint8_t run = d[20], hi = run >> 4, lo = run & 0x0F;
    h.on = hi == 0x8 || hi == 0xC ? 1 : 0;
    h.step = hi == 0x4 ? 4 : hi == 0xC ? 6 : hi == 0x8 ? (lo == 3 || lo == 1 ? 2 : lo == 7 ? 0 : 3) : 0;
    h.err = hi == 0xF ? (d[22] ? d[22] : 1) : 0;
    h.mode = d[21] == 1 ? 2 : d[21] == 2 ? 1 : -1;   // 2 Temperatur, 1 Stufe
    if (d[21] == 1 && hi != 0xF) h.set = fahr ? (int)lroundf((d[22] - 32) * 5 / 9.0f) : d[22];
    if (d[21] == 2 && hi != 0xF) h.level = d[22];
    h.volt = (d[24] << 8 | d[25]) / 10.0f;
    h.kase = temp(26, 27);   // Gehaeuse
    h.cab = temp(29, 30);    // Umgebung
    return true;
  }
  return false;
}
static bool mvp_ask(const std::string &mac, NimBLERemoteCharacteristic *wr, const std::string &cmd, HeatVals *h,
                    uint32_t ms = 2500) {
  bool resp;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    b->rx.clear();
    resp = b->wr_resp;
  }
  if (!pq_write(wr, (const uint8_t *)cmd.data(), cmd.size(), resp)) return false;
  if (!h) return true;
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    delay(40);
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    if (mvp_status(b->rx, *h)) return true;
  }
  return false;
}
static bool heater_poll_mvp(const std::string &mac, NimBLERemoteCharacteristic *wr, const std::string &pin, int w_pwr,
                            int w_lvl, int w_tmp) {
  // Anmelden mit der PIN (ab Werk 0000; jede Ziffer ein Byte) – nach jedem Verbinden
  uint8_t init[9] = {0x0c, 0x00, 0x00, 0x05, 0x01, 0, 0, 0, 0};
  std::string pd = pin.size() == 4 && pin.find_first_not_of("0123456789") == std::string::npos ? pin : "0000";
  for (int i = 0; i < 4; i++) init[5 + i] = (uint8_t)(pd[i] - '0');
  mvp_ask(mac, wr, mvp_cmd(init, 9), nullptr);
  delay(300);
  HeatVals h;
  if (!mvp_ask(mac, wr, mvp_action(0x00), &h)) {
    logf("Hcalory: keine Statusmeldung – PIN falsch (ab Werk 0000)? App getrennt?");
    return false;
  }
  bool sent = false;
  bool chg_t = w_tmp >= 8 && w_tmp <= 36, chg_l = !chg_t && w_lvl >= 1 && w_lvl <= 10;
  if (w_pwr == 1 && h.on != 1 && h.err == 0) {
    sent |= mvp_ask(mac, wr, mvp_action(0x02), nullptr);
    delay(800);
    h.on = 1;
  } else if (w_pwr == 0 && h.on == 1) {
    sent |= mvp_ask(mac, wr, mvp_action(0x01), nullptr);
    delay(500);
  } else if (w_pwr == 1 && h.err) {
    logf("Hcalory: Fehler %d aktiv – Einschalten gesperrt", h.err);
  }
  if (h.on == 1 && w_pwr != 0) {   // Modus wechselt die Heizung nur im Betrieb
    if (chg_t) {
      if (h.mode != 2) { sent |= mvp_ask(mac, wr, mvp_action(0x06), nullptr); delay(500); }
      uint8_t t[6] = {0x06, 0x00, 0x00, 0x02, (uint8_t)w_tmp, 0x00};
      sent |= mvp_ask(mac, wr, mvp_cmd(t, 6), nullptr);
      delay(500);
    } else if (chg_l) {
      if (h.mode != 1) { sent |= mvp_ask(mac, wr, mvp_action(0x07), nullptr); delay(500); }
      uint8_t g[5] = {0x07, 0x00, 0x00, 0x01, (uint8_t)w_lvl};
      sent |= mvp_ask(mac, wr, mvp_cmd(g, 5), nullptr);
      delay(500);
    }
  }
  if (sent) {
    logf("Hcalory: Befehl gesendet");
    HeatVals h2;
    if (mvp_ask(mac, wr, mvp_action(0x00), &h2)) h = h2;
  }
  return heat_store(mac, h, w_pwr, w_lvl, w_tmp);
}

#if BMS_AUTOTERM_ON
// ---- Autoterm Air 2D/4D ueber den originalen Bluetooth-Adapter (Protokoll src/autoterm_proto.h, docs/protokolle/
// autoterm_uart.md). Sicherheit: nur Ein/Aus, Stufe, Solltemperatur. Entsperren, Pumpe fuellen und Geblaese-Test der App
// sind bewusst NICHT eingebaut (umgehen Schutzfunktionen). Bei Fehler nur noch "aus".
// Rahmen senden; mit out: bis ms auf die Antwort der Heizung (Absender 04, gleicher Befehl) warten, Nutzdaten nach out
static bool at_ask(const std::string &mac, NimBLERemoteCharacteristic *wr, uint8_t cmd, const uint8_t *pl, uint8_t n,
                   std::string *out, uint32_t ms = 3000) {
  uint8_t f[7 + 8];
  if (n > 8) return false;
  size_t len = atp::frame(f, cmd, pl, n);
  bool resp;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    b->rx.clear();
    resp = b->wr_resp;
  }
  if (!pq_write(wr, f, len, resp)) {
    pq_note(f, len, false, std::string());
    return false;
  }
  if (!out) return true;
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    delay(40);
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    const std::string &rx = b->rx;   // Meldungen kommen in Stuecken; vollstaendige Rahmen heraussuchen
    for (size_t i = 0; i + 7 <= rx.size(); i++) {
      const uint8_t *d = (const uint8_t *)rx.data() + i;
      size_t fl = (size_t)d[2] + 7;
      if (d[0] != atp::PRE || i + fl > rx.size() || !atp::frame_ok(d, fl)) continue;
      if (d[1] == atp::FROM_HEATER && d[4] == cmd) {
        out->assign((const char *)d + 5, d[2]);
        return true;
      }
      i += fl - 1;
    }
  }
  Lock l;
  Bat *b = find_mac(mac);
  pq_note(f, len, true, b ? b->rx : std::string());
  return false;
}
// Statusdaten (st, mind. 10 Byte) und Einstellungen (se, 6 Byte oder leer) in HeatVals
static void at_vals(const std::string &st, const std::string &se, HeatVals &h) {
  auto u = [&](size_t i) -> uint8_t { return (uint8_t)st[i]; };
  uint8_t s = u(9);
  h.on = atp::is_on(s) ? 1 : 0;
  h.step = s == atp::ST_OFF ? 0 : s == atp::ST_STARTING ? 2 : s == atp::ST_RUN ? 3 : s == atp::ST_STOPPING ? 4
         : s == atp::ST_TEST ? 1 : s == atp::ST_VENT ? 6 : -1;
  h.err = u(2);
  h.volt = (u(5) << 8 | u(6)) / 10.0f;
  h.cab = u(4) != atp::T_NONE ? (float)(int8_t)u(4) : (float)(int8_t)u(3);   // externer Fuehler, sonst Heizung
  int fl = atp::flame_c(u(7), u(8));
  h.kase = fl > -1000 ? (float)fl : NAN;
  if (se.size() >= 6) {
    if ((uint8_t)se[2] == atp::M_POWER) {
      h.mode = 1;
      h.level = (uint8_t)se[5] <= 9 ? (uint8_t)se[5] + 1 : -1;   // Leistung 0..9 = Stufe 1..10
    } else {
      h.mode = 2;
      h.set = (uint8_t)se[3] >= 1 && (uint8_t)se[3] <= 30 ? (uint8_t)se[3] : -1;
    }
  }
}
static bool at_poll(const std::string &mac, NimBLERemoteCharacteristic *wr, int w_pwr, int w_lvl, int w_tmp) {
  at_ask(mac, wr, 0x1C, nullptr, 0, nullptr);   // Begruessung wie das Bedienteil nach dem Einschalten
  delay(150);
  std::string st, se;
  bool have_se = at_ask(mac, wr, atp::C_SET, nullptr, 0, &se) && se.size() >= 6;   // leer = Einstellungen lesen
  if (!at_ask(mac, wr, atp::C_STATUS, nullptr, 0, &st) || st.size() < 10) {
    logf("Autoterm: keine Statusmeldung – Adapter mit der Heizung verbunden? App noch verbunden?");
    return false;
  }
  HeatVals h;
  at_vals(st, have_se ? se : std::string(), h);
  uint8_t s = (uint8_t)st[9];
  bool sent = false;
  int keep_pwr = w_pwr;   // Wunsch, der erst spaeter erledigt werden kann, nicht loeschen
  bool chg_t = w_tmp >= 1 && w_tmp <= 36, chg_l = !chg_t && w_lvl >= 1 && w_lvl <= 10;
  if (w_pwr == 0 && h.on == 1) {
    sent = at_ask(mac, wr, atp::C_STOP, nullptr, 0, nullptr);
    logf("Autoterm: ausschalten");
  } else if (w_pwr == 1 && h.on != 1) {
    if (h.err) {
      logf("Autoterm: Fehler %d aktiv – Einschalten gesperrt", h.err);
    } else if (!have_se) {
      logf("Autoterm: Einstellungen nicht gelesen – Einschalten erst beim naechsten Versuch");
      keep_pwr = -2;
    } else if (s == atp::ST_STOPPING) {
      logf("Autoterm: kuehlt noch ab – Einschalten danach");
      keep_pwr = -2;
    }
  }
  if (have_se && h.err == 0 && w_pwr != 0 && (w_pwr == 1 || h.on == 1) && keep_pwr != -2) {
    // Neue Einstellungen aus den gelesenen: Laufzeit und Lueften so lassen, wie die Heizung sie meldet
    uint8_t cm = (uint8_t)se[2], ct = (uint8_t)se[3], cp = (uint8_t)se[5];
    uint8_t nm = cm, nt = ct >= 1 && ct <= 30 ? ct : 20, np = cp <= 9 ? cp : 4;
    if (chg_l) {
      nm = atp::M_POWER;
      np = (uint8_t)(w_lvl - 1);
    } else if (chg_t) {
      if (nm == atp::M_POWER) nm = atp::M_HEATER;
      nt = (uint8_t)(w_tmp < 1 ? 1 : w_tmp > 30 ? 30 : w_tmp);
    }
    uint8_t pl[6] = {(uint8_t)se[0], (uint8_t)se[1], nm, nt, (uint8_t)se[4], np};
    if (w_pwr == 1 && h.on != 1) {
      // Fuehler am Bedienteil braucht laufend dessen Temperatur (sonst Fehler 30) – beim Start ohne Bedienteil
      // deshalb den Fuehler der Heizung nehmen
      if (pl[2] == atp::M_PANEL) pl[2] = atp::M_HEATER;
      sent = at_ask(mac, wr, atp::C_START, pl, 6, nullptr);
      logf("Autoterm: einschalten (Betriebsart %d, %d °C, Leistung %d)", pl[2], pl[3], pl[5]);
    } else if (h.on == 1 && (chg_t || chg_l) && (nm != cm || nt != ct || np != cp)) {
      sent = at_ask(mac, wr, atp::C_SET, pl, 6, nullptr);
      logf("Autoterm: Einstellung (Betriebsart %d, %d °C, Leistung %d)", pl[2], pl[3], pl[5]);
    }
  }
  if (sent) {
    delay(1000);
    std::string st2, se2;
    bool s2 = at_ask(mac, wr, atp::C_SET, nullptr, 0, &se2) && se2.size() >= 6;
    if (at_ask(mac, wr, atp::C_STATUS, nullptr, 0, &st2) && st2.size() >= 10) {
      h = HeatVals();
      at_vals(st2, s2 ? se2 : std::string(), h);
      st = st2;
    }
  }
  {
    Lock l;
    if (Bat *b = find_mac(mac)) {
      const char *e = h.err ? atp::error_name((uint8_t)h.err) : nullptr;
      const char *p = atp::phase_name((uint8_t)st[0], (uint8_t)st[1]);
      b->bt_note = e ? e : (!h.err && p) ? p : "";
    }
  }
  if (keep_pwr == -2) return heat_store(mac, h, -2, -2, -2);   // Start verschoben: Wuensche behalten
  return heat_store(mac, h, w_pwr, w_lvl, w_tmp);
}
#endif

static bool heater_poll(const std::string &mac, NimBLERemoteCharacteristic *wr) {
  uint8_t hv, hver;
  uint16_t hdt;
  int pk = 1234, pin_v = -1, w_pwr, w_lvl, w_tmp;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    hv = b->hv;
    hver = b->hv_ver;
    hdt = b->hv_dt;
    int p = atoi(b->pin.c_str());   // Passkey der App (ab Werk 1234) im Feld PIN / Passwort
    if (p > 0 && p <= 9999) pk = p;
    // V2.1: PIN aus dem Feld auch als 0000 (manche Nordkapp koppeln per Bluetooth mit 0000, die App will 1234)
    if (!b->pin.empty() && b->pin.size() <= 4 && b->pin.find_first_not_of("0123456789") == std::string::npos) pin_v = p;
    w_pwr = b->want_pwr;
    w_lvl = b->want_lvl;
    w_tmp = b->want_tmp;
  }
  if (hv == 4) {   // Hcalory MVP2
    std::string pin;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return false;
      pin = b->pin;
    }
    return heater_poll_mvp(mac, wr, pin, w_pwr, w_lvl, w_tmp);
  }
#if BMS_AUTOTERM_ON
  if (hv == 5) return at_poll(mac, wr, w_pwr, w_lvl, w_tmp);
#endif
  auto vev = [&](uint8_t cmd, uint16_t arg, uint8_t *p) {
    p[0] = 0xAA; p[1] = 0x55; p[2] = pk / 100; p[3] = pk % 100; p[4] = cmd; p[5] = arg & 0xFF; p[6] = arg >> 8;
    p[7] = (p[2] + p[3] + p[4] + p[5] + p[6]) & 0xFF;
  };
  auto abba = [&](uint8_t c, uint8_t d1, uint8_t *p) {
    p[0] = 0xBA; p[1] = 0xAB; p[2] = 0x04; p[3] = c; p[4] = d1; p[5] = 0; p[6] = 0;
    p[7] = (p[0] + p[1] + p[2] + p[3] + p[4]) & 0xFF;
  };
  uint8_t q[8];
  std::string aa77;
  auto status = [&](HeatVals &h) {
    if (hv == 2) abba(0xCC, 0, q);
    else vev(1, 0, q);
    return heat_ask(mac, wr, q, h, hv == 2 ? nullptr : &aa77);
  };
  HeatVals h;
  if (hv != 3 && !status(h)) {
    if (aa77.empty()) return false;
    // Antwort "AA 77": Booyood V2.1 – Version, bei Version 10 dahinter der Geraetetyp (LE16); ab jetzt "FE AA"
    hver = (uint8_t)aa77[2];
    hdt = hver == 10 && aa77.size() >= 5 ? (uint16_t)((uint8_t)aa77[3] | (uint8_t)aa77[4] << 8) : 0;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return false;
      b->hv = 3;
      b->hv_ver = hver;
      b->hv_dt = hdt;
    }
    logf("Dieselheizung: Protokoll Booyood V2.1 erkannt (Version %d, Geraetetyp %d)", hver, hdt);
    hv = 3;
  }
  if (hv == 3) return heater_poll_v21(mac, wr, pin_v, hver, hdt, w_pwr, w_lvl, w_tmp);
  bool sent = false;
  auto send = [&](const uint8_t *p) {   // Befehl, dann Pause (Heizung nicht ueberfluten)
    bool resp;
    {
      Lock l;
      Bat *b = find_mac(mac);
      resp = b && b->wr_resp;
    }
    pq_write(wr, p, 8, resp);
    sent = true;
    delay(700);
  };
  if (w_pwr >= 0 && w_pwr != h.on && (h.err == 0 || w_pwr == 0)) {   // bei Fehler nur noch ausschalten
    if (hv == 2) abba(0xBB, 0xA1, q);   // HeaterCC: Umschalter – nur senden, wenn er wirklich wechseln soll
    else vev(3, w_pwr, q);
    send(q);
    logf("Dieselheizung: %s", w_pwr ? "einschalten" : "ausschalten");
  }
  if (h.err == 0 && w_lvl >= 1 && w_lvl <= 10 && w_lvl != h.level) {
    if (hv == 2) {   // Stufe nur schrittweise
      if (h.mode != 1) { abba(0xBB, 0xAD, q); send(q); }
      int cur = h.level > 0 ? h.level : w_lvl, steps = 0;
      while (cur != w_lvl && steps++ < 9) {
        abba(0xBB, w_lvl > cur ? 0xA2 : 0xA3, q);
        send(q);
        cur += w_lvl > cur ? 1 : -1;
      }
    } else {
      if (h.mode != 1) { vev(2, 1, q); send(q); }
      vev(4, w_lvl, q);
      send(q);
    }
  }
  if (h.err == 0 && w_tmp >= 8 && w_tmp <= 36 && w_tmp != h.set) {
    if (hv == 2) {
      if (h.mode != 2) { abba(0xBB, 0xAC, q); send(q); }
      abba(0xDB, w_tmp, q);
      send(q);
    } else {
      if (h.mode != 2) { vev(2, 2, q); send(q); }
      vev(4, w_tmp, q);
      send(q);
    }
  }
  if (sent) status(h);
  return heat_store(mac, h, w_pwr, w_lvl, w_tmp);
}
#endif

#if BMS_FRIDGE_ON
// ---- Kuehlbox (Protokoll: docs/protokolle/kuehlbox_ble.md; nach BrassMonkeyFridgeMonitor/bodega-ble, MIT)
// Rahmen FE FE LEN DATA… SUM16 (BE), SUM = Summe aller Bytes davor (manche Boxen: doppelte Summe)
static std::string fr_pkt(const uint8_t *data, size_t n) {
  std::string p = "\xFE\xFE";
  p += (char)(n + 2);
  p.append((const char *)data, n);
  unsigned s = 0;
  for (unsigned char ch : p) s += ch;
  p += (char)(s >> 8 & 0xFF);
  p += (char)(s & 0xFF);
  return p;
}
static bool fr_frame(const std::string &rx, std::string &out) {   // Daten nach LEN ohne Summe
  for (size_t i = 0; i + 5 <= rx.size(); i++) {
    if ((uint8_t)rx[i] != 0xFE || (uint8_t)rx[i + 1] != 0xFE) continue;
    size_t len = (uint8_t)rx[i + 2];
    if (i + 3 + len > rx.size() || len < 3) return false;
    unsigned s = 0;
    for (size_t k = i; k < i + 1 + len; k++) s += (uint8_t)rx[k];
    unsigned got = (uint8_t)rx[i + 1 + len] << 8 | (uint8_t)rx[i + 2 + len];
    if (got != (s & 0xFFFF) && got != ((s * 2) & 0xFFFF)) continue;
    out = rx.substr(i + 3, len - 2);
    return true;
  }
  return false;
}
static bool fr_ask(const std::string &mac, NimBLERemoteCharacteristic *wr, const std::string &pkt, uint8_t cmd,
                   std::string &out, uint32_t ms = 2500) {
  bool resp;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    b->rx.clear();
    resp = b->wr_resp;
  }
  if (!pq_write(wr, (const uint8_t *)pkt.data(), pkt.size(), resp)) return false;
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    delay(30);
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    std::string f;
    if (fr_frame(b->rx, f) && !f.empty() && (uint8_t)f[0] == cmd) {
      out = f.substr(1);
      return true;
    }
  }
  Lock l;
  Bat *b = find_mac(mac);
  pq_note((const uint8_t *)pkt.data(), pkt.size(), true, b ? b->rx : std::string());
  return false;
}
// Zweite Zone vorhanden? (IceCube/Plug-in Festivals: rechts -128 = keine)
static bool fr_two(const std::string &d) {
  return d.size() >= 27 && (int8_t)d[18] != -128 && (int8_t)d[26] != -128;
}
static bool fridge_poll(const std::string &mac, NimBLERemoteCharacteristic *wr) {
  static const uint8_t BIND[1] = {0x00}, QUERY[1] = {0x01};
  std::string d;
  bool bound;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    bound = b->fr_bound;
  }
  // Erst abfragen; nur wenn das nicht klappt und noch nie gebunden: Bind (App: bis 15 s, Settings-Taste an der Box)
  bool got = fr_ask(mac, wr, fr_pkt(QUERY, 1), 0x01, d) && d.size() >= 18;
  if (!got && !bound) {
    {
      Lock l;
      if (Bat *b = find_mac(mac)) b->status = "Bitte an der Kühlbox die Settings-Taste drücken …";
      s_ver++;
    }
    if (fr_ask(mac, wr, fr_pkt(BIND, 1), 0x00, d, 15000) && !d.empty() && (uint8_t)d[0] > 0)
      logf("Kuehlbox: gekoppelt (Bind %u)", (uint8_t)d[0]);
    got = fr_ask(mac, wr, fr_pkt(QUERY, 1), 0x01, d) && d.size() >= 18;
  }
  if (!got) return false;
  {   // Abfrage klappt: Bind nicht mehr noetig
    Lock l;
    if (Bat *b = find_mac(mac)) b->fr_bound = true;
  }
  int w_pwr, w_set[2];
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    w_pwr = b->want_pwr;
    w_set[0] = b->fr_want_set[0];
    w_set[1] = b->fr_want_set[1];
  }
  bool fahr = (uint8_t)d[9] == 1;
  auto toC = [&](int8_t v) { return fahr ? (int)lroundf((v - 32) * 5 / 9.0f) : (int)v; };
  auto fromC = [&](int c) { return (int8_t)(fahr ? lroundf(c * 9 / 5.0f + 32) : c); };
  bool two = fr_two(d);
  bool sent = false;
  std::string r;
  if (w_pwr >= 0 && w_pwr != ((uint8_t)d[1] ? 1 : 0)) {   // Ein/Aus: kompletter Set-Block mit geaendertem Byte 1
    std::string blk = d.substr(0, 14);
    blk[1] = w_pwr ? 1 : 0;
    if (d.size() >= 30) {   // IceCube/Plug-in Festivals (encodeSetOthers): Aufbau nach Modellcode (Byte 28)
      int8_t model = (int8_t)d[28];
      if (model != 1) {
        blk += d.substr(18, 8);   // rechts: Soll, Max, Min, Hysterese, 4 Korrekturen
        blk += d[29];             // Soll Heizen
        blk += d[28];             // Modell
        if (model >= 9) {
          blk += d[27];                                  // Laufzustand
          blk += d.size() > 36 ? d[31] : (char)0;        // Schlafmodus
          blk += d.size() > 36 ? d[33] : (char)0;        // Desinfektion
          blk += std::string(6, (char)0);
        } else {
          blk += (char)0;
        }
      }
    } else if (two) {   // aeltere Boxen (Brass Monkey)
      blk += d[18];
      blk += std::string("\x00\x00", 2);
      blk += d.substr(21, 5);
      blk += std::string("\x00\x00\x00", 3);
    }
    std::string pl = "\x02" + blk;
    sent |= fr_ask(mac, wr, fr_pkt((const uint8_t *)pl.data(), pl.size()), 0x02, r);
    delay(500);
  }
  for (int z = 0; z < (two ? 2 : 1); z++) {
    if (w_set[z] == -128) continue;
    int lo = toC((int8_t)d[6]), hi = toC((int8_t)d[5]);
    int c = std::max(lo, std::min(hi, w_set[z]));
    uint8_t pl[2] = {(uint8_t)(z ? 0x06 : 0x05), (uint8_t)fromC(c)};
    sent |= fr_ask(mac, wr, fr_pkt(pl, 2), pl[0], r);
    delay(500);
  }
  if (sent && fr_ask(mac, wr, fr_pkt(QUERY, 1), 0x01, r) && r.size() >= 18) d = r;
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return false;
  if (b->want_pwr == w_pwr) b->want_pwr = -1;
  for (int z = 0; z < 2; z++)
    if (b->fr_want_set[z] == w_set[z]) b->fr_want_set[z] = -128;
  fahr = (uint8_t)d[9] == 1;
  b->fr_blk = d;
  b->ht_on = (uint8_t)d[1] ? 1 : 0;   // gemeinsames Feld "an"
  b->ht_mode = (uint8_t)d[2];         // 0 Max, 1 Eco
  b->soc = (uint8_t)d[15] <= 100 ? (uint8_t)d[15] : -1;   // 0x7F = keine Angabe
  b->volt = (uint8_t)d[17] <= 9 ? (uint8_t)d[16] + (uint8_t)d[17] / 10.0f : NAN;
  b->temp = toC((int8_t)d[14]);
  if (!b->has) logf("%s: %s, Soll %d °C, Ist %d °C, %.1f V", b->name.c_str(), d[1] ? "an" : "aus", toC((int8_t)d[4]), toC((int8_t)d[14]), b->volt);
  return true;
}
#endif

#if BMS_CFX_ON
// Dometic CFX: alle 0,4 s – Handshake, ACKs, Abos, Befehle (Werte kommen per cfx_rx)
static bool cfx_poll(const std::string &mac, NimBLERemoteCharacteristic *wr) {
  static const uint8_t SUB1[][4] = {{0, 0, 3, 1}, {0, 1, 1, 1}, {0, 2, 1, 1}, {0, 0x80, 1, 1}, {0x10, 1, 1, 1},
                                    {0x10, 2, 1, 1}, {0x10, 0x80, 1, 1}, {0, 1, 3, 1}};
  static const uint8_t SUB2[] = {0x0B, 0x02, 0x04, 0x05, 0x08, 0x0C};
  uint8_t proto, st, acks, sub, zones;
  int w_pwr, w_set[2];
  float set[2];
  bool resp, has;
  uint32_t now = millis();
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    b->next_poll = now + 400;
    proto = b->cf_proto;
    st = b->cf_st;
    acks = b->cf_acks;
    b->cf_acks = 0;
    sub = b->cf_sub;
    zones = b->cf_zones;
    w_pwr = b->want_pwr;
    w_set[0] = b->fr_want_set[0];
    w_set[1] = b->fr_want_set[1];
    set[0] = b->cf_set[0];
    set[1] = b->cf_set[1];
    resp = b->wr_resp;
    has = b->cf_zones > 0;
    if (st == 4 && sub >= (proto == 1 ? sizeof(SUB1) / 4 : sizeof(SUB2)) && now - b->cf_resub > 60000) b->cf_sub = sub = 0;
  }
  auto put = [&](const uint8_t *f, size_t n) { return pq_write(wr, f, n, resp); };
  uint8_t f[13];
  for (int i = 0; i < acks; i++) {   // DDM1: jede Meldung / jedes PING bestaetigen
    f[0] = 0x04;
    put(f, 1);
  }
  if (proto == 1 && st < 4) {   // Handshake
    uint8_t nst = st;
    uint32_t t0;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return false;
      t0 = b->cf_t0;
    }
    if (st == 0 || ((st == 1 || st == 3) && now - t0 > 5000)) {
      f[0] = 0x02;   // PING
      put(f, 1);
      nst = 1;
      t0 = now;
    } else if (st == 2) {
      f[0] = 0x03;   // HELLO
      put(f, 1);
      nst = 3;
      t0 = now;
    }
    Lock l;
    Bat *b = find_mac(mac);
    if (b && b->cf_st == st) b->cf_st = nst;
    if (b) b->cf_t0 = t0;
    return has;
  }
  size_t nsub = proto == 1 ? sizeof(SUB1) / 4 : sizeof(SUB2);
  if (sub < nsub) {   // abonnieren, ein Thema je Runde
    f[0] = proto == 1 ? 0x01 : 0x12;
    if (proto == 1) memcpy(f + 1, SUB1[sub], 4);
    else { f[1] = SUB2[sub]; f[2] = 0; f[3] = 0; f[4] = 0x1A; }
    put(f, 5);
    Lock l;
    Bat *b = find_mac(mac);
    if (b) {
      b->cf_sub = sub + 1;
      if (b->cf_sub >= nsub) b->cf_resub = now;
    }
    return has;
  }
  bool sent = false;
  if (w_pwr >= 0) {   // Ein/Aus der ganzen Box
    if (proto == 1) {
      uint8_t g[6] = {0x00, 0, 0, 3, 1, (uint8_t)(w_pwr ? 1 : 0)};
      sent |= put(g, 6);
    } else {
      uint8_t g[9] = {0x11, 0x0B, 0, 0, 0x1A, (uint8_t)(w_pwr ? 1 : 0), 0, 0, 0};
      sent |= put(g, 9);
    }
  }
  bool any_set = false;
  for (int z = 0; z < 2; z++) any_set |= w_set[z] != -128 && z < (zones ? zones : 1);
  if (any_set) {
    if (proto == 1) {
      for (int z = 0; z < 2; z++) {
        if (w_set[z] == -128) continue;
        int16_t v = (int16_t)(w_set[z] * 10);
        uint8_t g[7] = {0x00, (uint8_t)(z ? 0x10 : 0x00), 2, 1, 1, (uint8_t)(v & 0xFF), (uint8_t)((uint16_t)v >> 8)};
        sent |= put(g, 7);
      }
    } else {   // DDM2: Soll aller Faecher auf einmal
      int nz = zones ? zones : 1;
      uint8_t g[13] = {0x11, 0x05, 0, 0, 0x1A};
      bool ok = true;
      for (int z = 0; z < nz; z++) {
        float c = w_set[z] != -128 ? (float)w_set[z] : set[z];
        if (isnan(c)) ok = false;
        int32_t m = (int32_t)lroundf(c * 1000);
        for (int k = 0; k < 4; k++) g[5 + 4 * z + k] = (uint8_t)((uint32_t)m >> (8 * k));
      }
      if (ok) sent |= put(g, 5 + 4 * nz);
    }
  }
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return false;
  if (b->want_pwr == w_pwr) b->want_pwr = -1;
  for (int z = 0; z < 2; z++)
    if (b->fr_want_set[z] == w_set[z]) b->fr_want_set[z] = -128;
  if (sent && proto == 1) b->cf_sub = 0;   // DDM1 meldet Geschriebenes nicht zurueck: neu abonnieren = neu lesen
  if (sent) logf("%s: Befehl gesendet", b->name.c_str());
  if (has) {
    b->ht_on = b->cf_on;
    b->temp = b->cf_cur[0];
  }
  return has;
}
#endif

#if BMS_TRUMA_COOLER_ON
// ---- Truma Cooler C44/C69 (Protokoll: docs/protokolle/truma_cooler_ble.md; Protokollwissen aus havanti/esphome-truma,
// eigene Umsetzung). 16-Byte-Rahmen AA C1 TYP …, Byte 15 = (Summe Byte 0–14 + 1) & 0xFF. F0 = Abfrage, F1 = Befehl,
// F2 = Status (nur als Antwort auf eine Abfrage).
static void tc_frame(uint8_t f[16], uint8_t type) {
  memset(f, 0, 16);
  f[0] = 0xAA;
  f[1] = 0xC1;
  f[2] = type;
}
static void tc_sum(uint8_t f[16]) {
  unsigned s = 0;
  for (int k = 0; k < 15; k++) s += f[k];
  f[15] = (uint8_t)((s + 1) & 0xFF);
}
static bool tc_status(const std::string &rx, std::string &out) {   // letzte gueltige F2-Antwort
  bool got = false;
  for (size_t i = 0; i + 16 <= rx.size(); i++) {
    if ((uint8_t)rx[i] != 0xAA || (uint8_t)rx[i + 1] != 0xC1 || (uint8_t)rx[i + 2] != 0xF2) continue;
    unsigned s = 0;
    for (size_t k = i; k < i + 15; k++) s += (uint8_t)rx[k];
    if ((uint8_t)rx[i + 15] != (uint8_t)((s + 1) & 0xFF)) continue;
    out = rx.substr(i, 16);
    got = true;
  }
  return got;
}
static bool tc_send(const std::string &mac, NimBLERemoteCharacteristic *wr, uint8_t f[16], bool clear) {
  tc_sum(f);
  bool resp;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    if (clear) b->rx.clear();
    resp = b->wr_resp;
  }
  return pq_write(wr, f, 16, resp);
}
static bool tc_query(const std::string &mac, NimBLERemoteCharacteristic *wr, std::string &out) {
  uint8_t f[16];
  tc_frame(f, 0xF0);
  if (!tc_send(mac, wr, f, true)) return false;
  uint32_t t0 = millis();
  while (millis() - t0 < 2500) {
    delay(40);
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    if (tc_status(b->rx, out)) return true;
  }
  Lock l;
  Bat *b = find_mac(mac);
  pq_note(f, 16, true, b ? b->rx : std::string());
  return false;
}
static bool tc_is_on(const std::string &d, bool c69) {
  return c69 ? ((uint8_t)d[4] & 0x01) != 0 : (uint8_t)d[4] == 0x01;
}
static bool tc_poll(const std::string &mac, NimBLERemoteCharacteristic *wr, bool c69) {
  std::string d;
  if (!tc_query(mac, wr, d)) return false;
  int w_pwr, w_set[2];
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    w_pwr = b->want_pwr;
    w_set[0] = b->fr_want_set[0];
    w_set[1] = b->fr_want_set[1];
  }
  bool on = tc_is_on(d, c69), sent = false;
  uint8_t f[16];
  if (w_pwr >= 0 && w_pwr != (on ? 1 : 0)) {   // fester Ein-/Aus-Rahmen; die Box nimmt dann ihr gespeichertes Soll
    tc_frame(f, 0xF1);
    f[3] = w_pwr ? 1 : 0;
    sent |= tc_send(mac, wr, f, false);
    on = w_pwr != 0;
    delay(500);
    if (on && !c69) {   // C44: nach dem Einschalten Turbo zuruecksetzen (sonst startet er im zuletzt gespeicherten Turbo)
      tc_frame(f, 0xF1);
      f[9] = 0x03;
      sent |= tc_send(mac, wr, f, false);
      delay(500);
    }
  }
  // Soll erst, wenn die Box an ist – ein Soll-Rahmen vor dem Einschalten oeffnet am Geraet die Temperatureingabe und
  // das Einschalten wird ignoriert
  for (int z = 0; z < (c69 ? 2 : 1) && on; z++) {
    if (w_set[z] == -128 || w_set[z] == (int8_t)d[7 + 2 * z]) continue;
    int c = std::max(-22, std::min(10, w_set[z]));
    tc_frame(f, 0xF1);
    f[7 + z] = (uint8_t)(int8_t)c;
    f[9] = z ? 0x02 : 0x01;
    sent |= tc_send(mac, wr, f, false);
    delay(500);
  }
  std::string r;
  if (sent && tc_query(mac, wr, r)) d = r;
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return false;
  if (b->want_pwr == w_pwr) b->want_pwr = -1;
  // Soll erst loeschen, wenn ausgefuehrt (bei ausgeschalteter Box bleibt es fuer das naechste Einschalten stehen)
  for (int z = 0; z < 2; z++)
    if (b->fr_want_set[z] == w_set[z] && (on || w_set[z] == -128)) b->fr_want_set[z] = -128;
  b->fr_blk = d;
  b->ht_on = tc_is_on(d, c69) ? 1 : 0;
  b->temp = (int8_t)d[6];
  b->soc = -1;
  b->volt = NAN;
  if (!b->has)
    logf("%s: %s, Soll %d °C, Ist %d °C%s", b->name.c_str(), b->ht_on ? "an" : "aus", (int8_t)d[7], (int8_t)d[6],
         c69 ? "" : (uint8_t)d[5] == 0x0D || (uint8_t)d[5] == 0x05 ? ", Turbo" : "");
  return true;
}
#endif

#if BMS_ENGEL_ON
// ---- Engel MT35/MT45 (Protokollwissen aus IamSierraCharlie/ha-engel-fridge, MIT; eigene Umsetzung,
// docs/protokolle/engel_ble.md). Die Box schickt von selbst alle paar Sekunden einen Rahmen als ASCII-Hex-Text
// (50 Zeichen + CR LF = 25 Byte): 50 Status … FF. Byte 1 Bit 0 Kompressor, Bit 1 Tuer offen; 4–5 Ist °C (int16 BE);
// 6–7 Spannung ÷10; 8 Netz (0 = 12 V, 1 = 230 V); 9 Soll °F; 11 Soll °C (int8); 13 Akkuschutz 0–2; 15 Helligkeit 0–3.
// Befehl: derselbe Rahmen als ASCII-Hex mit neuem Soll/Akkuschutz/Helligkeit, in Stuecken zu 20 Zeichen.
static bool engel_frame(const std::string &rx, std::string &out) {   // letzter vollstaendiger Rahmen
  bool got = false;
  auto hexv = [](char ch) -> int {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    return -1;
  };
  for (size_t i = 0; i + 50 <= rx.size(); i++) {
    if (rx[i] != '5' || rx[i + 1] != '0' || (i > 0 && rx[i - 1] != '\n' && rx[i - 1] != '\r')) continue;
    std::string f;
    bool ok = true;
    for (size_t k = 0; k < 50 && ok; k += 2) {
      int h = hexv(rx[i + k]), l = hexv(rx[i + k + 1]);
      if (h < 0 || l < 0) ok = false;
      else f += (char)(h << 4 | l);
    }
    if (!ok || (uint8_t)f[24] != 0xFF) continue;
    out = f;
    got = true;
  }
  return got;
}
static bool engel_wait(const std::string &mac, std::string &out, uint32_t ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    delay(100);
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    if (engel_frame(b->rx, out)) return true;
  }
  return false;
}
static bool engel_poll(const std::string &mac, NimBLERemoteCharacteristic *wr) {
  std::string d;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    if (b->rx.size() > 300) b->rx.erase(0, b->rx.size() - 120);   // nur das Neueste behalten (Puffer endet bei 600)
  }
  if (!engel_wait(mac, d, 6000)) return false;   // Box sendet von selbst
  int w_set;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    w_set = b->fr_want_set[0];
  }
  if (w_set != -128 && w_set != (int8_t)d[11]) {
    int c = std::max(-20, std::min(10, w_set));
    int f = (int)lroundf(c * 1.8f + 32);
    char s[56];
    snprintf(s, sizeof(s), "501C002300010096%02X%02X00%02X00%02X00%02X009BAD1B00ECFFE4FF\r\n", 0x01, f & 0xFF,
             c & 0xFF, (uint8_t)d[13] & 0xFF, (uint8_t)d[15] & 0xFF);
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return false;
      b->rx.clear();
    }
    size_t n = strlen(s);
    for (size_t o = 0; o < n; o += 20) {
      pq_write(wr, (const uint8_t *)s + o, std::min<size_t>(20, n - o), false);
      delay(60);
    }
    std::string r;
    if (engel_wait(mac, r, 6000)) d = r;
  }
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return false;
  if (b->fr_want_set[0] == w_set && w_set != -128 && (int8_t)d[11] == std::max(-20, std::min(10, w_set)))
    b->fr_want_set[0] = -128;
  b->fr_blk = d;
  const uint8_t *u = (const uint8_t *)d.data();
  b->ht_on = (u[1] & 0x01) ? 1 : 0;   // Kompressor laeuft
  b->temp = (int16_t)(u[4] << 8 | u[5]);
  b->volt = (u[6] << 8 | u[7]) / 10.0f;
  b->soc = -1;
  if (!b->has)
    logf("%s: Soll %d °C, Ist %d °C, %.1f V%s", b->name.c_str(), (int8_t)u[11], (int16_t)(u[4] << 8 | u[5]), b->volt,
         u[8] ? ", 230 V" : "");
  return true;
}
#endif
#if BMS_ICECO_ON
// ---- Iceco (Protokollwissen aus jeremyroe/HA-Iceco-Integration, MIT; eigene Umsetzung, docs/protokolle/iceco_ble.md).
// Die Box meldet von selbst zwei ASCII-Zeilen:
//   ",<Soll L °C>,<Soll R °C>,<Akkuschutz 1-3>,<Spannung x10>,<0 aus | 1 an | 2 an+gesperrt>"
//   "/S00/U/<Zonen>,<1 ECO | 0 MAX>,<1 °C | 2 °F>,<Ist L>,<Ist R>"   (Ist in der Anzeige-Einheit der Box)
// Befehle "/S03/1/<Soll L>\n", "/S05/1/<Soll R>\n" (immer °C, "004" bzw. "-18"), "/S00/1/-01\n" = Ein/Aus UMSCHALTEN.
static void iceco_line(Bat *b, const std::string &ln) {
  int v[5];
  if (ln.size() > 1 && ln[0] == ',') {
    if (sscanf(ln.c_str() + 1, "%d,%d,%d,%d,%d", &v[0], &v[1], &v[2], &v[3], &v[4]) != 5) return;
    b->ic_set[0] = v[0];
    b->ic_set[1] = v[1];
    b->volt = v[3] / 10.0f;
    b->ic_on = v[4] != 0 ? 1 : 0;
    b->ic_lock = v[4] == 2 ? 1 : 0;
    b->ic_ms = millis() | 1;
  } else if (ln.rfind("/S00/U/", 0) == 0) {
    if (sscanf(ln.c_str() + 7, "%d,%d,%d,%d,%d", &v[0], &v[1], &v[2], &v[3], &v[4]) != 5) return;
    b->ic_zones = (int8_t)std::max(1, std::min(2, v[0]));
    b->ic_eco = v[1] == 1 ? 1 : 0;   // Quelle: Code 1 = ECO (die Beschreibung dort sagt umgekehrt – am Geraet pruefen)
    b->ic_unit = (int8_t)v[2];
    for (int z = 0; z < 2; z++)
      b->ic_cur[z] = v[2] == 2 ? (int)lroundf((v[3 + z] - 32) / 1.8f) : v[3 + z];
    b->temp = b->ic_cur[0];
  }
}
static bool iceco_poll(const std::string &mac, NimBLERemoteCharacteristic *wr) {
  int w_pwr, w_set[2], on, set[2];
  bool fresh;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    b->next_poll = millis() + 1000;
    size_t e = b->rx.rfind('\n');
    if (e != std::string::npos) {
      size_t p = 0;
      while (p <= e) {
        size_t q = b->rx.find('\n', p);
        std::string ln = b->rx.substr(p, q - p);
        while (!ln.empty() && (ln.back() == '\r' || ln.back() == ' ')) ln.pop_back();
        iceco_line(b, ln);
        p = q + 1;
      }
      b->rx.erase(0, e + 1);
      s_ver++;
    }
    if (b->rx.size() > 200) b->rx.clear();
    fresh = b->ic_ms && millis() - b->ic_ms < 30000;
    w_pwr = b->want_pwr;
    w_set[0] = b->fr_want_set[0];
    w_set[1] = b->fr_want_set[1];
    on = b->ic_on;
    set[0] = b->ic_set[0];
    set[1] = b->ic_set[1];
    if (fresh && w_pwr >= 0 && w_pwr == on) b->want_pwr = w_pwr = -1;   // schon so
    for (int z = 0; z < 2; z++)
      if (w_set[z] != -128 && w_set[z] == set[z]) b->fr_want_set[z] = w_set[z] = -128;
    if (fresh && w_pwr >= 0) b->want_pwr = -1;   // Umschalten nur EINMAL senden, danach Zustand abwarten
    // Sollwert ebenso nur einmal senden: begrenzt die Box ihn anders, wuerde sonst jede Sekunde neu gesendet
    if (fresh)
      for (int z = 0; z < 2; z++) b->fr_want_set[z] = -128;
  }
  if (!fresh) return false;
  char cmd[24];
  if (w_pwr >= 0 && w_pwr != on) {
    snprintf(cmd, sizeof(cmd), "/S00/1/-01\n");
    pq_write(wr, (const uint8_t *)cmd, strlen(cmd), false);
    logf("Iceco: Ein/Aus umgeschaltet");
    delay(300);
  }
  for (int z = 0; z < 2; z++) {
    if (w_set[z] == -128) continue;
    int t = std::max(-22, std::min(10, w_set[z]));
    if (t < 0) snprintf(cmd, sizeof(cmd), "/S%s/1/-%02d\n", z ? "05" : "03", -t);
    else snprintf(cmd, sizeof(cmd), "/S%s/1/%03d\n", z ? "05" : "03", t);
    pq_write(wr, (const uint8_t *)cmd, strlen(cmd), false);
    delay(300);
  }
  return true;
}
#endif

#if BMS_AQUAMETER_ON
// AquaMeter: Uhrzeit setzen (Tageswechsel), gewuenschte Befehle senden, ab und zu Verlauf/Firmware abfragen und auf
// eine Statuszeile "v=2|Q|Tank|Kapazitaet|Reserve|l/min|heute|Kal|Impulse|…" warten (schickt das Geraet von selbst).
static float aq_num(const std::string &s, float def = NAN) {
  char *e = nullptr;
  float v = strtof(s.c_str(), &e);
  return e != s.c_str() && isfinite(v) ? v : def;
}
#if BMS_BUETTNER_ON
// Zustandsautomat des Telit-Terminal-I/O (Büttner / Dometic). Laeuft im BLE-Task (Dauerverbindung), schreibt hier alle
// Befehle (MTU-Abgleich, Kredite, AEN/NET/RDN, Keepalive) – nie im Notify-Callback. Nur Lesebefehle.
static void bu_poll(const std::string &mac) {
  uint8_t st, auth, aen;
  uint16_t mtuv;
  bool echo, bye, resp;
  int16_t tx, rxc;
  uint32_t t0, ka, now = millis();
  std::string token;
  NimBLERemoteCharacteristic *wr, *crd, *mtu;
  NimBLEClient *cl;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return;
    b->next_poll = now + BU_POLL_MS;
    st = b->bu_st; auth = b->bu_auth; aen = b->bu_aen; mtuv = b->bu_mtuval; echo = b->bu_mtu_echo; bye = b->bu_bye;
    tx = b->bu_tx; rxc = b->bu_rxc; t0 = b->bu_t0; ka = b->bu_ka; token = b->pin; resp = b->wr_resp;
    wr = b->wr; crd = b->bu_crd; mtu = b->bu_mtu; cl = b->client;
  }
  if (!wr || !crd) return;
  if (bye) {   // das Geraet hat mit "+++" getrennt – Verbindung beenden, neu verbunden wird spaeter
    if (cl && cl->isConnected()) cl->disconnect();
    Lock l;
    if (Bat *b = find_mac(mac)) { b->bu_bye = false; b->status = "Getrennt (Zeitueberschreitung) – neuer Versuch"; }
    return;
  }
  // MTU des Geraets unveraendert zurueckschreiben (0009), sobald sie per Indicate kam
  if (echo && mtu) {
    uint8_t m[2] = {(uint8_t)(mtuv & 0xFF), (uint8_t)(mtuv >> 8)};
    mtu->writeValue(m, 2, true);
    Lock l;
    if (Bat *b = find_mac(mac)) b->bu_mtu_echo = false;
  }
  // Kredite auffuellen: faellt unser Rest <= 32, auf 255 anheben (255 - Rest auf 0003 schreiben)
  if (st >= 1 && rxc <= 32) {
    uint8_t g = (uint8_t)(255 - rxc);
    if (crd->writeValue(&g, 1, true)) {
      rxc = 255;
      Lock l;
      if (Bat *b = find_mac(mac)) b->bu_rxc = 255;
    }
  }
  // pro GATT-Schreibvorgang auf 0001 wird ein Kredit des Geraets verbraucht; vorher pruefen. Verbrauch wird am Ende als
  // Differenz vom Zaehler abgezogen, damit zwischenzeitlich eingegangene Kredite (Indicate) nicht verloren gehen.
  int spent = 0;
  auto send = [&](const char *cmd, size_t len) -> bool {
    size_t chunks = (len + 19) / 20;
    if (tx < (int)chunks) return false;   // nicht genug Kredite – spaeter erneut
    if (!pq_write(wr, (const uint8_t *)cmd, len, resp)) return false;
    tx -= (int)chunks;
    spent += (int)chunks;
    return true;
  };
  auto clear_auth = [&]() {   // empfangene Anmelde-Meldung quittieren, aber nur die, die wir gesehen haben
    Lock l;
    if (Bat *b = find_mac(mac)) b->bu_auth = 0;
  };
  uint8_t nst = st, naen = aen;
  switch (st) {
    case 0:   // MTU/Kredite: kurz warten (MTU-Indicate), dann 255 Kredite geben
      if (now - t0 < 250) break;
      {
        uint8_t g = 0xFF;
        crd->writeValue(&g, 1, true);
        Lock l;
        if (Bat *b = find_mac(mac)) b->bu_rxc = 255;
      }
      nst = 1;
      t0 = now;
      break;
    case 1:   // 700 ms nach dem Kredit-Geben anmelden
      if (now - t0 < 700) break;
      if (token.empty()) {
        Lock l;
        if (Bat *b = find_mac(mac)) b->status = "Token noetig (aus der Original-App) – im Feld PIN eintragen";
        break;
      }
      {
        std::string c = "APP+AEN=" + token;
        if (send(c.c_str(), c.size())) { nst = 2; naen = aen + 1; t0 = now; }
      }
      break;
    case 2:   // auf MST+AEN warten
      if (auth == 1) { nst = 3; t0 = now; clear_auth(); }
      else if (auth == 2) {
        if (cl && cl->isConnected()) cl->disconnect();
        Lock l;
        if (Bat *b = find_mac(mac)) { b->status = "Zugang abgelehnt – Token pruefen"; b->bu_auth = 0; }
        return;
      } else if (now - t0 >= 4000) {   // keine/Wartemeldung: erneut senden (App: alle 4 s, nach 6 Versuchen Schluss)
        if (aen >= 6) {
          if (cl && cl->isConnected()) cl->disconnect();
          Lock l;
          if (Bat *b = find_mac(mac)) b->status = auth == 3 ? "Bitte Anzeige/Einstellungen am Geraet pruefen" : "Keine Antwort auf die Anmeldung";
          return;
        }
        std::string c = "APP+AEN=" + token;
        if (send(c.c_str(), c.size())) { naen = aen + 1; t0 = now; clear_auth(); }
      }
      break;
    case 3:   // Teilnehmerliste anfordern
      if (send("APP+NET", 7)) { nst = 4; t0 = now; ka = now; }
      break;
    case 4:   // Live-Datenstrom ein
      if (now - t0 < 300) break;
      if (send("APP+RDN=1", 9)) { nst = 5; t0 = now; ka = now; }
      break;
    case 5:   // laeuft: alle 8 s wachhalten
      if (now - ka >= 8000) {
        if (send("APP+NET", 7)) ka = now;
      }
      break;
    default: break;
  }
  Lock l;
  if (Bat *b = find_mac(mac)) {
    b->bu_st = nst;
    b->bu_aen = naen;
    b->bu_t0 = t0;
    b->bu_ka = ka;
    b->bu_tx -= spent;   // verbrauchte Kredite abziehen (Indicate konnte zwischendurch welche addieren)
    if (b->bu_tx < 0) b->bu_tx = 0;
  }
}
#endif

static bool aq_poll(const std::string &mac, NimBLERemoteCharacteristic *wr) {
  std::vector<std::string> cmds;
  bool resp, want_hist, want_fw;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    resp = b->wr_resp;
    cmds.swap(b->aq_cmds);
    want_hist = !b->aq_hist_ms || millis() - b->aq_hist_ms > 3600000UL;
    want_fw = b->firmware.empty();
    b->rx.clear();
  }
  auto send = [&](const std::string &t) {
    std::string line = t + "\n";
    bool ok = pq_write(wr, (const uint8_t *)line.data(), line.size(), resp);
    if (dbglog_on()) log_w("BMS %s: AquaMeter <- %s%s", mac.c_str(), t.c_str(), ok ? "" : " (abgelehnt)");
    delay(120);
    return ok;
  };
  time_t now = time(nullptr);
  bool sent = true;
  if (now > 1700000000) sent &= send("TIME " + std::to_string((long long)now));
  for (auto &c : cmds) {
    sent &= send(c);
    delay(80);   // App: 180 ms zwischen SET_MAX und SET_LOW
  }
  if (want_hist) send("GET_HIST");
  if (want_fw) send("GET_FW");
  if (!sent && !cmds.empty()) {   // nicht angekommen: beim naechsten Mal noch einmal
    Lock l;
    Bat *b = find_mac(mac);
    if (b) b->aq_cmds.insert(b->aq_cmds.begin(), cmds.begin(), cmds.end());
  }
  bool got_q = false, got_h = false, got_fw = false;
  uint32_t t0 = millis(), tq = 0;
  while (millis() - t0 < 8000) {
    delay(50);
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    size_t nl;
    while ((nl = b->rx.find('\n')) != std::string::npos) {
      std::string line = b->rx.substr(0, nl);
      b->rx.erase(0, nl + 1);
      while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
      if (line.empty()) continue;
      if (dbglog_on()) log_w("BMS %s: AquaMeter -> %.120s", mac.c_str(), line.c_str());
      std::vector<std::string> p;
      size_t s = 0, e;
      while ((e = line.find('|', s)) != std::string::npos) {
        p.push_back(line.substr(s, e - s));
        s = e + 1;
      }
      p.push_back(line.substr(s));
      if (p.size() >= 10 && p[0] == "v=2" && p[1] == "Q") {
        float cur = aq_num(p[2]), cap = aq_num(p[3]);
        if (isnan(cur) || isnan(cap)) continue;
        b->aq_cur = cur;
        b->aq_max = cap;
        b->aq_low = aq_num(p[4], 0);
        b->aq_flow = aq_num(p[5], 0);
        float today = aq_num(p[6]);
        if (!isnan(today)) b->aq_today = today;
        b->aq_cal = p[7] == "1" ? 1 : 0;
        if (!got_q) tq = millis();
        got_q = true;
      } else if (p.size() >= 3 && p[0] == "v=2" && p[1] == "H") {   // Liter je Tag, erster Wert = gestern
        const std::string &vals = p.size() >= 4 ? p[3] : p[2];
        float y = aq_num(vals.substr(0, vals.find(',')));
        if (!isnan(y)) b->aq_yest = std::max(0.0f, y);
        b->aq_hist_ms = millis();
        got_h = true;
      } else if (p.size() >= 2 && p[0] == "FW") {
        b->firmware = p[1];
        got_fw = true;
      }
    }
    if (got_q && (got_h || !want_hist) && (got_fw || !want_fw)) break;
    if (got_q && millis() - tq > 2500) break;   // Verlauf/Firmware kommen nicht: nicht ewig warten
  }
  if (!got_q) {
    Lock l;
    Bat *b = find_mac(mac);
    s_pq_diag = "keine Statuszeile (v=2|Q|…) in 8 s";
    s_pq_rxlen = b ? b->rx.size() : 0;
  }
  return got_q;
}

// AquaMeter-Werte als eigene Kacheln (wie ein Satellit, Gruppe "AquaMeter"): je Geraet Durchfluss, heute, gestern.
// idx = n * 4 + 1..3 (n = wievielter AquaMeter in der Liste).
static std::vector<SatPoint> aq_points() {
  std::vector<SatPoint> r;
  if (!s_mtx) return r;
  Lock l;
  int cnt = 0;
  for (auto &b : s_bats)
    if (b.model == BMS_AQUAMETER && !b.remove) cnt++;
  int n = 0;
  for (auto &b : s_bats) {
    if (b.model != BMS_AQUAMETER || b.remove) continue;
    int32_t age = b.last_ms ? (int32_t)((millis() - b.last_ms) / 1000) : -1;
    bool fresh = b.has && age >= 0 && age < 120;
    auto add = [&](int j, const char *what, uint8_t cls, const char *unit, float v) {
      SatPoint p;
      p.kind = SP_ANALOG;
      p.idx = n * 4 + 1 + j;
      p.id = sat_point_id(p.kind, p.idx);
      p.name = cnt > 1 ? b.name + " " + tr(what) : std::string(tr(what));
      p.cls = cls;
      p.unit = unit;
      p.ok = fresh && isfinite(v);
      p.value = p.ok ? roundf(v * 10) / 10 : NAN;
      p.age_s = age;
      if (!fresh) p.status = tr("kein Empfang");
      r.push_back(p);
    };
    add(0, "Durchfluss", SC_FLOW, "l/min", b.aq_flow);
    add(1, "Verbrauch heute", SC_VOLUME, "l", b.aq_today);
    add(2, "Verbrauch gestern", SC_VOLUME, "l", b.aq_yest);
    if (++n >= 60) break;
  }
  return r;
}
static uint32_t aq_version() { return s_ver; }
static const PtExt AQ_EXT = {AQ_SAT_ID, "AquaMeter (Bluetooth)", aq_points, aq_version, nullptr};

std::string bms_aq_point_key(uint8_t idx) {
  if (!s_mtx || !idx) return "";
  Lock l;
  int n = 0, want = (idx - 1) / 4;
  for (auto &b : s_bats) {
    if (b.model != BMS_AQUAMETER || b.remove) continue;
    if (n++ == want) return BMS_KEY_PREFIX + b.mac;
  }
  return "";
}
#else
std::string bms_aq_point_key(uint8_t) { return ""; }
#endif

void bms_poll_now() {
  std::string mac;
  NimBLERemoteCharacteristic *wr = nullptr;
  BmsModel model = BMS_UNKNOWN;
  uint8_t cells = 4;
  bool full = true;   // auch die selten noetigen Werte (Temperatur, Kapazitaet, Zyklen, Alarme)
  NimBLEClient *cl = nullptr;
  {
    Lock l;
    uint32_t now = millis();
    for (auto &b : s_bats)
      if (b.connected && b.wr && (int32_t)(now - b.next_poll) >= 0) {
        mac = b.mac;
        wr = b.wr;
        model = b.model;
        cells = b.cells ? b.cells : 4;
        b.next_poll = now + PQ_POLL_MS;
        full = !b.has || b.polls % 3 == 0;
        b.polls++;
        cl = b.client;
        break;
      }
  }
  if (mac.empty()) return;
  if (model == BMS_SUPERB) {   // Epsilon V2: Dauerverbindung, nur Anfrage senden, Antwort kommt per Notify
    static const uint8_t REQ[3] = {0x21, 0x54, 0x00};
    bool resp;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return;
      b->next_poll = millis() + SB2_POLL_MS;
      resp = b->wr_resp;
    }
    if (!wr->writeValue(REQ, 3, resp)) logf("Super B: Anfrage nicht gesendet");
    return;
  }
#if BMS_BUETTNER_ON
  if (model == BMS_BUETTNER) {   // Büttner / Dometic: Dauerverbindung, Telit-Zustandsautomat laeuft in bu_poll
    bu_poll(mac);
    return;
  }
#endif
  // Abgefragte Akkus nach der Abfrage trennen (auch bei Fehlern), naechste Verbindung in PQ_POLL_MS
  struct AfterPoll {
    std::string mac;
    ~AfterPoll() {
      NimBLEClient *c = nullptr;
      {
        Lock l;
        Bat *b = find_mac(mac);
        if (!b || !b->polled()) return;
        c = detach(*b);
        uint32_t gap = b->model == BMS_INDUS ? INDUS_POLL_MS : PQ_POLL_MS;
        if (b->model == BMS_AQUAMETER && b->aq_flow > 0) gap = AQ_FLOW_POLL_MS;   // Wasser laeuft: oefter nachsehen
        b->next_try = millis() + gap;
      }
      kill(c);
    }
  } after_poll{mac};
#if BMS_CTEK_ON
  if (model == BMS_CTEK) return;   // CTEK liest alles schon im Connect; hier nur trennen (AfterPoll)
#endif
  bool ok = false;
  float soc = NAN, v = NAN, a = NAN, temp = NAN;
  int cyc = -1, cap = 0;
  std::vector<uint16_t> cmv;
  uint32_t alarms = 0;
  bool chg_on = true, dis_on = true;
  int mos = -1;
  std::string d;
  if (cl && cl->isConnected()) {
    int r = cl->getRssi();
    Lock l;
    Bat *b = find_mac(mac);
    if (b && r) b->rssi = r;
  }
  int state = 0;   // Bulltron: 1 laedt, 2 entlaedt
  float rem_ah = NAN;
  Extra ex;   // Renogy-Geraete
#if BMS_RENOGY_ON || BMS_RENOGY_DEV_ON
  if (model == BMS_RENOGY_BT) model = renogy_resolve(mac, wr, d);
  if (model == BMS_RENOGY_SOLAR) model = renogy_solar_ps(mac, wr, d);
  if (s_rn_scan && (model == BMS_RENOGY_BT || model == BMS_RENOGY_SOLAR || model == BMS_RENOGY_DCC ||
                    model == BMS_RENOGY_PS || model == BMS_RENOGY_SHUNT500 || model == BMS_RENOGY_INV ||
                    model == BMS_RENOGY || model == BMS_RENOGY_PRO)) {
    s_rn_scan = false;
    renogy_scan(mac, wr, d);
  }
#endif
  int ss_raw[BMS_TANKS] = {-1, -1, -1, -1}, ss_traw[BMS_TANKS] = {-1, -1, -1, -1};
  if (false) {
#if BMS_SUPERSENSE_ON
  } else if (model == BMS_SS_TANK) {
    // wie die App: 1 s nach dem Verbinden Init schreiben, 0,5 s warten, Fuellstaende und Temperaturen lesen
    NimBLERemoteService *s = cl && cl->isConnected() ? cl->getService(SS_SERVICE) : nullptr;
    if (s) {
      uint32_t since = 0;
      {
        Lock l;
        Bat *b = find_mac(mac);
        if (b) since = millis() - b->conn_ms;
      }
      if (since < 1000) delay(1000 - since);
      if (!wr->writeValue(SS_INIT, sizeof(SS_INIT), true)) logf("SuperSense: Init nicht bestaetigt");
      delay(500);
      NimBLERemoteCharacteristic *dc = s->getCharacteristic(SS_DATA), *tc = s->getCharacteristic(SS_TEMP);
      auto rd = [](NimBLERemoteCharacteristic *ch) {   // NimBLEAttValue -> std::string
        std::string r;
        if (ch) {
          NimBLEAttValue v = ch->readValue();
          r.assign((const char *)v.data(), v.size());
        }
        return r;
      };
      std::string dv = rd(dc);
      ok = ss_bcd4(dv, ss_raw);
      if (!ok) {
        char hx[40] = "";
        for (size_t k = 0; k < dv.size() && k < 12; k++) snprintf(hx + 3 * k, 4, "%02X ", (uint8_t)dv[k]);
        s_pq_diag = "Fuellstand: " + std::to_string(dv.size()) + " Byte " + hx;
        s_pq_rxlen = dv.size();
      }
      if (ok && tc) ss_bcd4(rd(tc), ss_traw);   // Temperatur ist freiwillig
    } else {
      s_pq_diag = "keine Verbindung";
      s_pq_rxlen = 0;
    }
#endif
#if BMS_JBD_ON
  } else if (model == BMS_JBD) {
    // Grunddaten: DD A5 03 00 FF FD 77 -> V u16/100, I s16/100 (+ laden), Rest u16/100 Ah, Nenn u16/100 Ah, Zyklen,
    // Datum, Balance(2x2), Schutz u16, Version, SoC, FET (Bit0 Laden, Bit1 Entladen), Zellen, NTC, NTC u16 0,1 K
    static const uint8_t REQ[7] = {0xDD, 0xA5, 0x03, 0x00, 0xFF, 0xFD, 0x77};
    bool login = jbd_login(mac, wr);
    for (int attempt = 0; login && attempt < 2 && !ok; attempt++) {
      if (!pq_ask(mac, wr, REQ, 7, 3, 0x03, d, 2000) || d.size() < 23) continue;
      const uint8_t *q = (const uint8_t *)d.data();
      auto be = [&](int o) -> uint16_t { return q[o] << 8 | q[o + 1]; };
      v = be(0) / 100.0f;
      a = (int16_t)be(2) / 100.0f;
      cap = (int)lroundf(be(6) / 100.0f);
      cyc = be(8);
      alarms = be(16);
      soc = q[19];
      chg_on = q[20] & 0x01;
      dis_on = q[20] & 0x02;
      int nt = q[22];
      float sum = 0;
      int cnt = 0;
      for (int t = 0; t < nt && 23 + 2 * t + 1 < (int)d.size(); t++) {
        sum += be(23 + 2 * t) / 10.0f - 273.15f;
        cnt++;
      }
      if (cnt) temp = sum / cnt;
      ok = true;
    }
    if (login) {
      Lock l;
      Bat *b = find_mac(mac);
      if (b && ok && b->cs_auth < 0) b->cs_auth = 0;   // antwortet ohne App-Key: keine Anmeldung noetig
      if (b && !ok && b->cs_auth == 1 && b->pin.empty() && !b->pw_need) {
        b->pw_need = true;
        b->status = "Akku verlangt vermutlich ein Passwort (wie in der App) – bitte als PIN eintragen";
        logf("%s: App-Key angenommen, aber keine Daten – Passwort noetig?", b->name.c_str());
      }
    }
    // Zellspannungen: DD A5 04 00 FF FC 77 -> je Zelle u16 mV
    static const uint8_t REQ4[7] = {0xDD, 0xA5, 0x04, 0x00, 0xFF, 0xFC, 0x77};
    if (ok && full && pq_ask(mac, wr, REQ4, 7, 3, 0x04, d, 1500))
      for (size_t k = 0; k + 1 < d.size() && cmv.size() < 32; k += 2)
        cmv.push_back((uint16_t)((uint8_t)d[k] << 8 | (uint8_t)d[k + 1]));
#endif
#if BMS_JK_ON
  } else if (model == BMS_JK) {
    // JK02: Geraete-Info (0x97) und Zelldaten (0x96) anfordern, dann kommt der 300-Byte-Rahmen Typ 2
    auto jk_req = [&](uint8_t cmd) {
      uint8_t f[20] = {0xAA, 0x55, 0x90, 0xEB, cmd, 0x00};
      uint8_t sum = 0;
      for (int i = 0; i < 19; i++) sum += f[i];
      f[19] = sum;
      return std::string((const char *)f, 20);
    };
    std::string r97 = jk_req(0x97), r96 = jk_req(0x96);
    int sw = -1;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) sw = b->jk_sw;
    }
    // Geraeteinfo (Typ 3): Firmware-Version ab Byte 30 ("11.XW" …) – ab Version 11 Aufbau 32S (wie aiobmsble)
    s_jk_type = 0x03;
    if (pq_ask(mac, wr, (const uint8_t *)r97.data(), 20, 4, 0, d, 3000) && d.size() >= 38) {
      sw = atoi(d.substr(30, 8).c_str());
      Lock l;
      Bat *b = find_mac(mac);
      if (b && b->jk_sw != sw) {
        b->jk_sw = sw;
        logf("%s: JK-Firmware %d, Aufbau %s", b->name.c_str(), sw, sw >= 11 ? "32S" : "24S");
      }
    }
    s_jk_type = 0x02;
    for (int attempt = 0; attempt < 2 && !ok; attempt++) {
      if (!pq_ask(mac, wr, (const uint8_t *)r96.data(), 20, 4, 0, d, 5000) || d.size() < 300) continue;
      const uint8_t *q = (const uint8_t *)d.data();
      // 24S-/32S-Aufbau: nach Firmware (ab 11 = 32S); ohne Info wie bisher an Byte 287 erkennen
      int o = sw >= 0 ? (sw >= 11 ? 32 : 0) : (q[287] > 0 ? 32 : 0);
      auto u16 = [&](int x) -> uint16_t { return q[x] | q[x + 1] << 8; };
      auto u32 = [&](int x) -> uint32_t { return q[x] | q[x + 1] << 8 | q[x + 2] << 16 | (uint32_t)q[x + 3] << 24; };
      v = u16(118 + o) / 1000.0f;
      a = (int32_t)u32(126 + o) / 1000.0f;
      float t1 = (int16_t)u16(130 + o) / 10.0f, t2 = (int16_t)u16(132 + o) / 10.0f;
      temp = (t1 + t2) / 2;
      soc = q[141 + o];
      cap = (int)lroundf(u32(146 + o) / 1000.0f);
      cyc = (int)u32(150 + o);
      chg_on = q[166 + o];
      dis_on = q[167 + o];
      alarms = o ? (u32(166) >> 16) : (u32(134) & 0xFFFF);   // wie aiobmsble
      int nc = __builtin_popcount(u32(54 + o / 2));
      for (int k = 0; k < nc && k < 32; k++)
        if (u16(6 + 2 * k)) cmv.push_back(u16(6 + 2 * k));
      ok = true;
    }
#endif
#if BMS_LITIME_ON
  } else if (model == BMS_LITIME) {
    // LiTime: 00 00 04 01 13 55 AA 17 -> Antwort (Little Endian): Gesamt-mV u32 @8, Strom mA i32 @48, Zelltemp i16 @52,
    // Rest u16/100 Ah @62, Voll u16/100 Ah @64, Schutz u32 @76, Zustand u16 @88, SoC u16 @90, Entladungen u32 @96
    static const uint8_t REQ[8] = {0x00, 0x00, 0x04, 0x01, 0x13, 0x55, 0xAA, 0x17};
    for (int attempt = 0; attempt < 2 && !ok; attempt++) {
      if (!pq_ask(mac, wr, REQ, 8, 5, 52, d, 3000) || d.size() < 100) continue;   // 52*2 = 104 Byte
      const uint8_t *q = (const uint8_t *)d.data();
      auto u16 = [&](int x) -> uint16_t { return q[x] | q[x + 1] << 8; };
      auto u32 = [&](int x) -> uint32_t { return q[x] | q[x + 1] << 8 | q[x + 2] << 16 | (uint32_t)q[x + 3] << 24; };
      v = u32(8) / 1000.0f;
      a = (int32_t)u32(48) / 1000.0f;
      temp = (int16_t)u16(52);
      cap = (int)lroundf(u16(64) / 100.0f);
      uint32_t prot = u32(76);
      uint16_t st = u16(88);
      soc = u16(90);
      cyc = (int)u32(96);
      chg_on = st != 4;
      dis_on = !(u32(68) == 0x80 || prot == 0x20 || prot == 0x80);
      alarms = prot;
      ok = true;
    }
#endif
#if BMS_DALY_ON
  } else if (model == BMS_BULLTRON) {
    int8_t x81 = -1;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) x81 = b->daly_x81;
    }
    uint8_t dev = 0xD2;
    auto rd = [&](uint16_t reg, uint16_t cnt) -> bool {
      s_mb_addr = dev == 0x81 ? 0x51 : dev;   // Daly 0x81 antwortet mit 0x51
      uint8_t req[8] = {dev, 0x03, (uint8_t)(reg >> 8), (uint8_t)reg, (uint8_t)(cnt >> 8), (uint8_t)cnt, 0, 0};
      uint16_t c = mb_crc(req, 6);
      req[6] = c & 0xFF;
      req[7] = c >> 8;
      for (int attempt = 0; attempt < 2; attempt++)
        if (pq_ask(mac, wr, req, 8, 2, (uint8_t)(cnt * 2), d, 2500)) return true;
      return false;
    };
    int nominal = 0;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) nominal = b->cap_ah;
    }
    if (x81 != 1 && nominal <= 0 && rd(0x0080, 41) && d.size() >= 2)   // Einstellungen: S0 = Nennkapazitaet x 0,1 Ah
      cap = (int)lroundf(((uint8_t)d[0] << 8 | (uint8_t)d[1]) / 10.0f);
    bool d2ok = x81 != 1 && rd(0x0000, 62) && d.size() >= 124;   // Laufdaten D2
    if (!d2ok && x81 != 0) {
      // Daly-Variante 0x81 (Antwort 0x51): 64 Register ab 0 und 62 ab 0x41 (Positionen nach aiobmsble)
      dev = 0x81;
      std::string m64;
      if (rd(0x0000, 64) && d.size() >= 128) {
        m64 = d;
        if (rd(0x0041, 62) && d.size() >= 124) {
          auto r64 = [&](int x) -> uint16_t { return (uint8_t)m64[x] << 8 | (uint8_t)m64[x + 1]; };
          auto r62 = [&](int x) -> uint16_t { return (uint8_t)d[x] << 8 | (uint8_t)d[x + 1]; };
          v = r64(112) / 10.0f;
          a = ((int)r64(114) - 30000) / 10.0f;
          soc = r64(116) / 10.0f;
          int nt = r64(122) > 8 ? 8 : r64(122), sum = 0;
          for (int i = 0; i < nt; i++) sum += (int)r64(96 + 2 * i) - 40;
          if (nt) temp = (float)sum / nt;
          cyc = r62(22);
          alarms = (uint32_t)r62(88) << 16 | r62(90);
          chg_on = r62(34);
          dis_on = r62(36);
          state = a > 0.05f ? 1 : a < -0.05f ? 2 : 0;
          ok = true;
          if (x81 != 1) {
            Lock l;
            Bat *b = find_mac(mac);
            if (b) b->daly_x81 = 1;
            logf("%s: Daly-Protokoll 0x81", mac.c_str());
          }
        }
      }
    } else if (d2ok) {   // Laufdaten D2, 62 Register Big Endian
      if (x81 == -1) {
        Lock l;
        Bat *b = find_mac(mac);
        if (b) b->daly_x81 = 0;
      }
      auto r = [&](int i) -> uint16_t { return (uint8_t)d[2 * i] << 8 | (uint8_t)d[2 * i + 1]; };
      for (int i = 0; i < 32; i++)
        if (r(i)) cmv.push_back(r(i));
      int nt = r(50) > 8 ? 8 : r(50), sum = 0;
      for (int i = 0; i < nt; i++) sum += (int)r(32 + i) - 40;
      if (nt) temp = (float)sum / nt;
      v = r(40) * 0.1f;
      a = ((int)r(41) - 30000) * 0.1f;
      soc = r(42) / 10.0f;
      state = r(47);
      rem_ah = r(48) * 0.1f;
      cyc = r(51);
      chg_on = r(53) == 1;
      dis_on = r(54) == 1;
      alarms = (r(58) | r(59) | r(60) | r(61)) ? (uint32_t)(r(58) | r(59) << 16) | 1u : 0;
      ok = true;
    }
#endif
#if BMS_RENOGY_ON
  } else if (model == BMS_RENOGY || model == BMS_RENOGY_PRO) {
    // Renogy-Akku (Modbus): alt an Adresse 0x30, "Pro" an 0xFF (sonst die andere probieren). 0x13B2 x7 = Strom/Spannung/
    // Ladung/Kapazitaet/Zyklen, 0x1388 x34 = Zellen/Temperaturen, 0x13EC x8 = Alarme und Schalter (Positionen nach
    // aiobmsble bzw. renogy-ble, ohne den 3-Byte-Kopf)
    uint8_t rid = 0;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) rid = b->rid;
    }
    uint8_t dev = rid ? rid : (model == BMS_RENOGY_PRO ? 0xFF : 0x30);
    auto rd = [&](uint16_t reg, uint16_t cnt) -> bool { return renogy_rd(mac, wr, dev, reg, cnt, d); };
    auto be16 = [&](int x) -> uint16_t { return (uint8_t)d[x] << 8 | (uint8_t)d[x + 1]; };
    auto be32 = [&](int x) -> uint32_t { return (uint32_t)be16(x) << 16 | be16(x + 2); };
    bool got = rd(0x13B2, 7) && d.size() >= 14;
    if (!got && !rid) {
      dev = dev == 0x30 ? 0xFF : 0x30;
      got = rd(0x13B2, 7) && d.size() >= 14;
    }
    if (got && rid != dev) {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) b->rid = dev;
    }
    bool amp10 = model == BMS_RENOGY_PRO;   // ohne bekanntes Modell: "Pro" 0,1 A, sonst 0,01 A
    if (got) {
      std::string mt;
      bool first = false;
      {
        Lock l;
        Bat *b = find_mac(mac);
        if (b) mt = b->model_text, first = !b->has;
      }
      bool reread = false;   // Modell nur bei der ersten Abfrage nach dem Start lesen (aeltere Akkus kennen 0x1402 nicht)
      if (first && (mt.empty() || mt == bms_model_text(model)) && renogy_rd(mac, wr, dev, 0x1402, 8, d, 1) &&
          d.size() >= 16) {
        reread = true;
        std::string t = renogy_text(d.substr(0, 16));
        if (!t.empty()) {
          mt = "Renogy " + t;
          set_model_text(mac, t);
        }
      }
      std::string u = upper(mt.rfind("Renogy ", 0) == 0 ? mt.substr(7) : mt);
      if (u.rfind("RBT", 0) == 0 || u.rfind("DBT", 0) == 0) {
        // Renogy-App 1.10.86: Strom (5042) bei diesen Modellen in 0,1 A, sonst 0,01 A
        amp10 = false;
        for (const char *p : {"RBT12100LFP-BT", "RBT12200LFP-BT", "RBT12104LFP-SSL", "RBT-L12100", "RBT-L12200",
                              "RBT-L12314", "RBT12200LFP-B", "RBT48105LFP-GC", "RBT-L12150U-B1"})
          if (u == p) amp10 = true;
      }
      if (reread && (!rd(0x13B2, 7) || d.size() < 14)) got = false;   // d wurde ueberschrieben
    }
    if (got) {
      a = (int16_t)be16(0) / (amp10 ? 10.0f : 100.0f);
      v = be16(2) / 10.0f;
      float ah = be32(4) / 1000.0f, full = be32(8) / 1000.0f;
      cap = (int)lroundf(full);
      cyc = be16(12);
      if (full > 0) soc = ah / full * 100.0f;
      ok = !isnan(soc);
      if (rd(0x1388, 0x22) && d.size() >= 38) {
        int nc = be16(0) > 16 ? 16 : be16(0);
        for (int k = 0; k < nc; k++)
          if (be16(2 + 2 * k)) cmv.push_back(be16(2 + 2 * k) * 100);   // 0,1 V -> mV
        if (be16(34) > 0) temp = (int16_t)be16(36) / 10.0f;
      }
      if (rd(0x13EC, 8) && d.size() >= 14) {
        uint8_t st = (uint8_t)d[13];
        chg_on = st & 0x02;
        dis_on = st & 0x04;
        alarms = 0;
        for (int i = 0; i < 13; i++) alarms |= (uint8_t)d[i];
        alarms |= st & ~0x0E & 0xFF;
      }
    }
#endif
#if BMS_RENOGY_DEV_ON
  } else if (model == BMS_RENOGY_SOLAR || model == BMS_RENOGY_DCC) {
    // Laderegler (Rover/Wanderer/Adventurer) und DC-DC-Lader (DCC/RBC) am BT-1/BT-2, Rundruf-Adresse 0xFF (Einzelgeraet).
    // 0x0100 x34: SoC, Batterie V/A, Temperaturen, Last bzw. Lichtmaschine, Solar, Tageswerte, 0x0120 Ladephase
    // (nach cyrils/renogy-bt und renogy-ble). Nur lesen.
    bool dcc = model == BMS_RENOGY_DCC;
    if (model_unread(mac, model) && renogy_rd(mac, wr, 0xFF, 12, 8, d, 1) && d.size() >= 16)
      set_model_text(mac, renogy_text(d.substr(0, 16)));
    bool got = renogy_rd(mac, wr, 0xFF, 0x0100, 34, d) && d.size() >= 68;
    if (!got) got = renogy_rd(mac, wr, 0xFF, 0x0100, 30, d, 1) && d.size() >= 60;   // aeltere Geraete: ohne Ladephase
    if (got) {
      auto be = [&](int x) -> uint16_t { return (uint8_t)d[x] << 8 | (uint8_t)d[x + 1]; };
      auto tc = [](uint8_t r) -> float { return r & 0x80 ? -(float)(r & 0x7F) : (float)r; };   // Bit 7 = minus
      soc = be(0);
      v = be(2) / 10.0f;
      a = be(4) / 100.0f;
      temp = tc((uint8_t)d[7]);   // Batterie (d[6] = Regler)
      if (dcc) {
        ex.in_v = be(8) / 10.0f;
        ex.in_a = be(10) / 100.0f;
        ex.in_w = be(12);
      } else {
        ex.load_a = be(10) / 100.0f;
        ex.load_w = be(12);
      }
      ex.pv_v = be(14) / 10.0f;
      if (dcc) {   // Kombigeraet DC-DC + MPPT: 0x0109 = Ladeleistung (Renogy-App), Solar = Spannung x Strom (0x0108)
        ex.load_w = be(18);
        ex.pv_w = be(16) == 0xFFFF ? 0.0f : ex.pv_v * be(16) / 100.0f;
      } else {
        ex.pv_w = be(18);
      }
      ex.yield_wh = be(38);
      if (d.size() >= 66) ex.state = renogy_state((uint8_t)d[65], dcc);
      ok = true;
    }
  } else if (model == BMS_RENOGY_SHUNT500) {
    // Smart Shunt 500 (RNGSHUNT500…, Modbus an 0xFF; Feldbelegung aus der Renogy-App 1.10.86, eigene Umsetzung):
    // 0x1000 Spannung 0,01 V, 0x1001/02 Strom s32 0,01 A (+ laden), 0x1005 Temperatur s16 0,1 °C, 0x1016 Zyklen;
    // 0x2019 Kapazitaet 0,1 Ah, 0x201A SoC 0,1 %; Modell 0x0201 x8
    if (model_unread(mac, model) && renogy_rd(mac, wr, 0xFF, 0x0201, 8, d, 1) && d.size() >= 16)
      set_model_text(mac, renogy_text(d.substr(0, 16)));
    auto be = [&](int x) -> uint16_t { return (uint8_t)d[x] << 8 | (uint8_t)d[x + 1]; };
    bool full = renogy_rd(mac, wr, 0xFF, 0x1000, 0x17, d) && d.size() >= 46;
    bool got = full || (renogy_rd(mac, wr, 0xFF, 0x1000, 6, d, 1) && d.size() >= 12);
    if (got) {
      v = be(0) / 100.0f;
      a = (int32_t)((uint32_t)be(2) << 16 | be(4)) / 100.0f;
      if (be(10) != 0xFFFF) temp = (int16_t)be(10) / 10.0f;
      if (full) cyc = be(0x16 * 2);
      if (renogy_rd(mac, wr, 0xFF, 0x2019, 2, d, 1) && d.size() >= 4) {
        cap = (int)lroundf(be(0) / 10.0f);
        if (be(2) <= 1000) soc = be(2) / 10.0f;
      }
      ok = true;
    }
  } else if (model == BMS_RENOGY_PS) {
    // Renogy-Powerstation (Feldbelegung aus der Renogy-App 1.10.86, typeId 20; eigene Umsetzung), zwei Varianten:
    // "Phoenix" (BT-TH-…): 0x0100 x33, SoC = 0x0102 / 0x0101 (Rest- / Vollkapazitaet), USB 0x0106..0x0108, 12 V 0x0109;
    // "PEX" (RNGRPS…): 0x0104 x33, SoC 0x0122, USB 0x0106, 12 V 0x0123. Beide: Temperatur 0x0104 (0,1 °C), AC-Ausgang
    // 0x010C, Solar-/DC-Eingang 0x010F, AC-Eingang 0x0111, Restzeit 0x0112 (min, 0xFFFF keine), Leistungen in W.
    // Ausgaenge in 0xE006, je ein Nibble von links: USB, 12 V, Wireless, AC (2 = an, 1 = aus); schalten wie die App:
    // Wort lesen, Nibble aendern, mit FC 06 zurueckschreiben. Keine Akkuspannung.
    int8_t wac = -1, wdc = -1, wusb = -1;
    bool pex = false;
    std::string nm;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        wac = b->want_ac;
        wdc = b->want_dc;
        wusb = b->want_usb;
        nm = b->name;
        pex = upper(b->name).rfind("RNGRPS", 0) == 0;
      }
    }
    if (model_unread(mac, model) && renogy_rd(mac, wr, 0xFF, 12, 16, d, 1) && d.size() >= 32)
      set_model_text(mac, renogy_text(d.substr(0, 32)));
    const uint16_t base = pex ? 0x0104 : 0x0100;
    bool got = renogy_rd(mac, wr, 0xFF, base, 33, d) && d.size() >= 66;
    if (got) {
      auto r = [&](uint16_t reg) -> uint16_t {
        int x = 2 * (reg - base);
        return (uint8_t)d[x] << 8 | (uint8_t)d[x + 1];
      };
      auto w = [&](uint16_t reg) -> float { return r(reg) == 0xFFFF ? 0.0f : (float)r(reg); };   // 0xFFFF = keine Angabe
      if (pex) {
        soc = std::min<int>(r(0x0122), 100);
        ex.ps_dc_out = w(0x0106) + w(0x0123);
      } else {
        uint16_t full = r(0x0101), rest = r(0x0102);
        if (full && full != 0xFFFF && rest != 0xFFFF) soc = std::min(100.0f, rest * 100.0f / full);
        ex.ps_dc_out = w(0x0106) + w(0x0107) + w(0x0108) + w(0x0109);
      }
      temp = (int16_t)r(0x0104) / 10.0f;
      ex.ps_ac_out = w(0x010C);
      ex.ps_dc_in = w(0x010F) + (pex ? 0.0f : w(0x0110));   // Solar/Kfz (+ USB-C-Eingang bei Phoenix)
      ex.ps_ac_in = w(0x0111);
      ex.remain = r(0x0112) == 0xFFFF ? -1 : r(0x0112);
      ex.ps_in = w(0x011E);    // Eingang gesamt
      ex.ps_out = w(0x011F);   // Ausgang gesamt
      ok = true;
    }
    auto nib = [](uint16_t v, int k) -> int { return (v >> (12 - 4 * k)) & 0xF; };   // k = 0..3 von links
    if (got && renogy_rd(mac, wr, 0xFF, 0xE006, 1, d, 1) && d.size() >= 2) {
      uint16_t o = (uint8_t)d[0] << 8 | (uint8_t)d[1];
      if (wac >= 0 || wdc >= 0 || wusb >= 0) {
        uint16_t n = o;
        auto put = [&](int k, bool on) {
          int s = 12 - 4 * k;
          if (nib(n, k) == 1 || nib(n, k) == 2) n = (n & ~(0xF << s)) | ((on ? 2 : 1) << s);
        };
        if (wac >= 0) put(3, wac);   // AC
        if (wdc >= 0) put(1, wdc);   // 12 V
        if (wusb >= 0) put(0, wusb); // USB
        if (n != o && renogy_wr(mac, wr, 0xFF, 0xE006, n)) {
          delay(500);
          if (renogy_rd(mac, wr, 0xFF, 0xE006, 1, d, 1) && d.size() >= 2) o = (uint8_t)d[0] << 8 | (uint8_t)d[1];
        }
        logf("%s: Ausgang geschaltet (AC %d, 12 V %d, USB %d), Ausgaenge jetzt 0x%04X", nm.c_str(), wac, wdc, wusb, o);
        Lock l;
        Bat *b = find_mac(mac);
        if (b) {
          if (b->want_ac == wac) b->want_ac = -1;
          if (b->want_dc == wdc) b->want_dc = -1;
          if (b->want_usb == wusb) b->want_usb = -1;
        }
      }
      ex.ac_on = nib(o, 3) == 2;
      ex.dc_on = nib(o, 1) == 2;
      ex.usb_on = nib(o, 0) == 2;
    }
  } else if (model == BMS_RENOGY_INV) {
    // Wechselrichter (RNGRIU…/BTRIC…): Adresse 0x20 (sonst 0xFF). 4000 x10 Netz/Ausgang/Batterie/Temperatur, 4408 x6 Last,
    // 4327 x7 Laden/Solar (nach renogy-ble). Nur lesen.
    uint8_t rid = 0;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) rid = b->rid;
    }
    uint8_t dev = rid ? rid : 0x20;
    bool got = renogy_rd(mac, wr, dev, 4000, 10, d) && d.size() >= 20;
    if (!got && !rid) {
      dev = 0xFF;
      got = renogy_rd(mac, wr, dev, 4000, 10, d) && d.size() >= 20;
    }
    if (!got && !rid) {   // Renogy-App: Wechselrichter auch an Adresse 0x01
      dev = 0x01;
      got = renogy_rd(mac, wr, dev, 4000, 10, d) && d.size() >= 20;
    }
    if (got && rid != dev) {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) b->rid = dev;
    }
    if (got) {
      auto be = [&](int x) -> uint16_t { return (uint8_t)d[x] << 8 | (uint8_t)d[x + 1]; };
      ex.grid_v = be(0) / 10.0f;
      ex.ac_v = be(4) / 10.0f;
      ex.ac_a = be(6) / 100.0f;
      ex.ac_hz = be(8) / 100.0f;
      v = be(10) / 10.0f;
      temp = be(12) / 10.0f;
      ok = true;
      if (renogy_rd(mac, wr, dev, 4408, 6, d, 1) && d.size() >= 6) ex.ac_w = be(2);
      if (renogy_rd(mac, wr, dev, 4327, 7, d, 1) && d.size() >= 14) {
        soc = be(0);
        a = (int16_t)be(2) / 10.0f;
        ex.pv_v = be(4) / 10.0f;
        ex.pv_w = be(8);
      }
      ex.state = ex.grid_v > 50 ? 8 : ex.ac_v > 50 ? 9 : 0;   // Durchleitung, Wechselrichter, aus
      if (model_unread(mac, model) && renogy_rd(mac, wr, dev, 4311, 8, d, 1) && d.size() >= 16)
        set_model_text(mac, renogy_text(d.substr(0, 16)));
    }
  } else if (model == BMS_RENOGY_SHUNT) {
    // Smart Shunt 300: Werte kommen von selbst (Notify), Rahmen ab 42 57 01 19 (~110 Byte, ohne Pruefsumme): Strom s24 @21
    // mA, Spannung u24 @25 mV, Starterbatterie u16 @30 mV, SoC u16 @34 x0,1 %, Temperatur u16 @66 x0,1 °C (nach
    // renogy-ble, dort auch die Plausibilitaetsgrenzen)
    static const char HDR[4] = {0x42, 0x57, 0x01, 0x19};
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) b->rx.clear();
    }
    std::string f;
    for (uint32_t t0 = millis(); millis() - t0 < 5000 && f.empty();) {
      delay(50);
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) break;
      size_t at = b->rx.find(std::string(HDR, 4));
      if (at != std::string::npos && b->rx.size() >= at + 68) f = b->rx.substr(at, 68);
      else if (b->rx.size() > 400) b->rx.erase(0, 200);
    }
    if (f.size() >= 68) {
      auto u = [&](int x, int n) -> uint32_t {
        uint32_t r = 0;
        for (int i = 0; i < n; i++) r = r << 8 | (uint8_t)f[x + i];
        return r;
      };
      int32_t ma = (int32_t)(u(21, 3) << 8) >> 8;   // 24 Bit mit Vorzeichen
      float sv = u(25, 3) / 1000.0f, sa = ma / 1000.0f;
      if (sv >= 6 && sv <= 80 && fabsf(sa) <= 500 && fabsf(sv * sa) <= 10000) {
        v = sv;
        a = sa;
        ex.starter_v = u(30, 2) / 1000.0f;
        float s = u(34, 2) / 10.0f;
        if (s <= 100) soc = s;
        float t = u(66, 2) / 10.0f;
        if (t >= -40 && t <= 100) temp = t;
        ok = true;
      }
    }
    if (!ok) pq_note(nullptr, 0, true, f);
#endif
#if BMS_BLUETTI_ON
  } else if (model == BMS_BLUETTI) {
    // Bluetti (bms_ps.inc): Schluesseltausch falls noetig, Generation erkennen, Leistungen und Schalter lesen
    int8_t enc = -1, wac = -1, wdc = -1;
    uint8_t iot = 0;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        enc = b->bl_enc;
        iot = b->rid;
        wac = b->want_ac;
        wdc = b->want_dc;
      }
    }
    BlSess bs;
    if (bl_handshake(mac, wr, bs, enc)) {
      if (enc < 0) {
        logf(bs.enc ? "%s: Bluetti verschluesselt, Schluesseltausch ok" : "%s: Bluetti ohne Verschluesselung", mac.c_str());
        Lock l;
        Bat *b = find_mac(mac);
        if (b) b->bl_enc = bs.enc ? 1 : 0;
      }
      auto be = [&](int x) -> uint16_t { return (uint8_t)d[x] << 8 | (uint8_t)d[x + 1]; };
      std::string type;
      bool got = false;
      if (iot != 1 && bl_ask(mac, wr, bs, 0x03, 100, 48, d) && d.size() >= 96) {   // Generation 2: Register 100..147
        type = bl_text(d.substr(20, 12), true);
        if (iot == 2 || bluetti_type_ok(type)) {
          iot = 2;
          got = true;
          soc = be(4);
          ex.ps_dc_out = be(80);
          ex.ps_ac_out = be(84);
          ex.ps_dc_in = be(88);
          ex.ps_ac_in = be(92);
        }
      }
      if (!got && iot != 2 && bl_ask(mac, wr, bs, 0x03, 10, 34, d) && d.size() >= 68) {   // Generation 1: 10..43
        type = bl_text(d.substr(0, 12), false);
        if (iot == 1 || bluetti_type_ok(type)) {
          iot = 1;
          got = true;
          soc = be(66);
          ex.ps_dc_in = be(52);
          ex.ps_ac_in = be(54);
          ex.ps_ac_out = be(56);
          ex.ps_dc_out = be(58);
        }
      }
      if (got) {
        if (soc > 100) soc = NAN;
        uint16_t sw = iot == 2 ? 2011 : 3007;   // AC-Ausgang, danach DC-Ausgang
        if (wac >= 0) bl_ask(mac, wr, bs, 0x06, sw, wac ? 1 : 0, d);
        if (wdc >= 0) bl_ask(mac, wr, bs, 0x06, sw + 1, wdc ? 1 : 0, d);
        if (bl_ask(mac, wr, bs, 0x03, sw, 2, d) && d.size() >= 4) {
          ex.ac_on = be(0) != 0;
          ex.dc_on = be(2) != 0;
        } else {
          if (wac >= 0) ex.ac_on = wac;
          if (wdc >= 0) ex.dc_on = wdc;
        }
        ok = true;
        Lock l;
        Bat *b = find_mac(mac);
        if (b) {
          if (wac >= 0 || wdc >= 0) logf("%s: Ausgang geschaltet (AC %d, DC %d)", b->name.c_str(), wac, wdc);
          if (b->want_ac == wac) b->want_ac = -1;
          if (b->want_dc == wdc) b->want_dc = -1;
          if (b->rid != iot) logf("%s: Bluetti %s, Register-Generation %u", b->name.c_str(), type.c_str(), iot);
          b->rid = iot;
          if (!type.empty()) b->model_text = "Bluetti " + type;
        }
      }
    }
#endif
#if BMS_ALLPOWERS_ON
  } else if (model == BMS_ALLPOWERS) {
    // Allpowers (bms_ps.inc): Datensatz abwarten, ggf. schalten
    int8_t wac = -1, wdc = -1;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        b->ap_frame.clear();
        wac = b->want_ac;
        wdc = b->want_dc;
      }
    }
    std::string f;
    for (uint32_t t0 = millis(); millis() - t0 < 6000 && f.empty();) {
      delay(50);
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) break;
      f = b->ap_frame;
    }
    if (f.size() >= 15) {
      const uint8_t *q = (const uint8_t *)f.data();
      bool dc = q[7] & 0x01, ac = q[7] & 0x02, light = q[7] & 0x10;
      if (wac >= 0 || wdc >= 0) {
        if (wac >= 0) ac = wac;
        if (wdc >= 0) dc = wdc;
        ap_switch(wr, ac, dc, light);
        Lock l;
        Bat *b = find_mac(mac);
        if (b) {
          logf("%s: Ausgang geschaltet (AC %d, DC %d)", b->name.c_str(), wac, wdc);
          if (b->want_ac == wac) b->want_ac = -1;
          if (b->want_dc == wdc) b->want_dc = -1;
        }
      }
      soc = q[8] <= 100 ? q[8] : NAN;
      ex.ps_in = q[9] << 8 | q[10];
      ex.ps_out = q[11] << 8 | q[12];
      ex.remain = q[13] << 8 | q[14];
      ex.ac_on = ac;
      ex.dc_on = dc;
      ok = true;
    } else {
      pq_note(nullptr, 0, true, f);
    }
#endif
#if BMS_BRIGHTEMS_ON
  } else if (model == BMS_BRIGHTEMS) {
    // BrightEMS (bms_ps.inc): Statusregister lesen, ggf. AC/DC schalten und nochmal lesen
    int8_t wac = -1, wdc = -1;
    bool lo = false;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        wac = b->want_ac;
        wdc = b->want_dc;
        lo = b->rid == 1;
      }
    }
    std::string f;
    bool got = be_read(mac, wr, lo, f);
    if (got && (wac >= 0 || wdc >= 0)) {
      if (wac >= 0) be_write(mac, wr, BE_REG_AC, wac ? 1 : 0, lo);
      if (wdc >= 0) be_write(mac, wr, BE_REG_DC, wdc ? 1 : 0, lo);
      std::string f2;
      if (be_read(mac, wr, lo, f2)) f = f2;
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        logf("%s: Ausgang geschaltet (AC %d, DC %d)", b->name.c_str(), wac, wdc);
        if (b->want_ac == wac) b->want_ac = -1;
        if (b->want_dc == wdc) b->want_dc = -1;
      }
    }
    if (got) {
      auto rg = [&](int i) -> int {
        size_t o = 6 + 2 * (size_t)i;
        return o + 1 < f.size() ? ((uint8_t)f[o] << 8 | (uint8_t)f[o + 1]) : -1;
      };
      auto wv = [&](int i) -> float { int x = rg(i); return x < 0 ? NAN : (float)x; };
      int sr = rg(BE_REG_SOC);
      if (sr >= 0 && sr <= 1000) soc = sr / 10.0f;
      ex.ps_ac_in = wv(3);
      ex.ps_dc_in = wv(4);
      ex.ps_in = wv(6);
      // Ausgang (AFERIY P300, Issue #4, Log 2026-12-07 mit 60-W-Lampe an AC, Handy an USB, DC-Verbraucher):
      //   Reg 39 = gesamte Ausgangsleistung in W (AC + DC + USB; 16 W nur DC, 79 W mit Lampe = 63 + 17)
      //   Reg 20 = AC-Ausgang in W (63 W bei der Lampe), Reg 18 = AC-Spannung 0,1 V
      //   Reg 8  = DC-Ausgang in 0,1 W (bleibt 17 W, auch wenn AC dazukommt)
      // ESP-FBot nennt Reg 20 "Total Output Power" und Reg 39 "Output Power" – der groessere Wert ist die Summe.
      int fl = rg(BE_REG_FLAGS);
      {
        int r20 = rg(20), r39 = rg(39), r8 = rg(8);
        int out = std::max(r20 < 5000 ? r20 : -1, r39 < 5000 ? r39 : -1);
        if (out >= 0) ex.ps_out = out;
        if (r20 >= 0 && r20 < 5000 && fl >= 0 && ((fl >> 11) & 1)) ex.ps_ac_out = r20;
        else if (fl >= 0 && !((fl >> 11) & 1)) ex.ps_ac_out = 0;
        if (r8 >= 0 && r8 < 50000 && fl >= 0 && ((fl >> 10) & 1)) ex.ps_dc_out = r8 / 10.0f;
        else if (fl >= 0 && !((fl >> 10) & 1)) ex.ps_dc_out = 0;
      }
      if (fl >= 0) {
        ex.ac_on = (fl >> 11) & 1;
        ex.dc_on = (fl >> 10) & 1;
      } else {
        if (wac >= 0) ex.ac_on = wac;
        if (wdc >= 0) ex.dc_on = wdc;
      }
      int rm = rg(59);
      ex.remain = rm > 0 && rm < 60000 ? rm : -1;
      ok = isfinite(soc);
      if (!ok) pq_note(nullptr, 0, true, f);
      // Fehlersuche (Issue #4, AFERIY): bei eingeschaltetem Debug-Log jede Abfrage, alle Register beim ersten Mal je
      // Verbindung und danach alle 10 min bzw. wenn sich die Schalterbits aendern
      if (dbglog_on()) {
        static std::map<std::string, std::pair<uint32_t, int>> dumped;   // MAC -> (Zeitpunkt, Schalterbits)
        std::string nm = mac;
        int rs = 0;
        unsigned long since = 0;
        {
          Lock l;
          Bat *b = find_mac(mac);
          if (b) {
            nm = b->name;
            rs = b->rssi;
            since = b->conn_ms ? (millis() - b->conn_ms) / 1000 : 0;
          }
        }
        log_w("BMS %s: BrightEMS SoC-Register %d, rein %d W (AC %d, DC %d), raus %d W, Schalter %04X (AC %d, DC %d), "
              "Rest %d min, %u Byte, %d dBm, verbunden seit %lu s, Pruefsumme %s",
              nm.c_str(), sr, rg(6), rg(3), rg(4), rg(20), fl & 0xFFFF, (fl >> 11) & 1, (fl >> 10) & 1, rm,
              (unsigned)f.size(), rs, since, lo ? "Low-Byte zuerst" : "High-Byte zuerst");
        auto &dm = dumped[mac];
        if (!dm.first || millis() - dm.first > 600000 || dm.second != fl || since < 15) {
          dm = {millis() | 1, fl};
          size_t nreg = f.size() > 6 ? (f.size() - 6) / 2 : 0;
          for (size_t r0 = 0; r0 < nreg; r0 += 16) {
            char line[200];
            int k = snprintf(line, sizeof(line), "Register %2u-%2u:", (unsigned)r0, (unsigned)std::min(nreg, r0 + 16) - 1);
            for (size_t r = r0; r < nreg && r < r0 + 16; r++) k += snprintf(line + k, sizeof(line) - k, " %04X", rg((int)r) & 0xFFFF);
            log_w("BMS %s: %s", nm.c_str(), line);
          }
        }
      }
    } else {   // keine Antwort: beim naechsten Mal die andere Reihenfolge der Pruefsumme probieren
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        b->rid = lo ? 0 : 1;
        logf("%s: BrightEMS ohne Antwort – naechste Abfrage mit Pruefsumme %s", b->name.c_str(),
             b->rid ? "Low-Byte zuerst" : "High-Byte zuerst");
        if (dbglog_on()) log_w("BMS %s: BrightEMS %s", b->name.c_str(), s_pq_diag.c_str());   // gesendet/empfangen roh
      }
    }
#endif
#if BMS_ANKER_ON
  } else if (is_anker(model)) {
    // Anker SOLIX (bms_ps.inc): Dauerverbindung – beim ersten Mal anmelden, dann schalten, Werte anfordern und auswerten
    AkSess s;
    int8_t wac = -1, wdc = -1;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        s = b->ak;
        wac = b->want_ac;
        wdc = b->want_dc;
      }
    }
    if (!s.authorized) {
      bool okn = ak_negotiate(mac, wr, s);
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        b->ak = s;
        if (okn) {
          b->ak_outer = s.enc_outer ? 1 : 0;
          logf("%s: Anker angemeldet (%s)", b->name.c_str(), s.enc_outer ? "verschluesselt" : "offen");
        } else if (!s.replied) {
          b->ak_outer = s.enc_outer ? 0 : 1;   // abgelehnt: beim naechsten Verbinden die andere Huelle
        }
      }
    }
    if (s.authorized) {
      const AkLayout &L = ak_layout(model);
      if (wac >= 0 && L.cmd_ac) ak_command(mac, wr, s, L.cmd_ac, wac);
      if (wdc >= 0 && L.cmd_dc) ak_command(mac, wr, s, L.cmd_dc, wdc);
      if (L.cmd_sub) ak_command(mac, wr, s, L.cmd_sub, -1);   // Werte anfordern bzw. abonnieren
      ok = ak_telemetry(mac, s, model, soc, temp, ex, 8000);
      if (ok && (wac >= 0 || wdc >= 0)) {
        Lock l;
        Bat *b = find_mac(mac);
        if (b) {
          logf("%s: Ausgang geschaltet (AC %d, DC %d)", b->name.c_str(), wac, wdc);
          if (b->want_ac == wac) b->want_ac = -1;
          if (b->want_dc == wdc) b->want_dc = -1;
        }
      }
    }
    if (!ok) pq_note(nullptr, 0, true, s.authorized ? "x" : "");
#endif
#if BMS_ECOFLOW_ON
  } else if (is_ecoflow(model)) {
    // EcoFlow (bms_ps.inc): Dauerverbindung – beim ersten Mal anmelden, dann schalten und Meldungen auswerten
    EfSess s;
    std::string sn;
    int8_t wac = -1, wdc = -1;
    Extra acc;
    float esoc = NAN, etemp = NAN, evolt = NAN;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        s = b->ef;
        sn = b->serial;
        wac = b->want_ac;
        wdc = b->want_dc;
        acc = b->ef_ex;
        esoc = b->ef_soc;
        etemp = b->ef_temp;
        evolt = b->ef_volt;
      }
    }
    bool fresh = false;
    if (s_ef_uid.empty() || sn.size() < 8) {
      static uint32_t last_hint = 0;
      if (!last_hint || millis() - last_hint > 300000) {
        last_hint = millis();
        logf("%s: %s", mac.c_str(), sn.size() < 8 ? "EcoFlow-Seriennummer fehlt – bitte ueber die Suche neu hinzufuegen"
                                                   : "EcoFlow-Benutzer-ID fehlt – im Editor (Power Stations) anmelden");
      }
    } else {
      if (!s.authed) {
        bool oka = ef_auth(mac, wr, s, model, sn, acc, esoc, etemp, evolt);
        if (oka) logf("%s: EcoFlow angemeldet", mac.c_str());
        fresh = oka && !isnan(esoc);
      }
      if (s.authed) {
        if (wac >= 0) ef_switch(wr, s, model, sn, true, wac);
        if (wdc >= 0) ef_switch(wr, s, model, sn, false, wdc);
        std::vector<EfPkt> pk;
        for (uint32_t t0 = millis(); millis() - t0 < 5000;) {
          pk.clear();
          ef_drain(mac, s, model == BMS_ECOFLOW_PB, nullptr, pk);
          for (auto &p : pk) fresh |= ef_values(model, p, acc, esoc, etemp, evolt);
          if (fresh && millis() - t0 > 1500) break;
          delay(100);
        }
        if (wac >= 0) acc.ac_on = wac;
        if (wdc >= 0) acc.dc_on = wdc;
      }
    }
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) {
        b->ef = s;
        b->ef_ex = acc;
        b->ef_soc = esoc;
        b->ef_temp = etemp;
        b->ef_volt = evolt;
        if (s.authed && (wac >= 0 || wdc >= 0)) {
          logf("%s: Ausgang geschaltet (AC %d, DC %d)", b->name.c_str(), wac, wdc);
          if (b->want_ac == wac) b->want_ac = -1;
          if (b->want_dc == wdc) b->want_dc = -1;
        }
      }
    }
    if (fresh && !isnan(esoc)) {
      ok = true;
      soc = esoc;
      temp = etemp;
      v = evolt;
      ex = acc;
    } else if (s.authed) {
      pq_note(nullptr, 0, true, "x");
    }
#endif
#if BMS_ECOWORTHY_ON
  } else if (model == BMS_ECOWORTHY) {
    // Eco-Worthy: zwei Startbefehle, danach schickt der Akku die Rahmen A1 (Werte) und A2 (Zellen, Temperaturen)
    static const uint8_t INIT1[18] = {0xFF, 0x08, 0x02, 0x00, 0x0B, 0x01, 0x00, 0x64, 0x01, 0xFF,
                                      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x2D};
    static const uint8_t INIT2[18] = {0xFF, 0x08, 0x02, 0x00, 0x0B, 0x01, 0x00, 0x14, 0x01, 0xFF,
                                      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x65, 0xEF};
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (b) b->eco_a1.clear(), b->eco_a2.clear();
    }
    pq_write(wr, INIT1, 18, false);
    delay(150);
    pq_write(wr, INIT2, 18, false);
    std::string f1, f2;
    for (uint32_t t0 = millis(); millis() - t0 < 4000 && (f1.empty() || f2.empty());) {
      delay(50);
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) break;
      f1 = b->eco_a1;
      f2 = b->eco_a2;
    }
    if (f1.size() >= 53) {
      const uint8_t *q = (const uint8_t *)f1.data();
      auto be = [&](int x) -> uint16_t { return q[x] << 8 | q[x + 1]; };
      bool v1 = q[0] == 0xA1;   // Version 1: Strom in 0,01 A, Version 2: 0,1 A
      soc = be(16);
      v = be(20) / 100.0f;
      a = (int16_t)be(22) / (v1 ? 100.0f : 10.0f);
      cap = be(26) / 100;
      alarms = be(51);
      ok = true;
      if (f2.size() >= 84) {
        const uint8_t *t = (const uint8_t *)f2.data();
        int nc = t[14] << 8 | t[15];
        for (int k = 0; k < nc && k < 32 && 17 + 2 * k < (int)f2.size(); k++) {
          uint16_t mv = t[16 + 2 * k] << 8 | t[17 + 2 * k];
          if (mv) cmv.push_back(mv);
        }
        int nt = t[80] << 8 | t[81];
        if (nt > 0 && f2.size() >= 84) temp = (int16_t)(t[82] << 8 | t[83]) / 10.0f;
      }
    } else {
      pq_note(INIT2, 18, true, f1.empty() ? std::string() : f1);
    }
#endif
#if BMS_ANT_ON
  } else if (model == BMS_ANT) {
    // ANT: Status anfordern (7E A1 01 0000 BE CRC AA 55), Antwort Typ 0x11; Felder hinter Zellen und Temperaturen
    uint8_t req[10] = {0x7E, 0xA1, 0x01, 0x00, 0x00, 0xBE, 0, 0, 0xAA, 0x55};
    uint16_t c = mb_crc(req + 1, 5);
    req[6] = c & 0xFF;
    req[7] = c >> 8;
    for (int attempt = 0; attempt < 2 && !ok; attempt++) {
      if (!pq_ask(mac, wr, req, 10, 7, 0, d, 3000) || d.size() < 90) continue;
      const uint8_t *q = (const uint8_t *)d.data();
      int cells = q[9] > 32 ? 32 : q[9], tc = q[8] > 6 ? 6 : q[8];
      int sh = (tc + cells) * 2;
      if ((size_t)(62 + sh) > d.size()) continue;
      auto u16 = [&](int x) -> uint16_t { return q[x] | q[x + 1] << 8; };
      auto u32 = [&](int x) -> uint32_t { return q[x] | q[x + 1] << 8 | q[x + 2] << 16 | (uint32_t)q[x + 3] << 24; };
      v = u16(38 + sh) / 100.0f;
      a = (int16_t)u16(40 + sh) / 10.0f;
      soc = u16(42 + sh);
      uint16_t pr = u16(46 + sh);
      alarms = (((pr >> 8) != 0x1 && (pr >> 8) != 0x4 && (pr >> 8) != 0xF) ? (pr & 0xF00) : 0) |
               (((pr & 0xF) != 0x1 && (pr & 0xF) != 0x4 && (pr & 0xF) != 0xB && (pr & 0xF) != 0xF) ? (pr & 0xF) : 0);
      chg_on = q[46 + sh] == 0x1;
      dis_on = q[47 + sh] == 0x1;
      cap = (int)(u32(50 + sh) / 1000000UL);
      for (int k = 0; k < cells; k++)
        if (u16(34 + 2 * k)) cmv.push_back(u16(34 + 2 * k));
      if (tc > 0) {
        float sum = 0;
        for (int t = 0; t < tc; t++) sum += (int16_t)u16(34 + cells * 2 + 2 * t);
        temp = sum / tc;
      }
      ok = true;
    }
#endif
#if BMS_VATRER_ON
  } else if (model == BMS_VATRER) {
    // Vatrer (Modbus, Geraet 0x02): 0x00 x20 = Werte, 0x34 x18 = Temperaturen/Schalter/Alarme (Positionen ohne Kopf)
    auto rd = [&](uint16_t reg, uint16_t cnt) -> bool {
      s_mb_addr = 0x02;
      uint8_t req[8] = {0x02, 0x03, (uint8_t)(reg >> 8), (uint8_t)reg, (uint8_t)(cnt >> 8), (uint8_t)cnt, 0, 0};
      uint16_t c = mb_crc(req, 6);
      req[6] = c & 0xFF;
      req[7] = c >> 8;
      for (int attempt = 0; attempt < 2; attempt++)
        if (pq_ask(mac, wr, req, 8, 2, (uint8_t)(cnt * 2), d, 2500)) return true;
      return false;
    };
    auto be16 = [&](int x) -> uint16_t { return (uint8_t)d[x] << 8 | (uint8_t)d[x + 1]; };
    if (rd(0x0000, 0x14) && d.size() >= 16) {
      v = be16(0) / 100.0f;
      a = (int32_t)((uint32_t)be16(2) << 16 | be16(4)) / 100.0f;
      soc = be16(6);
      cyc = be16(12);
      ok = true;
      if (rd(0x0034, 0x12) && d.size() >= 30) {
        int tc = be16(0) > 6 ? 6 : be16(0);
        if (tc > 0) temp = (int16_t)be16(2);
        alarms = 0;
        for (int i = 14; i < 29; i++) alarms |= (uint8_t)d[i];
        chg_on = d[29] & 0x10;
        dis_on = d[29] & 0x20;
      }
      if (full && rd(0x0015, 0x1F) && d.size() >= 4) {   // Zellen (wie aiobmsble)
        int nc = be16(0) > 31 ? 31 : be16(0);
        for (int k = 0; k < nc && 3 + 2 * k < (int)d.size(); k++)
          if (be16(2 + 2 * k)) cmv.push_back(be16(2 + 2 * k));
      }
    }
#endif
#if BMS_BTBAT_ON
  } else if (model == BMS_BTBAT) {
    // Nur diese eine Leseanfrage; der erste Versuch geht an die Characteristic aus btbat_connect, der zweite an die andere
    for (int attempt = 0; attempt < 2 && !ok; attempt++) {
      if (attempt) {
        NimBLERemoteService *svc = cl && cl->isConnected() ? cl->getService(NimBLEUUID((uint16_t)0xFFF0)) : nullptr;
        bool was1 = wr->getUUID() == NimBLEUUID((uint16_t)0xFFF1);
        NimBLERemoteCharacteristic *o = svc ? svc->getCharacteristic(NimBLEUUID((uint16_t)(was1 ? 0xFFF2 : 0xFFF1))) : nullptr;
        if (o && (o->canWrite() || o->canWriteNoResponse())) {
          wr = o;
          Lock l;
          Bat *b = find_mac(mac);
          if (!b) return;
          b->wr = o;
          b->wr_resp = !o->canWriteNoResponse() && o->canWrite();
        }
      }
      if (!pq_ask(mac, wr, (const uint8_t *)BTBAT_REQ, sizeof(BTBAT_REQ) - 1, 11, 0, d, 3000)) continue;
      BtBatValues r;
      ok = btbat_parse(d, r);
      if (!ok || dbglog_on()) {
        std::string h;
        char x[3];
        for (size_t k = 0; k < d.size() && k < 90; k++) {
          snprintf(x, sizeof(x), "%02X", (uint8_t)d[k]);
          h += x;
        }
        log_w("BMS %s: BT-Battery %s: %s", mac.c_str(), ok ? "Antwort" : "unplausibel", h.c_str());
      }
      if (!ok) continue;
      cmv = r.cells;
      v = r.volt;
      a = r.amp;
      soc = r.soc;
      cyc = r.cycles;
      cap = r.cap_ah;
      if (r.has_temp) temp = r.temp;
      state = r.state == 0xF001 ? 1 : r.state == 0xF002 ? 2 : 0;
      alarms = r.alarms;
    }
#endif
#if BMS_BERGER_ON
  } else if (model == BMS_BERGER) {
    // Abfrage ":015150000EFE~" (wie die App alle ~1,5 s). Antwort ":0154…~", ab Zeichen 25 Hex-Text:
    // 16 Zellen je 4 (mV) · Zustand 4 (F000 Ruhe, F001 laden, F002 entladen, sonst Alarm) · 4 frei · 4 Temperaturen
    // je 2 (-40 °C) · 4 frei · Strom 8 (mA, Bit 31 = negativ) · 8 frei · Spannung 4 (mV) · 6 frei · Zyklen 4 · SoC 2 ·
    // Nennkapazitaet 8 (mAh)
    static const char REQ[] = ":015150000EFE~";
    for (int attempt = 0; attempt < 2 && !ok; attempt++) {
      if (!pq_ask(mac, wr, (const uint8_t *)REQ, sizeof(REQ) - 1, 8, 0, d, 2500)) continue;
      if (dbglog_on()) log_w("BMS %s: Berger-Antwort %u Zeichen: %.200s", mac.c_str(), (unsigned)d.size(), d.c_str());
      if (d.size() < 150) continue;
      bool hex = true;
      for (size_t k = 1; k < 149; k++) hex &= isxdigit((unsigned char)d[k]) != 0;
      if (!hex) continue;
      auto hx = [&](size_t o, size_t n) -> uint32_t { return (uint32_t)strtoul(d.substr(o, n).c_str(), nullptr, 16); };
      for (int k = 0; k < 16; k++) {
        uint32_t mv = hx(25 + 4 * k, 4);
        if (mv > 1000 && mv < 5000) cmv.push_back((uint16_t)mv);
      }
      uint32_t st = hx(89, 4);
      state = st == 0xF001 ? 1 : st == 0xF002 ? 2 : 0;
      alarms = (st == 0xF000 || st == 0xF001 || st == 0xF002) ? 0 : st;
      float ts = 0;
      int tn = 0;
      for (int k = 0; k < 4; k++) {
        uint32_t t = hx(97 + 2 * k, 2);
        if (t) {
          ts += (int)t - 40;
          tn++;
        }
      }
      if (tn) temp = ts / tn;
      uint32_t cur = hx(109, 8);
      a = (cur & 0x7FFFFFFFu) / 1000.0f * ((cur & 0x80000000u) ? -1.0f : 1.0f);
      v = hx(125, 4) / 1000.0f;
      cyc = (int)hx(135, 4);
      soc = (float)hx(139, 2);
      cap = (int)lroundf(hx(141, 8) / 1000.0f);
      ok = v > 5 && v < 70 && soc <= 100;
    }
#endif
#if BMS_ECTIVE_ON
  } else if (model == BMS_ECTIVE) {
    // "OK" an den Schreibkanal (2AF1) schreiben; der Regler streamt daraufhin einen 39-stelligen ASCII-Dezimalrahmen
    // (20+19 Zeichen). Zeichenweise auswerten (Zuordnung aus der App com.xuaya.olyssolar, EIGENE Umsetzung):
    //  [0..2] Ladestrom /10 A, [3..5] Batteriespannung /10 V, [6..8] PV-Leistung W, [9..13] geladene Ah,
    //  [14..19] geladene Energie Wh, [20..22] PV-Spannung /10 V, [23]/[24] Ladezustand (0/0=laedt, 0/1=voll),
    //  [25..28] Alarme (Regler heiss / Batterie Ueber- / PV Ueber- / Batterie Unterspannung), [29] Last an,
    //  [30..32] Laststrom /10 A, [33..35] Lastspannung /10 V, [36..38] Lastleistung W. BETA, an keinem Geraet getestet.
    NimBLERemoteCharacteristic *wr = nullptr;
    {
      Lock l;
      if (Bat *b = find_mac(mac)) { wr = b->wr; b->rx.clear(); }
    }
    if (wr) {
      const uint8_t ok[2] = {'O', 'K'};
      pq_write(wr, ok, 2, false);
    }
    for (uint32_t t0 = millis(); millis() - t0 < 3000;) {   // bis 3 s auf einen vollen Rahmen (20+19) warten
      delay(60);
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return;
      if (b->rx.size() >= 60) break;
    }
    std::string rx;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return;
      rx = b->rx;
    }
    // ersten Lauf aus >=39 aufeinanderfolgenden ASCII-Ziffern suchen (das Geraet sendet den Rahmen ohne Trennzeichen)
    std::string f;
    for (size_t i = 0; i < rx.size(); i++) {
      if (isdigit((uint8_t)rx[i])) {
        f += rx[i];
        if (f.size() >= 39) break;
      } else {
        f.clear();
      }
    }
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return;
    b->last_ms = millis();
    if (dbglog_on() && !rx.empty()) {
      std::string hx;
      char t[3];
      for (size_t i = 0; i < rx.size() && i < 240; i++) {
        snprintf(t, sizeof(t), "%02X", (uint8_t)rx[i]);
        hx += t;
      }
      log_w("BMS %s: ECTIVE <- %s (Ziffern: %s)", mac.c_str(), hx.c_str(), f.c_str());
    }
    if (f.size() >= 39) {
      auto num = [&](int a, int n) { return atoi(f.substr(a, n).c_str()); };
      ex = Extra();
      ex.in_v = num(3, 3) / 10.0f;      // Batteriespannung = Ausgang des Reglers
      ex.in_a = num(0, 3) / 10.0f;      // Ladestrom in den Akku
      ex.pv_v = num(20, 3) / 10.0f;
      ex.pv_w = num(6, 3);
      ex.load_a = num(30, 3) / 10.0f;
      ex.load_w = num(36, 3);
      ex.yield_wh = num(14, 6);         // geladene Energie gesamt
      bool full = (f[23] == '0' && f[24] == '1');
      bool chg = (f[23] == '0' && f[24] == '0');
      ex.state = full ? 5 : chg ? 3 : 0;   // voll (Erhaltung) / laedt (Bulk) / nicht laden
      std::string note = "geladen " + std::to_string(num(9, 5)) + " Ah";
      uint32_t al = 0;
      if (f[25] != '0') { note += ", Regler heiß"; al |= 0x08; }
      if (f[26] != '0') { note += ", Batterie Überspannung"; al |= 0x01; }
      if (f[27] != '0') { note += ", PV Überspannung"; al |= 0x02; }
      if (f[28] != '0') { note += ", Batterie Unterspannung"; al |= 0x04; }
      b->volt = ex.in_v;
      b->amp = ex.in_a;
      b->ex = ex;
      b->alarms = al;
      b->bt_note = note;
      b->flags = al ? 0 : 0x01;
      b->has = true;
      b->status = "Verbunden";
    } else {
      b->flags = 0;
      b->status = !wr ? "Kein Schreibkanal (2AF1)" : rx.empty() ? "Keine Daten" : "Rahmen unvollständig";
      if (!b->has) logf("%s: ECTIVE – %s", b->name.c_str(), b->status.c_str());
    }
    s_ver++;
    return;   // selbst abgeschlossen: gemeinsamen Abschluss überspringen
#endif
#if BMS_INTACT_ON
  } else if (model == BMS_INTACT) {
    // intAct Battery-Guard: auf den Notify-Wert warten (Byte 1-2 = mV LE). Batterietyp (6/12/24 V) aus der Hoehe,
    // Ladezustand grob aus der Ruhespannung (Blei) – nur Schaetzung. BETA, an keinem Geraet getestet. Nur Lesen.
    {
      Lock l;
      if (Bat *b = find_mac(mac)) b->rx.clear();
    }
    float volt = NAN;
    for (uint32_t t0 = millis(); millis() - t0 < 3000;) {   // der Sender meldet von selbst; bis 3 s warten
      delay(60);
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return;
      if (b->rx.size() >= 3) {
        const uint8_t *p = (const uint8_t *)b->rx.data();
        size_t off = b->rx.size() - 3;   // jüngsten 3-Byte-Rahmen nehmen
        volt = ((uint16_t)p[off + 1] | (uint16_t)p[off + 2] << 8) / 1000.0f;
        break;
      }
    }
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return;
    b->last_ms = millis();
    if (isfinite(volt) && volt > 1.0f) {
      int type = volt < 9.0f ? 6 : volt < 18.0f ? 12 : 24;
      float n = volt * 12.0f / type;                 // auf 12-V-Ebene normiert
      int soc = (int)lroundf((n - 11.8f) / (12.7f - 11.8f) * 100.0f);
      soc = soc < 0 ? 0 : soc > 100 ? 100 : soc;
      const char *st = n < 12.03f ? "tiefentladen" : n < 12.09f ? "entladen" : n < 12.51f ? "teilgeladen" : "geladen";
      b->volt = volt;
      b->soc = soc;
      b->bt_note = std::string(st) + " (" + std::to_string(type) + " V)";
      b->flags = 0x01 | (soc <= 10 ? 0x08 : 0);
      b->has = true;
      b->status = "Verbunden";
    } else {
      b->flags = 0;
      b->status = "Keine Spannung empfangen";
      if (!b->has) logf("%s: intAct – keine Spannung empfangen", b->name.c_str());
    }
    s_ver++;
    return;   // selbst abgeschlossen
#endif
#if BMS_TBS_ON
  } else if (model == BMS_TBS) {
    // Weg B (QuickLink ueber den Dongle, Dienst 65333333-…). Puffer leeren, NAME-Request + "alles senden" schicken
    // (neue und alte Firmware), dann ~4 s die vom Geraet gesendeten Live-PGNs sammeln und auswerten (tbsq::parse).
    // Nur Lesen. BETA, an keinem Geraet getestet. Bei dbglog Roh-Hex zur Kontrolle.
    NimBLERemoteCharacteristic *wr = nullptr;
    {
      Lock l;
      if (Bat *b = find_mac(mac)) { wr = b->wr; b->rx.clear(); }
    }
    if (wr) {
      uint8_t cmd[24];
      pq_write(wr, cmd, tbsq::nameReq(cmd), false);
      delay(300);
      pq_write(wr, cmd, tbsq::sendAllNew(cmd), false);
      pq_write(wr, cmd, tbsq::sendAllOld(cmd), false);
    }
    for (uint32_t t0 = millis(); millis() - t0 < 4000;) {
      delay(60);
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return;
      if (b->rx.size() > 560) break;
    }
    std::string rx;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return;
      rx = b->rx;
    }
    tbsq::Dev dv;
    tbsq::parse(rx, dv);
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return;
    if (dbglog_on() && !rx.empty()) {
      std::string hx;
      char t[3];
      for (size_t i = 0; i < rx.size() && i < 240; i++) {
        snprintf(t, sizeof(t), "%02X", (uint8_t)rx[i]);
        hx += t;
      }
      log_w("BMS %s: TBS %d Rahmen <- %s", mac.c_str(), dv.frames, hx.c_str());
    }
    tbsq::Bank &B = dv.bank[0];
    b->last_ms = millis();
    if (B.valid) {
      bool first = !b->has;
      b->has = true;
      if (!isnan(B.soc)) b->soc = (int)lroundf(B.soc);
      if (!isnan(B.v)) b->volt = B.v;
      if (!isnan(B.a)) b->amp = B.a;
      if (!isnan(B.temp)) b->temp = B.temp;
      if (!isnan(B.soh) && B.soh >= 0 && B.soh <= 100) b->soh = (int)lroundf(B.soh);
      if (B.cap > 0) b->cap_ah = B.cap;
      std::string note;
      if (B.trem != 0xFFFF && B.trem > 0) note = "Restzeit " + std::to_string((unsigned)B.trem) + " min";
      for (int i = 0; i < dv.errc; i++) {
        if (!note.empty()) note += ", ";
        note += tbsq::errorText(dv.err[i]);
      }
      b->bt_note = note;
      b->flags = dv.errc == 0 ? 0x01 : 0;
      b->status = dv.devid ? ("Verbunden (ID " + std::to_string((unsigned)dv.devid) + ")") : "Verbunden";
      if (first) logf("%s: TBS %.0f %% %.2f V %.2f A (ID %u)", b->name.c_str(), B.valid && !isnan(B.soc) ? B.soc : 0.0f,
                      isnan(B.v) ? 0.0f : B.v, isnan(B.a) ? 0.0f : B.a, (unsigned)dv.devid);
    } else {
      b->flags = 0;
      b->status = !wr ? "Kein Schreibkanal (CA101/CA102)"
                      : dv.frames ? "Rahmen empfangen, keine Bankdaten (ePRO?)"
                                  : "Keine Daten – QuickLink-Dongle/Weg B nötig";
      if (!b->has) logf("%s: TBS – %s", b->name.c_str(), b->status.c_str());
    }
    s_ver++;
    return;
#endif
#if BMS_OFFGRIDTEC_ON
  } else if (model == BMS_OFFGRIDTEC) {
    // Nichts senden: der Akku schickt von selbst (die App fragt nie). Puffer leeren (alte Rahmen der letzten
    // Verbindung), dann bis 8 s auf einen Rahmen mit gueltiger Pruefsumme warten. Nutzdaten Little-Endian:
    // 0 mV (u32) · 4 mA (i32, + laden) · 8 Kapazitaet mAh (u32; ob Rest oder Nenn ist unklar) · 12 Zyklen · 14 SoC % ·
    // 16 Temperatur 0,1 K · 18 Schutzbits (HTC HTD LTC LTD OCD OCC LV HV) · 20 AFE (Bit 5 Kurzschluss) · ab 22 Zellen mV
    {
      Lock l;
      if (Bat *b = find_mac(mac)) b->rx.clear();
    }
    bool got = false;
    for (uint32_t t0 = millis(); !got && millis() - t0 < 8000;) {
      delay(50);
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) break;
      got = ogt_frame(b->rx, d);
      if (!got && b->rx.size() > 400) b->rx.erase(0, b->rx.size() - 130);   // Puffer (max. 600) nicht volllaufen lassen
    }
    if (!got) {
      Lock l;
      Bat *b = find_mac(mac);
      logf("%s: kein Offgridtec-Rahmen in 8 s (%u Zeichen empfangen)", mac.c_str(), b ? (unsigned)b->rx.size() : 0u);
      if (b && dbglog_on() && !b->rx.empty()) log_w("BMS %s: Offgridtec roh: %.160s", mac.c_str(), b->rx.c_str());
    } else if (d.size() == 54) {
      const uint8_t *q = (const uint8_t *)d.data();
      auto u16 = [&](int x) -> uint16_t { return q[x] | q[x + 1] << 8; };
      auto u32 = [&](int x) -> uint32_t { return q[x] | q[x + 1] << 8 | q[x + 2] << 16 | (uint32_t)q[x + 3] << 24; };
      if (dbglog_on()) {
        char hx[109];
        for (int k = 0; k < 54; k++) snprintf(hx + 2 * k, 3, "%02X", q[k]);
        log_w("BMS %s: Offgridtec-Nutzdaten %s", mac.c_str(), hx);
      }
      v = u32(0) / 1000.0f;
      a = (int32_t)u32(4) / 1000.0f;
      uint32_t mah = u32(8);
      if (mah > 0 && mah < 2000000UL) cap = (int)lroundf(mah / 1000.0f);
      cyc = u16(12);
      soc = u16(14);
      uint16_t tk = u16(16);
      if (tk > 2000 && tk < 4000) temp = ((int)tk - 2731) / 10.0f;
      alarms = q[18] | ((q[20] & 0x20) ? 0x100u : 0u);
      for (int k = 0; k < 16; k++) {
        uint16_t mv = u16(22 + 2 * k);
        if (mv > 0) cmv.push_back(mv);
      }
      ok = v > 5 && v < 70 && soc <= 100;
    }
#endif
#if BMS_SMARTBAT_ON
  } else if (model == BMS_SMARTBAT) {
    // Register einzeln abfragen: "+R<Adr><Reg><Anzahl>" XOR Schluessel, Antwort "+RD,<Reg><Daten>" (Little-Endian,
    // bei Anzahl 3 drittes Byte = Faktor). Typ und Schluessel aus dem urspruenglichen Bluetooth-Namen (in serial
    // gespeichert, falls der Akku im Panel umbenannt wurde). Typ B = Smart-Battery-Standard, Typ A = Adresse AA.
    std::string nm;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return;
      nm = b->serial.empty() ? b->name : b->serial;
    }
    bool ta = sb_lower(nm).find("smartbat-a") != std::string::npos;
    uint8_t key = sb_key(nm);
    uint8_t rb[3];
    // -1 keine Antwort, 0 ERR/leer, sonst Anzahl Bytes in rb
    auto rd = [&](uint8_t reg, uint8_t n) -> int {
      char t[9];
      snprintf(t, sizeof(t), "+R%s%02X%02X", ta ? "AA" : "16", reg, n);
      uint8_t q[8];
      for (int k = 0; k < 8; k++) q[k] = (uint8_t)t[k] ^ key;
      s_sb_key = key;
      s_sb_n = n;
      for (int attempt = 0; attempt < 3; attempt++)
        if (pq_ask(mac, wr, q, 8, 9, reg, d, 400)) {
          if (d.empty()) return 0;
          for (size_t k = 0; k < d.size() && k < 3; k++) rb[k] = (uint8_t)d[k];
          return (int)d.size();
        }
      return -1;
    };
    auto w16 = [&](int got) -> int { return got >= 2 ? rb[0] | rb[1] << 8 : got == 1 ? rb[0] : -1; };
    auto s16 = [](int w) -> int { return w >= 0x8000 ? w - 0x10000 : w; };
    auto fac = [&](int got) -> int { return got >= 3 && rb[2] ? rb[2] : 1; };
    if (!ta) {
      int g = rd(0x09, 2);
      if (g >= 2) v = w16(g) / 1000.0f;
      if ((g = rd(0x0A, 3)) >= 2) a = s16(w16(g)) * fac(g) / 1000.0f;
      if ((g = rd(0x0D, 1)) >= 1) soc = rb[0];
      if (full) {
        if ((g = rd(0x08, 2)) >= 2 && w16(g) > 2000 && w16(g) < 4000) temp = (w16(g) - 2731) / 10.0f;
        if ((g = rd(0x17, 2)) >= 2) cyc = w16(g);
        if ((g = rd(0x18, 3)) >= 2 && w16(g) > 0) cap = (int)lroundf(w16(g) * fac(g) / 1000.0f);
        for (uint8_t r = 0x3F; r >= 0x31; r--) {   // Zelle 1 = 0x3F … Zelle 15 = 0x31; 0/ERR = keine weitere Zelle
          g = rd(r, 2);
          if (g < 2 || w16(g) == 0) break;
          cmv.push_back((uint16_t)w16(g));
        }
      }
    } else {
      int g = rd(0x02, 2);
      if (g >= 1) soc = rb[0];
      int f = -1;
      if ((g = rd(0x0A, 3)) >= 3) f = rb[2];   // Faktor fuer den Strom (sonst kein Strom, wie die App)
      if ((g = rd(0x08, 2)) >= 2) v = w16(g) / 1000.0f;
      if (f > 0 && (g = rd(0x10, 2)) >= 2) a = s16(w16(g)) * f / 1000.0f;
      if (full) {
        if ((g = rd(0x0C, 2)) >= 2 && w16(g) > 2000 && w16(g) < 4000) temp = (w16(g) - 2731) / 10.0f;
        if ((g = rd(0x2C, 2)) >= 2) cyc = w16(g);
        if ((g = rd(0x3C, 3)) >= 2 && w16(g) > 0) cap = (int)lroundf(w16(g) * fac(g) / 1000.0f);
      }
    }
    if (dbglog_on())
      log_w("BMS %s: SmartBat Typ %c Schluessel 0x%02X: %.3f V %.3f A %.0f %%", mac.c_str(), ta ? 'A' : 'B', key, v, a, soc);
    ok = v > 5 && v < 70 && soc >= 0 && soc <= 100;
#endif
#if BMS_WATTCYCLE_ON
  } else if (model == BMS_WATTCYCLE) {
    // WATT-Protokoll, nur lesen. Anfrage HEAD FLAG 01 03 REG(2) 00 00 [INFO] CRC(2) 0D. Die App probiert Kopf 7E, dann 1E
    // (an Register 30) und haengt die Pruefsumme mit dem High-Byte zuerst an; ein am Akku getestetes ESPHome-Projekt
    // schickte 1E mit dem Low-Byte zuerst. Beim ersten Mal alle vier Schreibarten probieren und die passende merken.
    // Neues Framing (FLAG 01 + INFO-Block) nur, wenn die Antwort auf Register 30 einen Verbindungsmodus hat und VERSION >= 1.
    int8_t mode = -1, nf = -1;
    bool info = false;
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return;
      mode = b->wc_mode;
      nf = b->wc_new;
      info = b->wc_info;
    }
    auto rd = [&](uint16_t reg, int8_t md, bool newf, uint32_t to) -> bool {
      uint8_t f[24];
      size_t k = 0;
      f[k++] = md & 1 ? 0x1E : 0x7E;
      f[k++] = newf && reg != 30 ? 0x01 : 0x00;
      f[k++] = 0x01;
      f[k++] = 0x03;
      f[k++] = (uint8_t)(reg >> 8);
      f[k++] = (uint8_t)reg;
      f[k++] = 0x00;   // LEN: die App sendet beim Lesen immer 00 00
      f[k++] = 0x00;
      if (newf && reg != 30) {
        static const uint8_t INFO[7] = {0x00, 0x05, 0x01, 0x00, 0x20, 0x00, 0x20};
        if (reg == 140 || reg == 141) {
          memcpy(f + k, INFO, sizeof(INFO));
          k += sizeof(INFO);
        } else {
          f[k++] = 0x00;
          f[k++] = 0x00;
        }
      }
      uint16_t c = mb_crc(f, k);
      f[k++] = md & 2 ? (uint8_t)c : (uint8_t)(c >> 8);
      f[k++] = md & 2 ? (uint8_t)(c >> 8) : (uint8_t)c;
      f[k++] = 0x0D;
      s_wc_reg = reg;
      return pq_ask(mac, wr, f, k, 10, 0, d, to);
    };
    bool found = false;
    if (mode < 0) {
      for (int8_t m2 = 0; m2 < 4 && mode < 0; m2++)
        if (rd(30, m2, false, 1200)) {
          mode = m2;
          size_t nb = d.empty() ? 0 : (uint8_t)d[0];
          nf = !d.empty() && d.size() >= 1 + nb + 2 && s_wc_ver >= 1 ? 1 : 0;
        }
      for (int8_t m2 = 0; m2 < 4 && mode < 0; m2++)   // Register 30 unbekannt: gleich die Werte probieren
        if (rd(140, m2, false, 1500)) {
          mode = m2;
          nf = 0;
        }
      found = mode >= 0;
    }
    auto u16 = [&](size_t o) -> uint16_t { return (uint16_t)((uint8_t)d[o] << 8 | (uint8_t)d[o + 1]); };
    // Strom: Bit 15 = negativ (entladen), Bit 14 = Wert in 0,1 A (sonst ganze A), Bit 13..0 = Betrag
    auto cur = [](uint16_t w) -> float {
      float x = (w & 0x3FFF) / ((w & 0x4000) ? 10.0f : 1.0f);
      return (w & 0x8000) ? -x : x;
    };
    auto tmp = [](uint16_t r) -> float { return ((int)r - 2730) / 10.0f; };
    int soh = -1;
    bool got = mode >= 0 && rd(140, mode, nf == 1, 2500);
    if (mode >= 0 && !got && rd(140, mode, nf != 1, 2500)) {   // andere Rahmenart probieren
      got = true;
      nf = nf == 1 ? 0 : 1;
    }
    if (got && d.size() >= 1) {
      // Register 140: N · N Zellen (mV) · M · MOS-, Platinen- und M-2 Zelltemperaturen ((roh - 2730) / 10 °C) · Strom ·
      // Spannung /100 · Rest /10 Ah · Voll /10 Ah · Zyklen · Nenn /10 Ah · SoC % · [SoH % …]
      size_t p = 0, n = d.size();
      uint8_t nc = (uint8_t)d[p++];
      if (nc >= 1 && nc <= 32 && p + 2u * nc + 1 <= n) {
        std::vector<uint16_t> cells;
        for (int k = 0; k < nc; k++, p += 2) cells.push_back(u16(p));
        uint8_t nt = (uint8_t)d[p++];
        if (nt >= 2 && nt <= 16 && p + 2u * nt + 14 <= n) {
          float sum = 0;
          int cnt = 0;
          for (int k = 2; k < nt; k++, cnt++) sum += tmp(u16(p + 2 * k));
          temp = cnt ? sum / cnt : tmp(u16(p + 2));   // Zellfuehler, sonst Platine
          p += 2u * nt;
          a = cur(u16(p));
          v = u16(p + 2) / 100.0f;
          rem_ah = u16(p + 4) / 10.0f;
          float full_ah = u16(p + 6) / 10.0f, design_ah = u16(p + 10) / 10.0f;
          cyc = u16(p + 8);
          soc = u16(p + 12);
          p += 14;
          if (p + 2 <= n) soh = u16(p);
          cap = (int)lroundf(design_ah > 0 ? design_ah : full_ah);
          cmv = cells;
          ok = v > 5 && v < 70 && soc >= 0 && soc <= 100;
        }
      }
      if (!ok) {
        char hx[100] = "";
        for (size_t k = 0; k < d.size() && k < 32; k++) snprintf(hx + 3 * k, 4, "%02X ", (uint8_t)d[k]);
        s_pq_diag = "Register 140: " + std::to_string(d.size()) + " Byte " + hx;
      }
    }
    // Register 141: N · N Zellzustaende · M · M Temperaturzustaende · Ladestrom-, Spannungs-, Entladestrom-Zustand · Modus ·
    // Status 1 (Schutz Spannung/Strom) · Status 2 (Schutz Temperatur) · Status 3 (Bit 1 Lade-MOS, Bit 2 Entlade-MOS) ·
    // frei · Status 5 (Fehler) · 2 frei · Warnung 1 · Warnung 2 · Balancing
    if (ok && rd(141, mode, nf == 1, 2000) && d.size() >= 2) {
      size_t p = 0, n = d.size();
      p += 1 + (uint8_t)d[0];
      if (p < n) {
        p += 1 + (uint8_t)d[p];
        if (p + 13 <= n) {
          const uint8_t *s = (const uint8_t *)d.data() + p + 4;
          alarms = s[0] | s[1] << 8 | (uint32_t)s[4] << 16;   // Schutzabschaltungen und Fehler (Warnungen nicht)
          chg_on = s[2] & 0x02;
          dis_on = s[2] & 0x04;
          if (dbglog_on())
            log_w("BMS %s: WattCycle Modus %u, Status %02X %02X %02X %02X, Warnung %02X %02X", mac.c_str(), s[-1], s[0], s[1],
                  s[2], s[4], s[7], s[8]);
        }
      }
    }
    // Register 146 (einmal): Firmware, Hersteller, Seriennummer je 20 Zeichen
    std::string fw, manu, sn;
    bool info_new = false;
    if (ok && !info && rd(146, mode, nf == 1, 2000)) {
      auto str = [&](size_t at) -> std::string {
        std::string r;
        for (size_t k = at; k < at + 20 && k < d.size() && d[k]; k++)
          if ((uint8_t)d[k] >= 0x20 && (uint8_t)d[k] < 0x7F) r.push_back(d[k]);
        while (!r.empty() && r.back() == ' ') r.pop_back();
        return r;
      };
      fw = str(0);
      manu = str(20);
      sn = str(40);
      info = info_new = true;
    }
    {
      Lock l;
      Bat *b = find_mac(mac);
      if (!b) return;
      if (found)
        logf("%s: WattCycle antwortet auf Kopf %s, Pruefsumme %s, %s Framing", b->name.c_str(), mode & 1 ? "1E" : "7E",
             mode & 2 ? "Low-Byte zuerst" : "High-Byte zuerst", nf == 1 ? "neues" : "altes");
      if (!ok && mode >= 0 && !got) mode = -1;   // gar keine Antwort mehr: beim naechsten Mal neu suchen
      b->wc_mode = mode;
      b->wc_new = nf;
      b->wc_info = info;
      if (ok && soh >= 0 && soh <= 100) b->soh = soh;
      if (info_new) {
        if (!fw.empty()) b->firmware = fw;
        if (!sn.empty()) b->serial = sn;
        logf("%s: WattCycle Firmware \"%s\", Hersteller \"%s\", Seriennummer \"%s\"", b->name.c_str(), fw.c_str(), manu.c_str(),
             sn.c_str());
      }
    }
    if (dbglog_on())
      log_w("BMS %s: WattCycle %.2f V %.1f A %.0f %% %u Zellen", mac.c_str(), v, a, soc, (unsigned)cmv.size());
#endif
#if BMS_HEATER_ON
  } else if (model == BMS_HEATER) {
    ok = heater_poll(mac, wr);
#endif
#if BMS_AQUAMETER_ON
  } else if (model == BMS_AQUAMETER) {
    ok = aq_poll(mac, wr);
#endif
#if BMS_FRIDGE_ON
  } else if (model == BMS_FRIDGE) {
    ok = fridge_poll(mac, wr);
#endif
#if BMS_TRUMA_COOLER_ON
  } else if (model == BMS_TRUMA_C44 || model == BMS_TRUMA_C69) {
    ok = tc_poll(mac, wr, model == BMS_TRUMA_C69);
#endif
#if BMS_ENGEL_ON
  } else if (model == BMS_ENGEL) {
    ok = engel_poll(mac, wr);
#endif
#if BMS_ICECO_ON
  } else if (model == BMS_ICECO) {
    ok = iceco_poll(mac, wr);
#endif
#if BMS_CFX_ON
  } else if (model == BMS_CFX) {
    ok = cfx_poll(mac, wr);
    if (!ok) return;   // noch keine Werte (Kopplung/Handshake laeuft) – kein Fehler zaehlen
#endif
#if BMS_INDUS_ON
  } else if (model == BMS_INDUS) {
    ok = indus_poll(mac, wr, full);
#endif
#if BMS_PQ_ON
  } else if (model == BMS_PQ_ASCII) {
    // ~11014642E00201FD35\r : Messwerte, Akku 01
    static const char REQ[] = "~11014642E00201FD35\r";
    for (int attempt = 0; attempt < 2 && !ok; attempt++) {
      if (!pq_ask(mac, wr, (const uint8_t *)REQ, sizeof(REQ) - 1, 1, 0, d, 2500)) continue;
      const uint8_t *p = (const uint8_t *)d.data();
      size_t n = d.size(), i = 0;
      if (n < 1) continue;
      uint8_t m = p[i++];
      if (n < 1 + 2u * m + 1) continue;
      uint8_t tc = p[1 + 2 * m], nmos = tc >> 4, nct = tc & 0x0F;
      if (n != 2u * m + 2u * (nmos + nct) + 23) {
        logf("%s: ASCII-Antwort hat unerwartete Laenge %u", mac.c_str(), (unsigned)n);
        continue;
      }
      for (uint8_t k = 0; k < m; k++, i += 2) cmv.push_back((uint16_t)be16s(p + i));
      i++;
      i += 2 * nmos;
      for (uint8_t k = 0; k < nct; k++, i += 2) {
        float t = be16s(p + i) / 10.0f;
        if (isnan(temp) || t > temp) temp = t;
      }
      a = be16s(p + i) / 10.0f;
      i += 2;
      v = (uint16_t)be16s(p + i) / 10.0f;
      i += 2;
      soc = be16s(p + i);
      i += 3;
      cyc = (uint16_t)be16s(p + i);
      ok = true;
    }
  } else if (model == BMS_PQ_HEX) {
    auto ask = [&](uint8_t cmd) -> bool {
      uint8_t req[7] = {0xAA, 0x55, cmd, 0x00, cmd, 0x0A, 0x0D};
      for (int attempt = 0; attempt < 2; attempt++)
        if (pq_ask(mac, wr, req, 7, 0, cmd, d, 1500)) return true;
      return false;
    };
    if (full && ask(0x15) && d.size() >= 4) {   // Kapazitaet Ah, Zyklen
      const uint8_t *p = (const uint8_t *)d.data();
      cap = (uint16_t)le16s(p);
      cyc = (uint16_t)le16s(p + 2);
    }
    bool s1 = !full || (ask(0x0A) && d.size() >= 2);   // SoC, MOS-Status – nur jede Minute
    if (s1 && full) {
      soc = (uint8_t)d[0];
      mos = (uint8_t)d[1];
      // Die Deutung der App (oberes Nibble 0 = Laden an, unteres 2 = Entladen an) passt nicht zum Akku (zeigte
      // bei 98 % in Ruhe beides aus) – vorerst nicht auswerten, Rohwert steht im Protokoll.
    }
    bool s2 = ask(0x0B) && d.size() >= 8;   // Spannung mV, Strom mA (+ laden)
    if (s2) {
      const uint8_t *p = (const uint8_t *)d.data();
      v = le32(p) / 1000.0f;
      a = (int32_t)le32(p + 4) / 1000.0f;
    }
    if (full && ask(0x09) && d.size() >= 2) temp = le16s((const uint8_t *)d.data());
    for (uint8_t g = 0; full && g < 4 && cmv.size() < cells; g++) {
      if (!ask(0x05 + g)) break;
      const uint8_t *p = (const uint8_t *)d.data();
      for (size_t k = 0; k + 1 < d.size() && k < 10; k += 2) cmv.push_back((uint16_t)le16s(p + k));
    }
    if (cmv.size() > cells) cmv.resize(cells);
    if (full && ask(0x21) && d.size() >= 4) {
      const uint8_t *p = (const uint8_t *)d.data();
      alarms = p[1] | p[2] << 8 | (uint32_t)p[3] << 16;
    }
    ok = s1 && s2;
#endif
  }
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return;
  if (!ok) {
    logf("%s: keine gueltige Antwort – %s", b->name.c_str(), s_pq_diag.c_str());
    if (s_pq_rxlen == 0 && ++b->silent >= 2) {   // gar nichts zurueck: andere Schreibart probieren
      b->silent = 0;
      b->wr_resp = !b->wr_resp;
      logf("%s: schreibe jetzt %s Bestaetigung", b->name.c_str(), b->wr_resp ? "mit" : "ohne");
    }
    return;
  }
  b->silent = 0;
  if (model == BMS_HEATER || model == BMS_FRIDGE || model == BMS_INDUS || model == BMS_TRUMA_C44 ||
      model == BMS_TRUMA_C69 || model == BMS_CFX || model == BMS_ENGEL || model == BMS_ICECO || model == BMS_AQUAMETER) {   // Werte hat *_poll schon eingetragen
    if (model == BMS_AQUAMETER && !b->has)
      logf("%s: Tank %.1f von %.0f l, Reserve %.0f l, heute %.1f l", b->name.c_str(), b->aq_cur, b->aq_max, b->aq_low, b->aq_today);
    b->has = true;
    b->last_ms = millis();
    int lv = 0;
    if (model == BMS_INDUS) bms_indus_msg(b->in.err, &lv);
    if (model == BMS_AQUAMETER && b->aq_low > 0 && b->aq_cur <= b->aq_low) lv = 1;   // Reserve erreicht
    b->flags = (model == BMS_HEATER ? b->ht_err == 0 : lv == 0) ? 0x01 : 0;
    b->status = "Verbunden";
    s_ver++;
    return;
  }
  if (model == BMS_SS_TANK) {   // Tankmodul: nur Fuellstaende und Temperaturen
    bool first = !b->has;
    for (int k = 0; k < BMS_TANKS; k++) {
      b->ss_raw[k] = ss_raw[k];
      b->ss_traw[k] = ss_traw[k];
    }
    if (first)
      logf("%s: Rohwerte %d / %d / %d / %d, Temperatur %d / %d / %d / %d", b->name.c_str(), ss_raw[0], ss_raw[1], ss_raw[2],
           ss_raw[3], ss_traw[0], ss_traw[1], ss_traw[2], ss_traw[3]);
    b->has = true;
    b->last_ms = millis();
    b->flags = 0x01;
    b->status = "Verbunden";
    s_ver++;
    return;
  }
  if (!b->has || (mos >= 0 && mos != b->mos_raw))
    logf(mos >= 0 ? "%s: %.0f %% %.2f V %.2f A, MOS-Status 0x%02X" : "%s: %.0f %% %.2f V %.2f A", b->name.c_str(), soc,
         v, a, mos);
  if (mos >= 0) b->mos_raw = mos;
  b->has = true;
  b->last_ms = millis();
  if (!isnan(soc)) b->soc = (int)lroundf(soc);
  soc = b->soc;   // ohne neue Abfrage: letzter Ladezustand (fuer Restzeit und Zustand)
  b->volt = v;
  b->amp = a;
  if (!isnan(temp)) b->temp = temp;   // seltene Werte nur bei der vollen Abfrage
  if (cyc >= 0) b->cycles = cyc;
  if (cap > 0) b->cap_ah = cap;
  if (!cmv.empty()) b->cell_mv = cmv;
  if (full || model != BMS_PQ_HEX) b->alarms = alarms;
  alarms = b->alarms;
  b->chg_on = chg_on;
  b->dis_on = dis_on;
  b->ex = ex;
  // Restzeit wie die App: ab 0,5 A, mit Kapazitaet
  b->ttg = -1;
  if (b->cap_ah > 0 && isfinite(a) && a <= -0.5f) b->ttg = (int32_t)(soc / 100.0f * b->cap_ah / -a * 3600.0f);
  if (model == BMS_BULLTRON) {
    // Zustandsregister des Akkus statt Stromschwelle; Lade-/Entlade-MOSFET sind hier eindeutig dokumentiert
    if (state == 1) a = fabsf(a);
    if (state == 2) a = -fabsf(a);
    b->amp = a;
    b->flags = (alarms ? 0 : 0x01) | (state == 2 ? 0x02 : 0) | (state == 1 ? 0x04 : 0) | (soc <= 10 ? 0x08 : 0) |
               (chg_on ? 0x10 : 0) | (dis_on ? 0x20 : 0);
    b->ttg = -1;
    if (b->cap_ah > 0 && state == 2 && fabsf(a) > 0.05f) b->ttg = (int32_t)(soc / 100.0f * b->cap_ah / fabsf(a) * 3600.0f);
    (void)rem_ah;
    b->status = "Verbunden";
    s_ver++;
    return;
  }
  // Zustand in die gemeinsamen Flags (wie Super B): ok, entlaedt, laedt, niedrig, Laden erlaubt, Entladen erlaubt
  b->flags = (alarms ? 0 : 0x01) | (a < -0.2f ? 0x02 : 0) | (a > 0.2f ? 0x04 : 0) | (soc <= 10 ? 0x08 : 0) |
             (chg_on ? 0x10 : 0) | (dis_on ? 0x20 : 0);
  b->status = "Verbunden";
  s_ver++;
}

// ---------------------------------------------------------------- oeffentliche API
void bms_begin() {
  if (s_mtx) return;
  s_mtx = xSemaphoreCreateRecursiveMutex();
  load();
#if BMS_AQUAMETER_ON
  pt_ext_add(&AQ_EXT);
#endif
#if BMS_ECOFLOW_ON
  {
    Preferences p;
    if (p.begin("bms", true)) {
      s_ef_uid = p.getString("efuid", "").c_str();
      p.end();
    }
  }
#endif
  uint32_t now = millis();
  for (auto &b : s_bats) b.next_try = now + 15000;   // erst nach dem Start von WLAN und Display
#if WITH_CAN && BMS_CANBAT_ON
  if (can_available()) can_subscribe(0x350, 0x7F0, cb_frame);   // 0x350..0x35F (laeuft nur, wenn CAN an ist)
#endif
#if WITH_NBUS && BMS_NBUS_ON
  nbus_set_handler(nb_frame);   // Büttner / Dometic am N-BUS-Kabel (läuft nur, wenn der N-BUS eingeschaltet ist)
#endif
}

#if BMS_REMOTE
uint32_t bms_version() { return s_ver + panelsat_dev_version() * 7919; }
#else
uint32_t bms_version() { return s_ver; }
#endif

bool bms_has_devices() {
  if (!s_mtx) return false;
  Lock l;
  return !s_bats.empty();
}

static BmsInfo info_of(const Bat &b) {
  BmsInfo i;
  i.key = BMS_KEY_PREFIX + b.mac;
  i.mac = b.mac;
  i.name = b.name;
  i.model = b.model;
  i.model_text = b.model_text.empty() ? bms_model_text(b.model) : b.model_text;
  i.serial = b.serial;
  i.firmware = b.firmware;
  i.connected = b.connected || (b.polled() && b.last_ms && millis() - b.last_ms < 3 * PQ_POLL_MS);
  i.has = b.has;
  i.age_s = b.last_ms ? (int32_t)((millis() - b.last_ms) / 1000) : -1;
  i.soc = b.soc;
  i.soh = b.soh;
  i.volt = b.volt;
  i.amp = b.amp;
  i.ttg_s = b.ttg > 0 ? b.ttg : -1;
  i.ok = b.flags & 0x01;
  i.discharging = b.flags & 0x02;
  i.charging = b.flags & 0x04;
  i.low = b.flags & 0x08;
  i.charge_allowed = b.flags & 0x10;
  i.discharge_allowed = b.flags & 0x20;
  i.temp = b.temp;
  i.cycles = b.cycles;
  i.pin_set = !b.pin.empty();
  i.pin_need = b.pin_need || b.pw_need;
  i.capacity_ah = b.cap_ah;
  i.cells_mv = b.cell_mv;
  i.alarms = b.alarms;
  i.lim_cv = b.lim_cv;
  i.lim_cc = b.lim_cc;
  i.lim_dv = b.lim_dv;
  i.lim_dc = b.lim_dc;
  i.status = b.status;
  i.dev = bms_dev_of(b.model);
  for (int k = 0; k < BMS_TANKS; k++) {   // SuperSense: % = roh / 2475 (ohne Kalibrierung), °C aus 10-Bit-Wert
    i.tank_raw[k] = b.ss_raw[k];
    if (b.ss_raw[k] >= 0) i.tank_pct[k] = std::min(100, std::max(0, (int)lroundf(b.ss_raw[k] * 100.0f / SS_FULL_RAW)));
    if (b.ss_traw[k] >= 0) i.tank_temp[k] = b.ss_traw[k] * 5.0f / 1023.0f * 100.0f - 50.0f;
  }
  i.pv_v = b.ex.pv_v;
  i.pv_w = b.ex.pv_w;
  i.in_v = b.ex.in_v;
  i.in_a = b.ex.in_a;
  i.in_w = b.ex.in_w;
  i.load_a = b.ex.load_a;
  i.load_w = b.ex.load_w;
  i.ac_v = b.ex.ac_v;
  i.ac_a = b.ex.ac_a;
  i.ac_w = b.ex.ac_w;
  i.ac_hz = b.ex.ac_hz;
  i.grid_v = b.ex.grid_v;
  i.starter_v = b.ex.starter_v;
  i.yield_wh = b.ex.yield_wh;
  i.chg_state = b.ex.state;
  i.ps_ac_in_w = b.ex.ps_ac_in;
  i.ps_dc_in_w = b.ex.ps_dc_in;
  i.ps_ac_out_w = b.ex.ps_ac_out;
  i.ps_dc_out_w = b.ex.ps_dc_out;
  i.ps_in_w = isfinite(b.ex.ps_in) ? b.ex.ps_in
              : isfinite(b.ex.ps_ac_in) || isfinite(b.ex.ps_dc_in)
                  ? (isfinite(b.ex.ps_ac_in) ? b.ex.ps_ac_in : 0) + (isfinite(b.ex.ps_dc_in) ? b.ex.ps_dc_in : 0)
                  : NAN;
  i.ps_out_w = isfinite(b.ex.ps_out) ? b.ex.ps_out
               : isfinite(b.ex.ps_ac_out) || isfinite(b.ex.ps_dc_out)
                   ? (isfinite(b.ex.ps_ac_out) ? b.ex.ps_ac_out : 0) + (isfinite(b.ex.ps_dc_out) ? b.ex.ps_dc_out : 0)
                   : NAN;
  i.ac_on = b.want_ac >= 0 ? b.want_ac : b.ex.ac_on;   // gewuenschter Zustand sofort anzeigen
  i.dc_on = b.want_dc >= 0 ? b.want_dc : b.ex.dc_on;
  i.usb_on = b.want_usb >= 0 ? b.want_usb : b.ex.usb_on;
  i.can_usb = b.model == BMS_RENOGY_PS && b.has;
  i.can_ac = i.can_dc =
      (b.model == BMS_BLUETTI && b.rid) || ((b.model == BMS_ALLPOWERS || b.model == BMS_RENOGY_PS || b.model == BMS_BRIGHTEMS || is_anker(b.model) || is_ecoflow(b.model)) && b.has);
  i.remain_min = b.ex.remain;
  i.hum = b.hum;
  i.press = b.press;
  i.pm25 = b.pm25;
  for (int k = 0; k < 3; k++) i.acc[k] = b.acc[k];
  i.co2 = b.co2;
  if (b.model == BMS_SIMARINE) {
    if (b.has) i.tank_pct[0] = (int)lroundf(b.sm_permille / 10.0f);
    i.tank_raw[0] = b.has ? b.sm_permille : -1;
    i.tank_temp[0] = NAN;
    if (b.sm_meta && b.sm_cap != 0xFFFF) {
      i.tank_cap_l = b.sm_cap;
      if (b.has) i.tank_l = b.sm_permille * b.sm_cap / 1000.0f;
    }
    i.tank_kind = b.sm_meta && b.sm_kind <= 4 ? b.sm_kind : -1;
    i.sm_mode = b.sm_meta ? b.sm_mode : 0;
  }
  i.note = b.bt_note;
  if (b.model == BMS_AQUAMETER) {   // Tank 1 = Inhalt, Unterzeile "63,4 von 100 l"
    if (b.has && isfinite(b.aq_cur) && b.aq_max > 0) {
      i.tank_pct[0] = std::min(100, std::max(0, (int)lroundf(b.aq_cur / b.aq_max * 100)));
      i.tank_raw[0] = i.tank_pct[0];
      i.tank_l = b.aq_cur;
      char t[48];
      snprintf(t, sizeof(t), "%.1f %s %.0f l", b.aq_cur, tr("von"), b.aq_max);
      if (UI_DECIMAL_COMMA)
        for (char *q = t; *q; q++)
          if (*q == '.') *q = ',';
      i.note = t;
    }
    if (isfinite(b.aq_max)) i.tank_cap_l = b.aq_max;
    i.tank_kind = 1;   // Frischwasser
    i.aq_flow = b.aq_flow;
    i.aq_today = b.aq_today;
    i.aq_yest = b.aq_yest;
    i.aq_low = b.aq_low;
    i.aq_cal = b.aq_cal;
  }
  if (b.model == BMS_INDUS) {   // Schwarz-, Grau-, Frischwasser als Tank-Kanaele, Meldung als Hinweis
    i.in = b.in;
    i.tank_names = 1;
    for (int k = 0; k < 3; k++) i.tank_pct[k] = b.in.lvl[k];
    i.note = bms_indus_msg(b.in.err);
  }
  if (b.model == BMS_HEATER) {   // gewuenschte Werte sofort zeigen
    i.ht_on = b.want_pwr >= 0 ? b.want_pwr : b.ht_on;
    i.ht_step = b.ht_step;
    i.ht_mode = b.want_lvl > 0 ? 1 : b.want_tmp > 0 ? 2 : b.ht_mode;
    i.ht_level = b.want_lvl > 0 ? b.want_lvl : b.ht_level;
    i.ht_set = b.want_tmp > 0 ? b.want_tmp : b.ht_set;
    i.ht_err = b.ht_err;
    i.ht_co = b.ht_co;
    i.ht_case = b.ht_case;
  }
  if (b.model == BMS_FRIDGE && b.fr_blk.size() >= 18) {
    const std::string &d = b.fr_blk;
    bool fahr = (uint8_t)d[9] == 1;
    auto toC = [&](int8_t v) { return fahr ? (int)lroundf((v - 32) * 5 / 9.0f) : (int)v; };
    i.fr_on = b.want_pwr >= 0 ? b.want_pwr : ((uint8_t)d[1] ? 1 : 0);
    i.fr_eco = (uint8_t)d[2];
    i.fr_zones = fr_two(d) ? 2 : 1;
    i.fr_set[0] = b.fr_want_set[0] != -128 ? b.fr_want_set[0] : toC((int8_t)d[4]);
    i.fr_cur[0] = toC((int8_t)d[14]);
    if (i.fr_zones == 2) {
      i.fr_set[1] = b.fr_want_set[1] != -128 ? b.fr_want_set[1] : toC((int8_t)d[18]);
      i.fr_cur[1] = toC((int8_t)d[26]);
    }
    i.fr_min = toC((int8_t)d[6]);
    i.fr_max = toC((int8_t)d[5]);
  }
  if ((b.model == BMS_TRUMA_C44 || b.model == BMS_TRUMA_C69) && b.fr_blk.size() >= 16) {   // Truma Cooler: Status F2
    const std::string &d = b.fr_blk;
    bool c69 = b.model == BMS_TRUMA_C69;
    i.fr_on = b.want_pwr >= 0 ? b.want_pwr : (c69 ? ((uint8_t)d[4] & 0x01) : (uint8_t)d[4] == 0x01) ? 1 : 0;
    i.fr_zones = c69 ? 2 : 1;
    for (int z = 0; z < i.fr_zones; z++) {
      i.fr_cur[z] = (int8_t)d[6 + 2 * z];
      i.fr_set[z] = b.fr_want_set[z] != -128 ? b.fr_want_set[z] : (int8_t)d[7 + 2 * z];
    }
    i.fr_min = -22;
    i.fr_max = 10;
  }
  if (b.model == BMS_ENGEL && b.fr_blk.size() >= 25) {   // Engel: letzter Statusrahmen (25 Byte)
    const uint8_t *d = (const uint8_t *)b.fr_blk.data();
    i.fr_on = 1;   // Ein/Aus geht per Bluetooth nicht
    i.fr_zones = 1;
    i.fr_cur[0] = (int16_t)(d[4] << 8 | d[5]);
    i.fr_set[0] = b.fr_want_set[0] != -128 ? b.fr_want_set[0] : (int8_t)d[11];
    i.fr_min = -20;
    i.fr_max = 10;
  }
  if (b.model == BMS_ICECO && b.ic_ms) {   // Iceco: Zeilen aus iceco_line
    i.fr_on = b.want_pwr >= 0 ? b.want_pwr : b.ic_on;
    i.fr_eco = b.ic_eco;
    i.fr_zones = b.ic_zones ? b.ic_zones : 2;
    for (int z = 0; z < i.fr_zones; z++) {
      i.fr_cur[z] = b.ic_cur[z];
      i.fr_set[z] = b.fr_want_set[z] != -128 ? b.fr_want_set[z] : b.ic_set[z];
    }
    i.fr_min = -22;
    i.fr_max = 10;
  }
  if (b.model == BMS_CFX && b.cf_zones) {   // Dometic CFX
    i.fr_on = b.want_pwr >= 0 ? b.want_pwr : b.cf_on;
    i.fr_zones = b.cf_zones;
    for (int z = 0; z < b.cf_zones; z++) {
      i.fr_cur[z] = isnan(b.cf_cur[z]) ? -128 : (int)lroundf(b.cf_cur[z]);
      i.fr_set[z] = b.fr_want_set[z] != -128 ? b.fr_want_set[z] : isnan(b.cf_set[z]) ? -128 : (int)lroundf(b.cf_set[z]);
    }
    i.fr_min = isnan(b.cf_min[0]) ? -22 : (int)lroundf(b.cf_min[0]);
    i.fr_max = isnan(b.cf_max[0]) ? 10 : (int)lroundf(b.cf_max[0]);
  }
  if (b.adv_only()) {   // nur Werbepakete: "verbunden" = kuerzlich gehoert
    i.connected = b.last_ms && millis() - b.last_ms < 60000;
    i.status = !b.sm_err.empty() && (!b.has || !i.connected) ? b.sm_err
               : !b.has ? (b.model == BMS_SIMARINE ? "Warte auf Werte … (Broadcast in der Simarine-App an? App getrennt?)"
                           : b.model == BMS_LIONTRON ? "Warte auf Werte … (Liontron-App getrennt?)"
                           : b.model == BMS_CANBAT ? "Warte auf Werte … (CAN an, 500 kbit/s, Wechselrichter am Bus?)"
                           : b.model == BMS_RS485  ? "Warte auf Werte … (RS485-Anschluss im Modus „Akku (BMS)“?)"
                                                   : "Warte auf Werte …")
               : i.connected                ? "OK"
               : b.model == BMS_LIONTRON ? "Keine Werte – Akku in Reichweite? Liontron-App getrennt?"
               : b.model == BMS_CANBAT   ? "Keine Werte vom CAN-Bus"
               : b.model == BMS_RS485    ? "Keine Antwort über RS485 – Kabel, A/B vertauscht?"
                                            : "Keine Werte – Sensor in Reichweite?";
  }
  return i;
}

std::vector<BmsInfo> bms_list() {
  std::vector<BmsInfo> out;
  if (!s_mtx) return out;
  {
    Lock l;
    for (auto &b : s_bats)
      if (!b.remove) out.push_back(info_of(b));
  }
#if BMS_REMOTE
  // Geraete an Satelliten wie eigene; am Panel selbst eingerichtete haben Vorrang (gleiche MAC)
  size_t own = out.size();
  for (auto &r : panelsat_bms_list()) {
    bool dup = false;
    for (size_t i = 0; i < own && !dup; i++) dup = out[i].mac == r.mac;
    if (!dup) out.push_back(std::move(r));
  }
#endif
  return out;
}

bool bms_get(const std::string &key, BmsInfo &out) {
  if (!s_mtx) return false;
  {
    Lock l;
    for (auto &b : s_bats)
      if (!b.remove && BMS_KEY_PREFIX + b.mac == key) {
        out = info_of(b);
        return true;
      }
  }
#if BMS_REMOTE
  return panelsat_bms_get(key, out);
#else
  return false;
#endif
}

#if BMS_REMOTE
// Geraet am Panel selbst eingerichtet? Sonst gehen Befehle an den Satelliten, der es liefert.
static bool is_local(const std::string &mac) {
  Lock l;
  Bat *b = find_mac(lower(mac));
  return b && !b->remove;
}
#endif

void bms_discovery_start() {
  {
    Lock l;
    s_found.clear();
    s_seen.clear();
    s_disc_until = (millis() + DISCOVERY_MS) | 1;
    s_ver++;
    logf("Suche gestartet (60 s)");
  }
#if WITH_CAN && BMS_CANBAT_ON
  cb_discovery();   // ausserhalb der Sperre: can_set_config wartet auf den CAN-Task, der sie evtl. haelt
#endif
#if WITH_RS485 && BMS_RS485_ON
  rw_discovery();
#endif
#if WITH_NBUS && BMS_NBUS_ON
  nb_discovery();
#endif
}

bool bms_discovery_running() { return s_disc_until != 0; }

std::vector<BmsSeen> bms_seen() {
  Lock l;
  std::vector<BmsSeen> out = s_seen;
  std::sort(out.begin(), out.end(), [](const BmsSeen &a, const BmsSeen &b) { return a.rssi > b.rssi; });
  return out;
}

std::vector<BmsFound> bms_found() {
  Lock l;
  std::vector<BmsFound> out = s_found;
  for (auto &f : out) f.configured = find_mac(f.mac) != nullptr;
  return out;
}

void bms_note_foreign(const std::string &mac_in) {
  std::string mac = lower(mac_in);
  Lock l;
  Bat *b = find_mac(mac);
  if (b && !b->foreign && !b->adv_only()) mark_foreign(*b);
}

std::string bms_add(const std::string &mac_in, uint8_t addr_type, const std::string &name, BmsModel model,
                    int capacity_ah, int cells) {
  std::string mac = lower(mac_in);
  if (mac.size() != 17) return "Ungültige Adresse";
  if (name.rfind("SRG-1-WAVE", 0) == 0) return "Das ist ein Rotarex-DIMES-Gassensor – bitte unter Gas einrichten";
  Lock l;
  for (auto &x : s_seen)
    if (x.mac == mac && (x.name.rfind("SRG-1-WAVE", 0) == 0 || x.svc.find("2b67836a") != std::string::npos)) return "Das ist ein Rotarex-DIMES-Gassensor – bitte unter Gas einrichten";
  if (find_mac(mac)) return "Dieses Gerät ist schon eingerichtet";
  size_t n = 0;
  for (auto &b : s_bats) n += !b.remove;
  if (n >= BMS_MAX) return "Kein Platz mehr – es sind schon so viele Bluetooth-Geräte eingerichtet, wie möglich sind";
  Bat b;
  b.mac = mac;
  b.type = addr_type;
  b.model = model == BMS_UNKNOWN ? BMS_SUPERB : model;
  b.name = name.empty() ? std::string("Akku") : name.substr(0, 32);
  b.cap_ah = capacity_ah > 0 ? capacity_ah : 0;
  b.cells = cells > 0 && cells <= 32 ? cells : 4;
  b.model_text = bms_model_text(b.model);
  if (is_ecoflow(b.model)) {   // Seriennummer/Verschluesselungsart aus der Suche (Werbedaten)
    for (auto &f : s_found)
      if (f.mac == mac) {
        b.serial = f.serial;
        b.ef_enc = f.enc;
      }
    if (b.serial.size() < 8) return "EcoFlow bitte über „Power Stations suchen“ hinzufügen (Seriennummer nötig)";
  }
  if (b.model == BMS_SMARTBAT) {   // Schluessel haengt am Bluetooth-Namen -> Originalnamen merken (Umbenennen erlaubt)
    std::string orig = name;
    for (auto &f : s_found)
      if (f.mac == mac && !f.name.empty()) orig = f.name;
    for (auto &x : s_seen)
      if (x.mac == mac && !x.name.empty()) orig = x.name;
    b.serial = orig.substr(0, 32);
  }
  b.next_try = millis() + 2000;
  s_bats.push_back(b);
  save();
  s_disc_until = 0;   // Suche beenden, gleich verbinden
  s_ver++;
  logf("Eingerichtet: %s \"%s\"", mac.c_str(), b.name.c_str());
  return "";
}

// ---------------------------------------------------------------- EcoFlow-Benutzer-ID
bool bms_ef_uid_set() {
#if BMS_ECOFLOW_ON
  return !s_ef_uid.empty();
#else
  return false;
#endif
}
std::string bms_ef_uid_hint() {
#if BMS_ECOFLOW_ON
  return s_ef_uid.size() > 4 ? "…" + s_ef_uid.substr(s_ef_uid.size() - 4) : s_ef_uid;
#else
  return "";
#endif
}
void bms_ef_set_uid(const std::string &uid_in) {
#if BMS_ECOFLOW_ON
  std::string uid;
  for (char c : uid_in)
    if (c != ' ') uid += c;
  {
    Lock l;
    s_ef_uid = uid;
    for (auto &b : s_bats) b.ef.authed = false;   // neu anmelden
  }
  Preferences p;
  p.begin("bms", false);
  if (uid.empty()) p.remove("efuid");
  else p.putString("efuid", uid.c_str());
  p.end();
  s_ver++;
#else
  (void)uid_in;
#endif
}
std::string bms_ef_login_start(const std::string &email, const std::string &password) {
#if BMS_ECOFLOW_ON
  if (email.empty() || password.empty()) return "E-Mail und Passwort eingeben";
  if (s_ef_login_state == 1) return "Anmeldung läuft schon";
  auto *r = new EfLoginReq{email, password};
  s_ef_login_state = 1;
  s_ef_login_text = "Melde an …";
  if (xTaskCreatePinnedToCore(ef_login_task, "ef_login", 8192, r, 2, nullptr, 1) != pdPASS) {
    delete r;
    s_ef_login_state = 3;
    s_ef_login_text = "Zu wenig Speicher für die Anmeldung";
    return s_ef_login_text;
  }
  return "";
#else
  (void)email;
  (void)password;
  return "EcoFlow ist in dieser Firmware nicht eingebaut";
#endif
}
int bms_ef_login_state() {
#if BMS_ECOFLOW_ON
  return s_ef_login_state;
#else
  return 0;
#endif
}
std::string bms_ef_login_text() {
#if BMS_ECOFLOW_ON
  Lock l;
  return s_ef_login_text;
#else
  return "";
#endif
}

bool bms_set_output(const std::string &mac, bool ac, bool on) {
  if (!s_mtx) return false;
#if BMS_REMOTE
  if (!is_local(mac))
    return panelsat_dev_cmd(BMS_KEY_PREFIX + lower(mac), std::string("\"op\":\"out\",\"ac\":") + (ac ? "true" : "false") +
                                                             ",\"on\":" + (on ? "true" : "false"));
#endif
  Lock l;
  Bat *b = find_mac(lower(mac));
  if (!b || bms_dev_of(b->model) != BMS_DEV_PSTATION) return false;
  (ac ? b->want_ac : b->want_dc) = on ? 1 : 0;
  uint32_t now = millis();
  if (b->connected) b->next_poll = now;
  else b->next_try = now;   // gleich verbinden statt bis zur naechsten Abfrage zu warten
  s_ver++;
  logf("%s: %s-Ausgang %s angefordert", b->name.c_str(), ac ? "AC" : "DC", on ? "ein" : "aus");
  return true;
}

bool bms_set_usb(const std::string &mac, bool on) {
  if (!s_mtx) return false;
#if BMS_REMOTE
  if (!is_local(mac))
    return panelsat_dev_cmd(BMS_KEY_PREFIX + lower(mac), std::string("\"op\":\"out\",\"usb\":true,\"on\":") + (on ? "true" : "false"));
#endif
  Lock l;
  Bat *b = find_mac(lower(mac));
  if (!b || b->model != BMS_RENOGY_PS) return false;
  b->want_usb = on ? 1 : 0;
  uint32_t now = millis();
  if (b->connected) b->next_poll = now;
  else b->next_try = now;
  s_ver++;
  logf("%s: USB-Ausgang %s angefordert", b->name.c_str(), on ? "ein" : "aus");
  return true;
}

// Dieselheizung bzw. Kuehlbox bedienen: Wunsch merken, gleich verbinden (wie bms_set_output)
static bool want_now(Bat *b) {
  uint32_t now = millis();
  if (b->connected) b->next_poll = now;
  else b->next_try = now;
  s_ver++;
  return true;
}
bool bms_heater_cmd(const std::string &mac, int what, int value) {
  if (!s_mtx) return false;
#if BMS_REMOTE
  if (!is_local(mac))
    return panelsat_dev_cmd(BMS_KEY_PREFIX + lower(mac),
                            "\"op\":\"heater\",\"w\":" + std::to_string(what) + ",\"v\":" + std::to_string(value));
#endif
  Lock l;
  Bat *b = find_mac(lower(mac));
  if (!b || b->model != BMS_HEATER) return false;
  if (what == 0) b->want_pwr = value ? 1 : 0;
  else if (what == 1 && value >= 1 && value <= 10) b->want_lvl = value, b->want_tmp = -1;
  else if (what == 2 && value >= 8 && value <= 36) b->want_tmp = value, b->want_lvl = -1;
  else return false;
  logf("%s: %s %d angefordert", b->name.c_str(), what == 0 ? "Ein/Aus" : what == 1 ? "Stufe" : "Soll-°C", value);
  return want_now(b);
}
bool bms_water_cmd(const std::string &mac, const char *how, float v) {
  if (!s_mtx || !how) return false;
#if BMS_REMOTE
  if (!is_local(mac)) {
    char f[80];
    snprintf(f, sizeof(f), "\"op\":\"aqua\",\"how\":\"%s\",\"v\":%.1f", how, v);
    return panelsat_dev_cmd(BMS_KEY_PREFIX + lower(mac), f);
  }
#endif
  Lock l;
  Bat *b = find_mac(lower(mac));
  if (!b || b->model != BMS_AQUAMETER) return false;
  char c[32];
  std::string h = how;
  if (h == "fill") {
    snprintf(c, sizeof(c), "FULL");
    if (isfinite(b->aq_max)) b->aq_cur = b->aq_max;
  } else if (h == "add" && v > 0 && v <= 10000) {
    snprintf(c, sizeof(c), "ADJ %.1f", v);
    if (isfinite(b->aq_cur)) b->aq_cur += v;
  } else if (h == "setl" && v >= 0 && v <= 10000 && isfinite(b->aq_cur)) {   // Geraet kennt nur "um x aendern"
    snprintf(c, sizeof(c), "ADJ %.1f", v - b->aq_cur);
    b->aq_cur = v;
  } else if (h == "size" && v >= 1 && v <= 10000) {
    snprintf(c, sizeof(c), "SET_MAX %.1f", v);
    b->aq_max = v;
  } else if (h == "low" && v >= 0 && v <= 10000) {
    snprintf(c, sizeof(c), "SET_LOW %.1f", v);
    b->aq_low = v;
  } else {
    return false;
  }
  if (b->aq_cmds.size() >= 6) b->aq_cmds.erase(b->aq_cmds.begin());
  b->aq_cmds.push_back(c);
  logf("%s: %s angefordert", b->name.c_str(), c);
  return want_now(b);
}
bool bms_fridge_cmd(const std::string &mac, int what, int value) {
  if (!s_mtx) return false;
#if BMS_REMOTE
  if (!is_local(mac))
    return panelsat_dev_cmd(BMS_KEY_PREFIX + lower(mac),
                            "\"op\":\"fridge\",\"w\":" + std::to_string(what) + ",\"v\":" + std::to_string(value));
#endif
  Lock l;
  Bat *b = find_mac(lower(mac));
  if (!b || (b->model != BMS_FRIDGE && b->model != BMS_TRUMA_C44 && b->model != BMS_TRUMA_C69 && b->model != BMS_CFX &&
             b->model != BMS_ENGEL && b->model != BMS_ICECO))
    return false;
  if (b->model == BMS_ENGEL && what != 1) return false;   // Engel: nur das Soll (kein Ein/Aus per Bluetooth)
  if (what == 0) b->want_pwr = value ? 1 : 0;
  else if ((what == 1 || what == 2) && value >= -30 && value <= 30) b->fr_want_set[what - 1] = value;
  else return false;
  logf("%s: %s %d angefordert", b->name.c_str(), what == 0 ? "Ein/Aus" : "Soll-°C", value);
  return want_now(b);
}

void bms_remove(const std::string &mac) {
  Lock l;
  Bat *b = find_mac(lower(mac));
  if (!b) return;
  b->remove = true;   // aufraeumen im Scan-Task (Client)
  save();
  s_ver++;
}

void bms_set_pin(const std::string &mac, const std::string &pin) {
  std::string digits;   // Ziffern (Kopplungs-PIN) bzw. Buchstaben/Ziffern (Passwort JBD/CS-BATTERIES)
  for (char ch : pin)
    if (isalnum((unsigned char)ch)) digits += ch;
  Lock l;
  Bat *b = find_mac(lower(mac));
  if (!b) return;
  b->pin = digits.substr(0, b->model == BMS_SIMARINE || b->model == BMS_BTHOME ? 32 : 6);   // Schluessel 32 Hex
  b->bt_cnt = 0;
  b->sm_seen = false;   // neuer Schluessel: Wiederholungsschutz neu beginnen
  if (!b->pin.empty() && b->model != BMS_JBD) b->auth_fail = true;   // alte Kopplung (ohne PIN) vor dem naechsten Versuch loeschen
  b->cs_pw_bad = false;
  b->pw_need = false;
  b->next_try = millis();   // gleich neu versuchen
  save();
  s_ver++;
  logf("%s: PIN %s", b->name.c_str(), b->pin.empty() ? "geloescht" : "gespeichert");
}

void bms_rename(const std::string &mac, const std::string &name) {
  Lock l;
  Bat *b = find_mac(lower(mac));
  if (!b || name.empty()) return;
  b->name = name.substr(0, 32);
  save();
  s_ver++;
}

std::vector<std::string> bms_log() {
  Lock l;
  return std::vector<std::string>(s_log.begin(), s_log.end());
}

// ---------------------------------------------------------------- Texte (Panel-Einstellungen, Mini-Display)
static std::string fnum(float v, int dec, const char *unit) {
  if (!isfinite(v)) return "–";
  char t[32];
  snprintf(t, sizeof(t), "%.*f %s", dec, v, unit);
#if UI_DECIMAL_COMMA
  for (char *q = t; *q; q++)
    if (*q == '.') *q = ',';
#endif
  return t;
}
static std::string both(const std::string &a, const std::string &b) {
  if (a == "–") return b;
  if (b == "–") return a;
  return a + " · " + b;
}

std::string bms_value_text(const BmsInfo &b) {
  if (!b.has) return b.status.empty() ? std::string("–") : b.status;
  const char *dot = "  ·  ";
  switch (b.dev) {
    case BMS_DEV_SOLAR: return fnum(b.pv_w, 0, "W") + dot + fnum(b.volt, 1, "V") + dot + victron_state_text(b.chg_state);
    case BMS_DEV_DCDC: return fnum(b.amp, 1, "A") + dot + fnum(b.volt, 1, "V") + dot + victron_state_text(b.chg_state);
    case BMS_DEV_INVERTER: return fnum(b.ac_w, 0, "W") + dot + fnum(b.ac_v, 0, "V") + dot + fnum(b.volt, 1, "V");
    case BMS_DEV_PSTATION:
      return (b.soc >= 0 ? std::to_string(b.soc) + " %" : std::string("–")) + dot + tr("rein ") + fnum(b.ps_in_w, 0, "W") + dot +
             tr("raus ") + fnum(b.ps_out_w, 0, "W");
    case BMS_DEV_CLIMATE: {   // "21,5 °C  ·  45 %  ·  650 ppm" (BTHome ohne Temperatur: nur Zustand)
      if (!isfinite(b.temp) && !b.note.empty()) return b.note;
      std::string s = fnum(b.temp, 1, "°C");
      if (!b.note.empty()) s += dot + b.note;
      if (isfinite(b.hum)) s += dot + fnum(b.hum, 0, "%");
      if (b.co2 >= 0) s += dot + std::to_string(b.co2) + " ppm";
      return s;
    }
    case BMS_DEV_HEATER: {   // "an, Stufe 3  ·  21 °C" bzw. Fehler
      if (b.ht_err) return std::string(tr("Fehler E")) + std::to_string(b.ht_err);
      std::string s = b.ht_on == 1 ? tr("an") : b.ht_on == 0 ? tr("aus") : "–";
      if (b.ht_on == 1 && b.ht_mode == 1 && b.ht_level > 0) s += std::string(", ") + tr("Stufe ") + std::to_string(b.ht_level);
      if (b.ht_on == 1 && b.ht_mode == 2 && b.ht_set > 0) s += ", " + std::to_string(b.ht_set) + " °C";
      if (isfinite(b.temp)) s += dot + fnum(b.temp, 0, "°C");
      return s;
    }
    case BMS_DEV_FRIDGE: {   // "4 °C (Soll 3 °C)  ·  2 °C / -18 °C"
      if (b.fr_zones == 0) return "–";
      std::string s = b.fr_on == 0 ? std::string(tr("aus")) + dot : std::string();
      for (int z = 0; z < b.fr_zones; z++) {
        if (z) s += dot;
        s += std::to_string(b.fr_cur[z]) + " °C (" + tr("Soll ") + std::to_string(b.fr_set[z]) + " °C)";
      }
      return s;
    }
    case BMS_DEV_TANK: {   // "T1 63 %  ·  T2 12 %" bzw. iNDUS "Schwarz 40 %  ·  Grau 12 %"
      if (b.model == BMS_AQUAMETER)   // "63 %  ·  63,4 von 100 l"
        return b.tank_pct[0] >= 0 ? std::to_string(b.tank_pct[0]) + " %" + dot + b.note : std::string("–");
      std::string s;
      for (int k = 0; k < BMS_TANKS; k++)
        if (b.tank_pct[k] >= 0)
          s += (s.empty() ? "" : dot) + std::string(b.tank_names == 1 ? tr(vic_tank_name(1, k, true)) : vic_tank_name(0, k, true)) +
               " " + std::to_string(b.tank_pct[k]) + " %";
      if (!b.note.empty()) s += std::string(dot) + tr(b.note.c_str());
      return s.empty() ? std::string(tr("kein Tanksensor angeschlossen")) : s;
    }
    default: {
      std::string s = (b.soc >= 0 ? std::to_string(b.soc) + " %" : std::string("–")) + dot + fnum(b.volt, 2, "V");
      if (isfinite(b.volt) && isfinite(b.amp)) s += dot + fnum(b.volt * b.amp, 0, "W");
      return s;
    }
  }
}

// Zellen kurz: "3,312–3,327 V  ·  Δ 15 mV" ("" ohne Zellwerte)
std::string bms_cells_text(const BmsInfo &b) {
  uint16_t lo = 0xFFFF, hi = 0;
  for (uint16_t mv : b.cells_mv) {
    lo = std::min(lo, mv);
    hi = std::max(hi, mv);
  }
  if (b.cells_mv.empty()) return "";
  std::string s = fnum(lo / 1000.0f, 3, "");
  while (!s.empty() && s.back() == ' ') s.pop_back();
  return s + "–" + fnum(hi / 1000.0f, 3, "V") + "  ·  " + std::to_string(hi - lo) + " mV";
}

// Jede Zelle einzeln ("Zelle 1", "3,312 V (min)") – fuer Uebersichten mit Zeilen (CYD, rundes Panel)
std::vector<std::pair<std::string, std::string>> bms_cell_rows(const BmsInfo &b) {
  std::vector<std::pair<std::string, std::string>> r;
  if (b.cells_mv.size() < 2) return r;
  uint16_t lo = *std::min_element(b.cells_mv.begin(), b.cells_mv.end());
  uint16_t hi = *std::max_element(b.cells_mv.begin(), b.cells_mv.end());
  for (size_t i = 0; i < b.cells_mv.size(); i++) {
    uint16_t mv = b.cells_mv[i];
    std::string v = fnum(mv / 1000.0f, 3, "V");
    if (hi > lo && mv == hi) v += " (max)";
    else if (hi > lo && mv == lo) v += " (min)";
    r.emplace_back(std::string(tr("Zelle ")) + std::to_string(i + 1), v);
  }
  return r;
}

std::vector<std::pair<std::string, std::string>> bms_rows(const BmsInfo &b) {
  std::vector<std::pair<std::string, std::string>> r;
  bool h = b.has;
  auto add = [&](const char *k, const std::string &v) { r.emplace_back(k, h ? v : std::string("–")); };
  std::string soc = b.soc >= 0 ? std::to_string(b.soc) + " %" : "–";
  std::string pw = isfinite(b.volt) && isfinite(b.amp) ? fnum(b.volt * b.amp, 0, "W") : "–";
  std::string temp = fnum(b.temp, 0, "°C");
  std::string today = b.yield_wh >= 0 ? fnum((float)b.yield_wh, 0, "Wh") : "–";
  bool bat = b.dev == BMS_DEV_BATTERY || b.dev == BMS_DEV_SHUNT;
  if (b.dev == BMS_DEV_HEATER) {
    static const char *STEP[] = {"bereit", "Selbsttest", "Zündung", "läuft", "kühlt ab", "", "lüftet"};
    add("Zustand", b.ht_on == 1 ? "an" : b.ht_on == 0 ? "aus" : "–");
    if (b.ht_step >= 0 && b.ht_step <= 6 && *STEP[b.ht_step]) add("Betrieb", STEP[b.ht_step]);
    if (b.ht_mode == 1) add("Stufe", b.ht_level > 0 ? std::to_string(b.ht_level) : "–");
    if (b.ht_mode == 2) add("Solltemperatur", b.ht_set > 0 ? std::to_string(b.ht_set) + " °C" : "–");
    add("Innenraum", fnum(b.temp, 0, "°C"));
    add("Brennkammer", fnum(b.ht_case, 0, "°C"));
    add("Spannung", fnum(b.volt, 1, "V"));
    if (b.ht_co >= 0) add("CO", std::to_string(b.ht_co) + " ppm");
    // Autoterm: Fehlertext bzw. Phase aus der Meldung der Heizung (BmsInfo.note)
    add("Fehler", b.ht_err ? std::string("E") + std::to_string(b.ht_err) + (b.note.empty() ? "" : std::string(" – ") + tr(b.note.c_str()))
                           : std::string(tr("keiner")));
    if (!b.ht_err && !b.note.empty()) add("Phase", tr(b.note.c_str()));
    return r;
  }
  if (b.dev == BMS_DEV_FRIDGE) {
    add("Zustand", b.fr_on == 1 ? "an" : b.fr_on == 0 ? "aus" : "–");
    for (int z = 0; z < b.fr_zones; z++) {
      std::string t = b.fr_zones > 1 ? (z ? " rechts" : " links") : "";
      r.emplace_back("Innen" + t, h ? std::to_string(b.fr_cur[z]) + " °C" : "–");
      r.emplace_back("Soll" + t, h ? std::to_string(b.fr_set[z]) + " °C" : "–");
    }
    if (b.fr_eco >= 0) add("Betrieb", b.fr_eco ? "Eco" : "Max");
    add("Spannung", fnum(b.volt, 1, "V"));
    if (b.soc >= 0) add("Akku", std::to_string(b.soc) + " %");
    return r;
  }
  if (b.dev == BMS_DEV_CLIMATE) {   // Ruuvi/SwitchBot/BTHome: nur gemeldete Werte
    if (!b.note.empty()) add("Zustand", b.note);
    if (isfinite(b.temp) || b.note.empty()) add("Temperatur", fnum(b.temp, 1, "°C"));
    if (isfinite(b.hum)) add("Luftfeuchte", fnum(b.hum, 0, "%"));
    if (isfinite(b.press)) add("Luftdruck", fnum(b.press, 0, "hPa"));
    if (b.co2 >= 0) add("CO2", std::to_string(b.co2) + " ppm");
    if (isfinite(b.pm25)) add("Feinstaub PM2,5", fnum(b.pm25, 1, "µg/m³"));
    if (isfinite(b.volt)) add("Batterie", fnum(b.volt, 2, "V"));
    else if (b.soc >= 0) add("Batterie", std::to_string(b.soc) + " %");
    return r;
  }
  if (b.model == BMS_INDUS) {   // Thetford iNDUS: Tanks, Meldung, Kartuschen, Versorgung, Tage bis zum Entleeren
    const IndusVals &x = b.in;
    for (int k = 0; k < 3; k++) {
      if (x.lvl[k] < 0) continue;
      std::string v = std::to_string(x.lvl[k]) + " %";
      if (k < 2 && x.vol[k] > 0 && x.full[k] > 0) {   // wie die App: (Voll-Schwelle - Stand) * Volumen / Liter je Tag
        float days = (x.full[k] - x.lvl[k]) / 100.0f * x.vol[k] / (k == 0 ? 5.4f : 14.5f);
        if (days >= 0) v += "  ·  " + fnum(days, days < 10 ? 1 : 0, tr("Tage"));
      }
      add(vic_tank_name(1, k), v);
    }
    add("Meldung", b.note.empty() ? std::string(tr("keine")) : std::string(tr(b.note.c_str())));
    static const char *CART[3] = {"Kartusche Spülwasser", "Kartusche Grauwasser", "Kartusche Schwarzwasser"};
    if (x.crtu == 1)
      for (int k = 0; k < 3; k++)
        add(CART[k], x.cart[k] == -1 ? std::string(tr("nicht eingesetzt")) : x.cart[k] == -2 ? std::string("?") : std::to_string(x.cart[k]) + " %");
    if (isfinite(b.volt)) add("Versorgung", fnum(b.volt, 1, "V"));
    if (isfinite(b.temp)) add("Temperatur", fnum(b.temp, 1, "°C"));
    return r;
  }
  if (b.model == BMS_AQUAMETER) {   // Wasserzaehler: Inhalt, Durchfluss, Verbrauch, Reserve
    bool h = b.has;
    r.emplace_back("Füllstand", h && b.tank_pct[0] >= 0 ? std::to_string(b.tank_pct[0]) + " %" : std::string("–"));
    r.emplace_back("Inhalt", h && isfinite(b.tank_l) && isfinite(b.tank_cap_l) ? fnum(b.tank_l, 1, "l") + " / " + fnum(b.tank_cap_l, 0, "l") : std::string("–"));
    r.emplace_back("Durchfluss", h ? fnum(b.aq_flow, 2, "l/min") : std::string("–"));
    r.emplace_back("Verbrauch heute", h ? fnum(b.aq_today, 1, "l") : std::string("–"));
    if (isfinite(b.aq_yest)) r.emplace_back("Verbrauch gestern", fnum(b.aq_yest, 1, "l"));
    if (isfinite(b.aq_low) && b.aq_low > 0)
      r.emplace_back("Reserve", fnum(b.aq_low, 0, "l") + (isfinite(b.tank_l) && b.tank_l <= b.aq_low ? std::string("  ·  ") + tr("erreicht") : std::string()));
    if (b.aq_cal == 1) r.emplace_back("Kalibrierung", tr("läuft"));
    return r;
  }
  if (b.dev == BMS_DEV_TANK) {   // je Kanal Fuellstand (Rohwert) und Temperatur
    static const char *T[BMS_TANKS] = {"Tank 1", "Tank 2", "Tank 3", "Tank 4"};
    for (int k = 0; k < BMS_TANKS; k++)
      if (b.tank_pct[k] >= 0)
        r.emplace_back(T[k], std::to_string(b.tank_pct[k]) + " %" + (isfinite(b.tank_temp[k]) ? "  ·  " + fnum(b.tank_temp[k], 1, "°C") : std::string()));
    if (b.model == BMS_SIMARINE) {
      static const char *KIND[] = {"sonstige", "Frischwasser", "Grauwasser", "Schwarzwasser", "Kraftstoff"};
      if (isfinite(b.tank_cap_l)) r.emplace_back("Inhalt", h && isfinite(b.tank_l) ? fnum(b.tank_l, 1, "l") + " / " + fnum(b.tank_cap_l, 0, "l") : std::string("–"));
      if (b.tank_kind >= 0) r.emplace_back("Tankart", tr(KIND[b.tank_kind]));
      r.emplace_back("Funk", b.sm_mode == 4 ? tr("offen") : b.sm_mode >= 1 ? tr("verschluesselt") : std::string("–"));
      return r;
    }
    if (r.empty()) r.emplace_back("Tanks", h ? std::string(tr("kein Tanksensor angeschlossen")) : std::string("–"));
    return r;
  }
  switch (b.dev) {
    case BMS_DEV_SOLAR:
      add("Solar", both(fnum(b.pv_w, 0, "W"), fnum(b.pv_v, 1, "V")));
      add("Batterie", both(fnum(b.volt, 2, "V"), fnum(b.amp, 1, "A")));
      add("Ladephase", victron_state_text(b.chg_state));
      add("Heute", today);
      add("Last", both(fnum(b.load_w, 0, "W"), fnum(b.load_a, 1, "A")));
      add("Temperatur", temp);
      break;
    case BMS_DEV_DCDC:
      add("Ladestrom", fnum(b.amp, 1, "A"));
      add("Batterie", fnum(b.volt, 2, "V"));
      add("Eingang", both(fnum(b.in_v, 1, "V"), fnum(b.in_w, 0, "W")));
      add("Solar", both(fnum(b.pv_w, 0, "W"), fnum(b.pv_v, 1, "V")));
      add("Ladeleistung", fnum(b.load_w, 0, "W"));   // DC-DC: load_w = Ladeleistung
      add("Ladephase", victron_state_text(b.chg_state));
      add("Heute", today);
      add("Temperatur", temp);
      break;
    case BMS_DEV_INVERTER:
      add("Leistung", fnum(b.ac_w, 0, "W"));
      add("Ausgang", both(fnum(b.ac_v, 0, "V"), fnum(b.ac_hz, 1, "Hz")));
      add("Netz", fnum(b.grid_v, 0, "V"));
      add("Batterie", both(fnum(b.volt, 2, "V"), fnum(b.amp, 1, "A")));
      add("Solar", fnum(b.pv_w, 0, "W"));
      add("Ladezustand", soc);
      add("Temperatur", temp);
      break;
    case BMS_DEV_PSTATION: {
      auto sw = [](int8_t on) { return on < 0 ? std::string() : on ? std::string("ein") : std::string("aus"); };
      add("Ladezustand", soc);
      add("Eingang", fnum(b.ps_in_w, 0, "W"));
      add("Ausgang", fnum(b.ps_out_w, 0, "W"));
      add("AC-Ausgang", both(fnum(b.ps_ac_out_w, 0, "W"), b.ac_on < 0 ? std::string("–") : sw(b.ac_on)));
      add("DC-Ausgang", both(fnum(b.ps_dc_out_w, 0, "W"), b.dc_on < 0 ? std::string("–") : sw(b.dc_on)));
      if (b.usb_on >= 0) add("USB-Ausgang", sw(b.usb_on));
      add("AC-Eingang", fnum(b.ps_ac_in_w, 0, "W"));
      add("DC-Eingang", fnum(b.ps_dc_in_w, 0, "W"));
      if (b.remain_min > 0) {
        char t[24];
        snprintf(t, sizeof(t), "%d h %02d min", b.remain_min / 60, b.remain_min % 60);
        add("Restzeit", t);
      }
      break;
    }
    case BMS_DEV_SHUNT:
      add("Ladezustand", soc);
      add("Spannung", fnum(b.volt, 2, "V"));
      add("Strom", fnum(b.amp, 2, "A"));
      add("Leistung", pw);
      add("Starter", fnum(b.starter_v, 2, "V"));
      add("Temperatur", temp);
      break;
    default: {   // Akku: Super B ohne Temperatur/Zyklen, die anderen ohne Gesundheit (SoH)
      bool sb = b.model == BMS_SUPERB;
      add("Ladezustand", soc);
      add("Spannung", fnum(b.volt, 2, "V"));
      add("Strom", fnum(b.amp, 2, "A"));
      add("Leistung", pw);
      if (!sb) add("Temperatur", temp);
      std::string rest = "–";
      if (b.ttg_s > 0) {
        char t[24];
        snprintf(t, sizeof(t), "%ld h %02ld min", (long)(b.ttg_s / 3600), (long)(b.ttg_s % 3600 / 60));
        rest = t;
      } else if (isfinite(b.amp) && b.amp > 0.2f) {
        rest = "lädt";
      }
      add("Restzeit", rest);
      if (!sb || b.cycles >= 0) add("Zyklen", b.cycles >= 0 ? std::to_string(b.cycles) : "–");
      if (sb) add("Gesundheit", b.soh >= 0 ? std::to_string(b.soh) + " %" : "–");
      else if (b.soh >= 0) add("Gesundheit", std::to_string(b.soh) + " %");
      if (b.capacity_ah > 0)   // "63 / 100 Ah" (Rest aus dem Ladezustand)
        add("Kapazität", (b.soc >= 0 ? std::to_string((int)lroundf(b.capacity_ah * b.soc / 100.0f)) + " / " : std::string()) +
                             std::to_string(b.capacity_ah) + " Ah");
      std::string zs = bms_cells_text(b);
      if (!zs.empty()) add("Zellen", zs);
      if (isfinite(b.lim_cv) || isfinite(b.lim_cc)) add("Ladegrenze", both(fnum(b.lim_cv, 1, "V"), fnum(b.lim_cc, 0, "A")));
      if (isfinite(b.lim_dv) || isfinite(b.lim_dc)) add("Entladegrenze", both(fnum(b.lim_dv, 1, "V"), fnum(b.lim_dc, 0, "A")));
      if (b.alarms) {
        char t[24];
        snprintf(t, sizeof(t), "0x%lX", (unsigned long)b.alarms);
        add("Alarmcode", t);
      }
    }
  }
  std::string z;
  if (!b.connected) {
    z = b.status.empty() ? std::string("getrennt") : b.status;
  } else if (!h) {
    z = "–";
  } else if (bat) {
    z = !b.ok ? "Alarm" : b.charging ? "lädt" : b.discharging ? "entlädt" : "Ruhe";
    if (b.low) z += ", niedrig";
    if (!b.charge_allowed) z += ", Laden aus";
    if (!b.discharge_allowed) z += ", Entladen aus";
  } else {
    z = b.ok ? "in Ordnung" : "Fehler";
  }
  r.emplace_back("Zustand", z);
  return r;
}
#endif

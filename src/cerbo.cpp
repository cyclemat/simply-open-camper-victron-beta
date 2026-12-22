#include "cerbo.h"
#include "sat_proto.h"   // SatPoint (Ein-/Ausgaenge des GX)

#if WITH_CERBO
#include <Arduino.h>
#include <algorithm>
#include <map>
#include <math.h>
#include <string.h>
#include <Preferences.h>
#include "mqtt_client.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "net.h"
#include "i18n/i18n.h"
#if defined(BOARD_P4) && BOARD_P4
#include "app_config.h"   // APP_EXTMEM_MIN
#endif

// ---------------------------------------------------------------- Venus OS MQTT
// Werte:     N/<Portal-ID>/<Dienst>/<Instanz>/<Pfad>   Inhalt {"value": <Zahl|Text|null>}
// Keepalive: R/<Portal-ID>/keepalive – ohne ihn sendet der GX nach 60 s nichts mehr.
//            Leerer Inhalt = alle Werte einmal neu senden; danach mit "suppress-republish" nur Aenderungen.
// Die Portal-ID verraet der GX auch ohne Keepalive ueber N/<Portal-ID>/system/0/Serial.
static const uint32_t KEEPALIVE_MS = 30000;
static const char *KA_SUPPRESS = "{\"keepalive-options\":[\"suppress-republish\"]}";

// Abonniert wird nur, was die fuenf Kacheln brauchen (P = Portal-ID oder +)
static const char *SUBS[] = {
    "system/0/Serial",
    "system/0/Dc/#",                    // Battery/*, Pv/*, System/Power, Charger/Power
    "system/0/Ac/ActiveIn/Source",
    "system/0/Ac/Grid/+/Power",         // je Phase – Summe wie in VRM / Home Assistant
    "system/0/Ac/Genset/+/Power",
    "vebus/+/Ac/ActiveIn/#",            // L1/V, L1/I, P, CurrentLimit, Connected
    "vebus/+/State",
    "vebus/+/Mode",
    "vebus/+/ModeIsAdjustable",
    "vebus/+/Dc/0/#",
    "charger/+/State",
    "charger/+/Dc/0/#",
    "charger/+/Ac/In/L1/I",
    "charger/+/Ac/In/CurrentLimit",     // Eingangsstrom-Begrenzung (Phoenix Smart u. a.)
    "charger/+/Mode",                   // 1 ein, 4 aus
    "solarcharger/+/State",
    "solarcharger/+/History/Daily/0/Yield",
    "solarcharger/+/Yield/Power",       // PV-Leistung je Regler
    "solarcharger/+/Dc/0/#",            // Spannung/Strom je Regler
    "solarcharger/+/CustomName",
    "solarcharger/+/ProductName",
    "vebus/+/Ac/Out/#",                 // MultiPlus/Quattro: Wechselrichter-Ausgang
    "inverter/+/Ac/Out/#",              // Phoenix-Wechselrichter (VE.Direct)
    "inverter/+/State",
    "inverter/+/Mode",                  // 2 ein, 4 aus, 5 ECO (schaltbar ueber den GX)
    "inverter/+/Dc/0/Voltage",
    "inverter/+/CustomName",
    "inverter/+/ProductName",
    "multi/+/Ac/Out/#",                 // Multi RS / Inverter RS
    "multi/+/State",
    "multi/+/Dc/0/Voltage",
    "multi/+/CustomName",
    "multi/+/ProductName",
    // Ein-/Ausgaenge des GX, nur wenn dort eingerichtet (erscheinen als Satellit "GX", cerbo_points)
    "system/0/Relay/+/State",
    "settings/0/Settings/Relay/#",      // Function (2 = manuell -> schaltbar), CustomName
    "tank/+/Level",
    "tank/+/Remaining",
    "tank/+/Capacity",
    "tank/+/FluidType",
    "tank/+/CustomName",
    "tank/+/ProductName",
    "temperature/+/Temperature",
    "temperature/+/Humidity",
    "temperature/+/TemperatureType",
    "temperature/+/CustomName",
    "temperature/+/ProductName",
    "digitalinput/+/State",
    "digitalinput/+/Type",
    "digitalinput/+/CustomName",
    "digitalinput/+/ProductName",
    // DC-DC-Lader (Orion XS, Orion Smart am GX) und Lichtmaschinenregler: je Geraet eine Kachel "cerbo:dcdc<n>"
    "dcdc/+/State",
    "dcdc/+/Mode",
    "dcdc/+/Dc/#",
    "dcdc/+/CustomName",
    "dcdc/+/ProductName",
    "alternator/+/State",
    "alternator/+/Dc/#",
    "alternator/+/CustomName",
    "alternator/+/ProductName",
    // DC-Generatoren als Ladequelle (Victron-Uebersicht "DC-Lader"): Brennstoffzelle (EFOY), DC-Generator, DC-Quelle
    "fuelcell/+/State",
    "fuelcell/+/Dc/0/#",
    "fuelcell/+/CustomName",
    "fuelcell/+/ProductName",
    "dcgenset/+/State",
    "dcgenset/+/Dc/0/#",
    "dcgenset/+/CustomName",
    "dcgenset/+/ProductName",
    "dcsource/+/Dc/0/#",
    "dcsource/+/CustomName",
    "dcsource/+/ProductName",
    // Meldungen des GX (Alarme, Warnungen, Infos) fuer die Victron-Uebersicht (ui/ui_gxov.cpp, Unterseite Meldungen)
    "platform/0/Notifications/+/#",
};

enum { T_SOLAR, T_GRID, T_CHARGER, T_BATTERY, T_DC, T_INVERTER, T_COUNT };
static const char *TILE_ID[T_COUNT] = {"solar", "grid", "charger", "battery", "dc", "inverter"};
static const char *MPPT_PREFIX = "mppt";   // je Solarregler: "cerbo:mppt<Instanz>"
static const char *DCDC_PREFIX = "dcdc";   // je DC-DC-Lader: "cerbo:dcdc<Instanz>", Lichtmaschinenregler: Instanz + 1000,
                                           // Brennstoffzelle + 2000, DC-Generator + 3000, DC-Quelle + 4000
static const int ALT_OFFSET = 1000;
static const char *const DC_SVC[] = {"dcdc", "alternator", "fuelcell", "dcgenset", "dcsource"};
static const char *const DC_NAME[] = {"DC-DC-Lader", "Lichtmaschinenregler", "Brennstoffzelle", "DC-Generator",
                                      "DC-Quelle"};
static int dc_svc(const std::string &svc) {   // Index in DC_SVC, -1 = kein DC-Lader-Dienst
  for (int i = 0; i < 5; i++)
    if (svc == DC_SVC[i]) return i;
  return -1;
}

struct Dcdc {
  float in_v = NAN, in_i = NAN, in_p = NAN, out_v = NAN, out_i = NAN, out_p = NAN;
  int state = -1;
  int mode = -1;      // Schalter (Orion XS am GX): 1 an, 4 aus; -1 = meldet keinen
  bool alt = false;   // Lichtmaschinenregler (Dienst alternator)
  std::string custom, product;
};

struct Mppt {
  float pv_w = NAN, v = NAN, i = NAN, yield = NAN;
  int state = -1;
  std::string custom, product;
};

// Ein-/Ausgaenge des GX
struct GxRelay {
  int state = -1, func = -1;   // Function: 0 Alarm, 1 Generator, 2 manuell, 3 Tankpumpe, 4 Temperatur
  std::string name;
};
// own: Dienst unseres eigenen GX-Treibers (ProductName GX_OWN_PRODUCT) = Werte dieses Panels -> nie anzeigen/weitergeben
struct GxTank {
  float level = NAN, remaining = NAN, capacity = NAN;   // %, m3, m3
  int fluid = -1;
  std::string custom, product;
  bool own = false;
};
struct GxTemp {
  float t = NAN, hum = NAN;
  int type = -1;
  std::string custom, product;
  bool own = false;
};
struct GxInput {
  int state = -1, type = -1;   // Type 0 aus, 1 Impulszaehler, 2 Tuer, 3 Bilgepumpe, ...
  std::string custom, product;
};

// Meldung des GX (com.victronenergy.platform /Notifications/<n>/…)
struct GxNote {
  int type = -1, active = -1, acked = -1;   // Type: 0 Warnung, 1 Alarm, 2 Info
  uint32_t time = 0;                        // DateTime (Unix-Sekunden)
  std::string desc, device, value;
};

struct Data {
  std::map<int, GxNote> note;
  std::map<int, GxRelay> relay;
  std::map<int, GxTank> tank;
  std::map<int, GxTemp> temp;
  std::map<int, GxInput> din;
  std::map<int, Dcdc> dcdc;
  float pv_w = NAN, pv_i = NAN;
  float soc = NAN, bat_v = NAN, bat_i = NAN, bat_w = NAN, ttg_s = NAN, consumed = NAN;
  float dcsys_w = NAN, dc_charger_w = NAN;
  int ac_source = -1;
  float grid_w = NAN, genset_w = NAN;   // Summe aller Phasen
  float grid_ph[3] = {NAN, NAN, NAN}, genset_ph[3] = {NAN, NAN, NAN};
  bool vebus = false;
  float vb_in_p = NAN, vb_in_v = NAN, vb_in_i = NAN, vb_limit = NAN;
  int vb_connected = -1, vb_state = -1, vb_mode = -1;
  int vb_inst = -1, vb_limit_adj = -1, vb_mode_adj = -1;   // Instanz fuer W/..., -1 = unbekannt
  float vb_dc_w = NAN, vb_dc_i = NAN, vb_dc_v = NAN;
  bool charger = false;
  int chg_state = -1;
  float chg_i = NAN, chg_v = NAN, chg_ac_i = NAN, chg_limit = NAN;
  int chg_inst = -1, chg_mode = -1;
  int sol_state = -1;
  std::map<int, float> yield;   // Ertrag heute je Solarregler
  std::map<int, Mppt> mppt;     // einzelne Solarregler
  // Wechselrichter: eigenstaendig (Dienst inverter/multi) oder Ausgang eines MultiPlus/Quattro (vebus)
  bool inv = false;
  int inv_state = -1;
  int inv_inst = -1, inv_mode = -1;   // Phoenix am VE.Direct (Dienst "inverter"): Instanz und Modus 2/4/5
  float inv_p = NAN, inv_v = NAN, inv_i = NAN, inv_dc_v = NAN;
  std::string inv_custom, inv_product;
  float vb_out_p = NAN, vb_out_v = NAN, vb_out_i = NAN;
  bool seen[T_COUNT] = {false};
};

static SemaphoreHandle_t s_mtx = nullptr;
namespace {   // dateilokal: gleichnamige Typen anderer Dateien duerfen sich nicht vermischen
struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mtx); }
};
}  // namespace

static CerboConfig s_cfg;
static Data s_d;
static std::string s_portal;          // erkannte oder eingestellte Portal-ID
static std::string s_status = "Nicht eingerichtet";
static volatile uint32_t s_ver = 1;
static volatile bool s_connected = false;
static volatile bool s_restart = true;     // Client (neu) aufbauen
static volatile bool s_full = false;       // naechster Keepalive ohne "suppress": alle Werte anfordern
static uint32_t s_disc_ms = 0, s_ka_ms = 0;
static esp_mqtt_client_handle_t s_client = nullptr;
static std::string s_c_host, s_c_id, s_c_user, s_c_pass;   // muessen leben, solange der Client laeuft
// Schreibauftraege (W/<portal>/<pfad>, Inhalt) - sendet nur der Cerbo-Task, dem der Client gehoert
static std::vector<std::pair<std::string, std::string>> s_wq;
// Beobachtete Einzelpfade (GX-Einstellungsseite der Victron-Uebersicht): nur solange die Seite offen ist. Abonnieren,
// Abmelden und Wert anfordern (R/…) erledigt der Cerbo-Task.
struct GxVal {
  bool has = false, is_str = false;
  float num = NAN;
  std::string str;
};
static std::map<std::string, GxVal> s_watch;
static std::vector<std::string> s_w_sub, s_w_unsub;
static volatile bool s_w_resub = false;   // nach (Wieder-)Verbinden alle beobachteten Pfade neu abonnieren

#if WITH_GXOUT
// Panel-Werte an den GX (gx_out.cpp): fertige Nachrichten, die der Cerbo-Task sendet (unter s_mtx)
struct OutMsg {
  char *buf = nullptr;   // Topic, '\0', Inhalt, '\0' – im PSRAM
  size_t tlen = 0, dlen = 0;
};
static const int OUT_SLOTS = 8;                 // 0 Katalog, 1 Lebenszeichen, 2..7 Werte (in Reihenfolge)
static OutMsg s_out[OUT_SLOTS];
static volatile bool s_out_fresh = false;      // nach dem Verbinden: gx_out schickt Katalog und alle Werte neu
static volatile bool s_out_drop = false;       // GX gewechselt/ausgetragen: beim alten GX abmelden
static bool s_out_reg = false;                 // nur Cerbo-Task: zuletzt gesendeter Katalog war nicht leer
static char s_out_cat_topic[64] = "";          // nur Cerbo-Task: Topic dieses Katalogs
static void out_free(OutMsg &m) {
  if (m.buf) heap_caps_free(m.buf);
  m = OutMsg();
}
// Befehle vom GX (soc/<host>/set, gx_out.cpp): der MQTT-Task legt sie nur ab, ausgefuehrt werden sie in loop().
// Warteschlange im PSRAM, nur solange gx_out zuhoert (Bedienung vom GX erlaubt); voll = aelteste verwerfen.
static const int IN_SLOTS = 8;
static const size_t IN_MAX = 256;              // laengere Befehle werden verworfen
struct InMsg {
  uint32_t ms;
  uint16_t len;
  char d[IN_MAX];
};
static InMsg *s_inq = nullptr;                 // unter s_mtx
static uint8_t s_inq_head = 0;                 // unter s_mtx
static volatile uint8_t s_inq_n = 0;           // unter s_mtx geschrieben; ohne Sperre nur als schneller Vorab-Test
static char s_in_want[48] = "";                // unter s_mtx: von gx_out gewuenschtes Topic ("" = nicht zuhoeren)
static char s_in_subbed[48] = "";              // nur Cerbo-Task: abonniertes Topic
static volatile bool s_in_resub = false;       // nach (Wieder-)Verbinden neu abonnieren
static volatile uint32_t s_in_drop = 0;        // verworfen: retained, zu lang, gestueckelt, Warteschlange voll
static void in_clear() {   // unter s_mtx
  s_inq_head = 0;
  s_inq_n = 0;
}
#endif

static void set_status(const std::string &s) {
  Lock l;
  if (s_status != s) {
    s_status = s;
    s_ver++;
  }
}

// ---------------------------------------------------------------- Konfiguration
static void load_config() {
  Preferences p;
  p.begin("cerbo", true);
  s_cfg.host = p.getString("host", "").c_str();
  s_cfg.port = p.getUShort("port", 1883);
  s_cfg.portal = p.getString("portal", "").c_str();
  s_cfg.user = p.getString("user", "").c_str();
  s_cfg.pass = p.getString("pass", "").c_str();
  p.end();
}

static void save_config() {
  Preferences p;
  p.begin("cerbo", false);
  p.putString("host", s_cfg.host.c_str());
  p.putUShort("port", s_cfg.port);
  p.putString("portal", s_cfg.portal.c_str());
  p.putString("user", s_cfg.user.c_str());
  p.putString("pass", s_cfg.pass.c_str());
  p.end();
}

CerboConfig cerbo_config() {
  Lock l;
  return s_cfg;
}

static void ensure_task();

void cerbo_set_config(const CerboConfig &c) {
  {
    Lock l;
#if WITH_GXOUT
    if (c.host != s_cfg.host || (c.port ? c.port : 1883) != s_cfg.port) {
      s_out_drop = true;
      for (auto &m : s_out) out_free(m);   // gehoerten zum alten GX
      in_clear();                          // Befehle des alten GX nie ausfuehren
    }
#endif
    s_cfg = c;
    if (!s_cfg.port) s_cfg.port = 1883;
    s_d = Data();
    s_portal.clear();
    s_ver++;
  }
  save_config();
  s_restart = true;
  ensure_task();
}

bool cerbo_configured() {
  Lock l;
  return !s_cfg.host.empty();
}
bool cerbo_connected() { return s_connected; }
uint32_t cerbo_version() { return s_ver; }

std::string cerbo_status() {
  Lock l;
  return s_status;
}
std::string cerbo_portal_id() {
  Lock l;
  return s_portal;
}

// ---------------------------------------------------------------- Empfang
// {"value": 12.5} -> 12.5, {"value": null} -> NAN. Text landet in *str (falls angegeben).
static float parse_value(const char *p, size_t len, std::string *str = nullptr) {
  std::string s(p, len);
  size_t k = s.find("\"value\"");
  if (k == std::string::npos) return NAN;
  k = s.find(':', k);
  if (k == std::string::npos) return NAN;
  k++;
  while (k < s.size() && (s[k] == ' ' || s[k] == '\t')) k++;
  if (k >= s.size() || s[k] == 'n' || s[k] == '[' || s[k] == '{') return NAN;
  if (s[k] == '"') {
    size_t e = s.find('"', k + 1);
    if (str && e != std::string::npos) *str = s.substr(k + 1, e - k - 1);
    return NAN;
  }
  if (s[k] == 't') return 1;
  if (s[k] == 'f') return 0;
  char *end = nullptr;
  float v = strtof(s.c_str() + k, &end);
  return end == s.c_str() + k ? NAN : v;
}

static int to_int(float v) { return isnan(v) ? -1 : (int)lroundf(v); }

static void subscribe_all() {
  std::string portal;
  {
    Lock l;
    portal = s_cfg.portal.empty() ? "+" : s_cfg.portal;
  }
  for (const char *t : SUBS) esp_mqtt_client_subscribe(s_client, ("N/" + portal + "/" + t).c_str(), 0);
}

#if WITH_GXOUT
// Befehl vom GX ablegen (MQTT-Task): nur das gewuenschte Topic, nur wenn gx_out zuhoert. Nichts ausfuehren.
static void in_put(const char *topic, int tlen, const char *data, int dlen) {
  Lock l;
  if (!s_inq || !s_in_want[0] || tlen <= 0 || (size_t)tlen != strlen(s_in_want) || memcmp(topic, s_in_want, tlen) != 0) return;
  if (dlen <= 0 || (size_t)dlen >= IN_MAX) {
    s_in_drop = s_in_drop + 1;
    return;
  }
  if (s_inq_n >= IN_SLOTS) {   // voll: aelteste verwerfen
    s_inq_head = (uint8_t)((s_inq_head + 1) % IN_SLOTS);
    s_inq_n = s_inq_n - 1;
    s_in_drop = s_in_drop + 1;
  }
  InMsg &m = s_inq[(s_inq_head + s_inq_n) % IN_SLOTS];
  m.ms = millis();
  m.len = (uint16_t)dlen;
  memcpy(m.d, data, dlen);
  m.d[dlen] = 0;
  s_inq_n = s_inq_n + 1;
}
#endif

static void handle(const std::string &topic, const char *payload, size_t len) {
  // N/<portal>/<dienst>/<instanz>/<pfad>
  if (topic.size() < 3 || topic.compare(0, 2, "N/") != 0) return;
  size_t a = topic.find('/', 2);
  if (a == std::string::npos) return;
  std::string portal = topic.substr(2, a - 2);
  size_t b = topic.find('/', a + 1);
  if (b == std::string::npos) return;
  std::string svc = topic.substr(a + 1, b - a - 1);
  size_t c = topic.find('/', b + 1);
  if (c == std::string::npos) return;
  int inst = atoi(topic.c_str() + b + 1);
  std::string path = topic.substr(c + 1);
  std::string str;
  float v = parse_value(payload, len, &str);

  Lock l;
  if (!s_cfg.portal.empty() && portal != s_cfg.portal) return;   // anderer GX am selben Broker
  if (s_portal.empty()) {
    s_portal = portal;
    s_full = true;        // jetzt bekannt: sofort Keepalive senden
    s_ka_ms = 0;
    log_i("Cerbo GX: Portal-ID %s", portal.c_str());
  }
  Data &d = s_d;
  if (!s_watch.empty()) {   // beobachteter Einzelpfad (Einstellungsseite)
    auto w = s_watch.find(topic.substr(a + 1));
    if (w != s_watch.end()) {
      GxVal &x = w->second;
      std::string s(payload, len);
      size_t k = s.find("\"value\"");
      k = k == std::string::npos ? k : s.find(':', k);
      if (k != std::string::npos) {
        k++;
        while (k < s.size() && (s[k] == ' ' || s[k] == '\t')) k++;
      }
      x = GxVal();
      if (k != std::string::npos && k < s.size() && s[k] != 'n' && s[k] != '[' && s[k] != '{') {
        x.has = true;
        if (s[k] == '"') {
          x.is_str = true;
          x.str = str;
        } else {
          x.num = v;
          x.has = !isnan(v);
        }
      }
      s_ver++;
    }
  }
  if (svc == "system") {
    if (path == "Serial") return;
    else if (path == "Dc/Pv/Power") { d.pv_w = v; d.seen[T_SOLAR] = true; }
    else if (path == "Dc/Pv/Current") d.pv_i = v;
    else if (path == "Dc/Battery/Soc") { d.soc = v; d.seen[T_BATTERY] = true; }
    else if (path == "Dc/Battery/Voltage") { d.bat_v = v; d.seen[T_BATTERY] = true; }
    else if (path == "Dc/Battery/Current") d.bat_i = v;
    else if (path == "Dc/Battery/Power") d.bat_w = v;
    else if (path == "Dc/Battery/TimeToGo") d.ttg_s = v;
    else if (path == "Dc/Battery/ConsumedAmphours") d.consumed = v;
    else if (path == "Dc/System/Power") { d.dcsys_w = v; d.seen[T_DC] = true; }
    else if (path == "Dc/Charger/Power") d.dc_charger_w = v;
    else if (path == "Ac/ActiveIn/Source") d.ac_source = to_int(v);
    else if (path.rfind("Ac/Grid/L", 0) == 0 || path.rfind("Ac/Genset/L", 0) == 0) {
      // Ac/Grid/L1/Power … L3: je Phase merken, Summe bilden (wie VRM)
      bool grid = path[3] == 'G' && path[4] == 'r';
      size_t lp = path.find("/L");
      int ph = lp == std::string::npos ? 0 : path[lp + 2] - '1';
      if (ph < 0 || ph > 2 || path.compare(path.size() - 6, 6, "/Power") != 0) return;
      float *arr = grid ? d.grid_ph : d.genset_ph;
      arr[ph] = v;
      float sum = NAN;
      for (int i = 0; i < 3; i++)
        if (!isnan(arr[i])) sum = isnan(sum) ? arr[i] : sum + arr[i];
      (grid ? d.grid_w : d.genset_w) = sum;
      if (!isnan(sum)) d.seen[T_GRID] = true;
    }
    else if (path.rfind("Relay/", 0) == 0 && path.size() > 12 && path.compare(path.size() - 6, 6, "/State") == 0)
      d.relay[atoi(path.c_str() + 6)].state = to_int(v);
    else return;
  } else if (svc == "settings") {
    // Settings/Relay/Function (Relais 1), Settings/Relay/<n>/Function, Settings/Relay/<n>/CustomName
    if (path.rfind("Settings/Relay/", 0) != 0) return;
    const char *r = path.c_str() + 15;
    int n = 0;
    if (*r >= '0' && *r <= '9') {
      n = atoi(r);
      const char *sl = strchr(r, '/');
      if (!sl) return;
      r = sl + 1;
    }
    if (!strcmp(r, "Function")) d.relay[n].func = to_int(v);
    else if (!strcmp(r, "CustomName")) d.relay[n].name = str;
    else return;
  } else if (svc == "platform") {
    // Notifications/<n>/<Feld>; Zaehler (NumberOf…) und AcknowledgeAll braucht das Panel nicht
    if (path.rfind("Notifications/", 0) != 0) return;
    const char *r = path.c_str() + 14;
    if (*r < '0' || *r > '9') return;
    int n = atoi(r);
    const char *sl = strchr(r, '/');
    if (!sl || n < 0 || n > 63) return;
    const char *f = sl + 1;
    GxNote &x = d.note[n];
    if (!strcmp(f, "Type")) x.type = isnan(v) ? -1 : to_int(v);
    else if (!strcmp(f, "Active")) x.active = isnan(v) ? -1 : to_int(v);
    else if (!strcmp(f, "Acknowledged")) x.acked = isnan(v) ? -1 : to_int(v);
    else if (!strcmp(f, "DateTime")) {
      // Sekunden passen nicht genau in float: Zahl direkt aus dem Inhalt lesen ({"value": 1795874121})
      const char *p = (const char *)memchr(payload, ':', len);
      x.time = p ? (uint32_t)strtoul(p + 1, nullptr, 10) : 0;
    } else if (!strcmp(f, "Description")) x.desc = str;
    else if (!strcmp(f, "DeviceName")) x.device = str;
    else if (!strcmp(f, "Value")) x.value = str;
    else return;
  } else if (svc == "tank") {
    GxTank &t = d.tank[inst];
    if (path == "Level") t.level = v;
    else if (path == "Remaining") t.remaining = v;
    else if (path == "Capacity") t.capacity = v;
    else if (path == "FluidType") t.fluid = to_int(v);
    else if (path == "CustomName") t.custom = str;
    else if (path == "ProductName") {
      t.product = str;
      t.own = str == GX_OWN_PRODUCT;   // zuweisen: wird die Instanz frei bzw. neu belegt, gilt es nicht mehr
    } else return;
  } else if (svc == "temperature") {
    GxTemp &t = d.temp[inst];
    if (path == "Temperature") t.t = v;
    else if (path == "Humidity") t.hum = v;
    else if (path == "TemperatureType") t.type = to_int(v);
    else if (path == "CustomName") t.custom = str;
    else if (path == "ProductName") {
      t.product = str;
      t.own = str == GX_OWN_PRODUCT;
    } else return;
  } else if (svc == "digitalinput") {
    GxInput &t = d.din[inst];
    if (path == "State") t.state = to_int(v);
    else if (path == "Type") t.type = to_int(v);
    else if (path == "CustomName") t.custom = str;
    else if (path == "ProductName") t.product = str;
    else return;
  } else if (dc_svc(svc) >= 0) {
    int k = dc_svc(svc);
    bool alt = k > 0;   // nur der DC-DC-Lader ist schaltbar
    Dcdc &x = d.dcdc[inst + k * ALT_OFFSET];
    x.alt = alt;
    if (path == "State") x.state = to_int(v);
    else if (path == "Mode") x.mode = to_int(v);
    else if (path == "Dc/0/Voltage") x.out_v = v;
    else if (path == "Dc/0/Current") x.out_i = v;
    else if (path == "Dc/0/Power") x.out_p = v;
    else if (path == "Dc/In/V") x.in_v = v;
    else if (path == "Dc/In/I") x.in_i = v;
    else if (path == "Dc/In/P") x.in_p = v;
    else if (path == "CustomName") x.custom = str;
    else if (path == "ProductName") x.product = str;
    else return;
  } else if (svc == "vebus") {
    d.vebus = true;
    d.vb_inst = inst;
    d.seen[T_GRID] = d.seen[T_CHARGER] = true;
    if (path == "Ac/ActiveIn/P") d.vb_in_p = v;
    else if (path == "Ac/ActiveIn/L1/P" && isnan(d.vb_in_p)) d.vb_in_p = v;
    else if (path == "Ac/ActiveIn/L1/V") d.vb_in_v = v;
    else if (path == "Ac/ActiveIn/L1/I") d.vb_in_i = v;
    else if (path == "Ac/ActiveIn/CurrentLimit") d.vb_limit = v;
    else if (path == "Ac/ActiveIn/Connected") d.vb_connected = to_int(v);
    else if (path == "Ac/ActiveIn/CurrentLimitIsAdjustable") d.vb_limit_adj = to_int(v);
    else if (path == "ModeIsAdjustable") d.vb_mode_adj = to_int(v);
    else if (path == "State") d.vb_state = to_int(v);
    else if (path == "Mode") d.vb_mode = to_int(v);
    else if (path == "Dc/0/Power") d.vb_dc_w = v;
    else if (path == "Dc/0/Current") d.vb_dc_i = v;
    else if (path == "Dc/0/Voltage") d.vb_dc_v = v;
    else if (path == "Ac/Out/P" || (path == "Ac/Out/L1/P" && isnan(d.vb_out_p))) { d.vb_out_p = v; d.seen[T_INVERTER] = true; }
    else if (path == "Ac/Out/L1/V") d.vb_out_v = v;
    else if (path == "Ac/Out/L1/I") d.vb_out_i = v;
    else return;
  } else if (svc == "inverter" || svc == "multi") {
    d.inv = true;
    d.seen[T_INVERTER] = true;
    if (path == "Ac/Out/P" || (path == "Ac/Out/L1/P" && isnan(d.inv_p))) d.inv_p = v;
    else if (path == "Ac/Out/L1/V") d.inv_v = v;
    else if (path == "Ac/Out/L1/I") d.inv_i = v;
    else if (path == "State") d.inv_state = to_int(v);
    else if (path == "Mode" && svc == "inverter") {   // Phoenix (VE.Direct): 2 ein, 4 aus, 5 ECO
      int m = to_int(v);
      d.inv_mode = (m == 2 || m == 4 || m == 5) ? m : -1;
      d.inv_inst = inst;
    }
    else if (path == "Dc/0/Voltage") d.inv_dc_v = v;
    else if (path == "CustomName") d.inv_custom = str;
    else if (path == "ProductName") d.inv_product = str;
    else return;
  } else if (svc == "charger") {
    d.charger = true;
    d.seen[T_CHARGER] = true;
    d.chg_inst = inst;
    if (path == "State") d.chg_state = to_int(v);
    else if (path == "Ac/In/CurrentLimit") d.chg_limit = v;
    else if (path == "Mode") d.chg_mode = to_int(v);
    else if (path == "Dc/0/Current") d.chg_i = v;
    else if (path == "Dc/0/Voltage") d.chg_v = v;
    else if (path == "Ac/In/L1/I") { d.chg_ac_i = v; d.seen[T_GRID] = true; }
    else return;
  } else if (svc == "solarcharger") {
    d.seen[T_SOLAR] = true;
    Mppt &m = d.mppt[inst];
    if (path == "State") {
      d.sol_state = to_int(v);
      m.state = to_int(v);
    } else if (path == "History/Daily/0/Yield") {
      if (isnan(v)) d.yield.erase(inst);
      else d.yield[inst] = v;
      m.yield = v;
    } else if (path == "Yield/Power") m.pv_w = v;
    else if (path == "Dc/0/Voltage") m.v = v;
    else if (path == "Dc/0/Current") m.i = v;
    else if (path == "CustomName") m.custom = str;
    else if (path == "ProductName") m.product = str;
    else return;
  } else return;
  s_ver++;
}

static std::string s_rx_topic, s_rx;   // nur im MQTT-Task benutzt
// Fehlersuche: Trennungen zaehlen und die letzte Ursache merken (serieller Befehl "debug")
static uint32_t s_disc_count = 0, s_last_disc_ms = 0;
static char s_last_err[64] = "";

static void mqtt_event(void *, esp_event_base_t, int32_t id, void *data) {
  auto *ev = (esp_mqtt_event_handle_t)data;
  switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED:
      s_connected = true;
      s_full = true;
      s_ka_ms = 0;
      s_w_resub = true;
#if WITH_GXOUT
      s_out_fresh = true;
      s_in_resub = true;   // Befehls-Topic neu abonnieren (Cerbo-Task)
#endif
      subscribe_all();
      set_status(tr("Verbunden, warte auf Daten …"));
      log_i("Cerbo GX verbunden");
      break;
    case MQTT_EVENT_DISCONNECTED:
      if (s_connected) {
        s_disc_ms = millis();
        s_last_disc_ms = millis();
        s_disc_count++;
        log_w("Cerbo GX getrennt (%s)", s_last_err[0] ? s_last_err : "ohne Fehlermeldung");
      }
      s_connected = false;
      set_status(tr("Getrennt, verbinde neu …"));
      break;
    case MQTT_EVENT_ERROR:
      if (ev->error_handle) {
        const esp_mqtt_error_codes_t *e = ev->error_handle;
        if (e->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT)
          snprintf(s_last_err, sizeof(s_last_err), "Netz/TCP, errno %d", e->esp_transport_sock_errno);
        else if (e->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED)
          snprintf(s_last_err, sizeof(s_last_err), "vom GX abgelehnt (%d)", (int)e->connect_return_code);
        else
          snprintf(s_last_err, sizeof(s_last_err), "MQTT-Fehler %d", (int)e->error_type);
        if (ev->error_handle->error_type == MQTT_ERROR_TYPE_CONNECTION_REFUSED) {
          set_status(tr("Zugang abgelehnt – Passwort prüfen"));
        } else if (ev->error_handle->error_type == MQTT_ERROR_TYPE_TCP_TRANSPORT) {
          char b[96];
          snprintf(b, sizeof(b), tr("GX %s nicht erreichbar – MQTT am GX eingeschaltet?"), s_c_host.c_str());
          set_status(b);
        }
      }
      break;
    case MQTT_EVENT_DATA:
#if WITH_GXOUT
      // Befehl vom GX-Treiber (soc/<host>/set): nur ablegen; retained (alt, z. B. von einem Fremden abgelegt),
      // gestueckelte und zu lange Nachrichten verwerfen
      if (ev->topic && ev->topic_len > 4 && !memcmp(ev->topic, "soc/", 4)) {
        if (ev->retain || ev->current_data_offset != 0 || ev->data_len != ev->total_data_len) s_in_drop = s_in_drop + 1;
        else in_put(ev->topic, ev->topic_len, ev->data, ev->data_len);
        break;
      }
#endif
      // Venus-Werte sind klein; laengere Nachrichten (gestueckelt) werden ignoriert
      if (ev->current_data_offset != 0 || ev->data_len != ev->total_data_len || ev->total_data_len > 512) break;
      s_rx_topic.assign(ev->topic, ev->topic_len);
      handle(s_rx_topic, ev->data, ev->data_len);
      break;
    default:
      break;
  }
}

// ---------------------------------------------------------------- Client
static constexpr uint32_t CERBO_MQTT_STACK = 4096;
static constexpr uint32_t CERBO_RETRY_MS = 60000;   // Neuversuch nach Speichermangel
static uint32_t s_retry_ms = 0;                     // != 0: Client fehlgeschlagen, ab hier neu versuchen

static void mem_short() {
  s_retry_ms = millis() | 1;
  set_status(tr("Zu wenig Speicher – neuer Versuch in 1 min"));
  log_w("Cerbo: zu wenig interner Speicher fuer den MQTT-Task (groesster Block %u B)",
        (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
}

static void stop_client() {
  if (!s_client) return;
  esp_mqtt_client_stop(s_client);
  esp_mqtt_client_destroy(s_client);
  s_client = nullptr;
  s_connected = false;
#if WITH_GXOUT
  s_in_subbed[0] = 0;   // neuer Client: Befehls-Topic neu abonnieren
#endif
}

static void start_client() {
  CerboConfig c = cerbo_config();
  if (c.host.empty()) {
    set_status(tr("Nicht eingerichtet"));
    return;
  }
  // Der MQTT-Task braucht seinen Stack im internen RAM (am S3 oft knapp). Fehlt er, nicht still bei „Verbinde …“
  // haengen bleiben, sondern melden und spaeter neu versuchen.
  if (heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) < CERBO_MQTT_STACK + 1024) {
    mem_short();
    return;
  }
  s_c_host = c.host;
  s_c_user = c.user;
  s_c_pass = c.pass;
  char cid[40];
  snprintf(cid, sizeof(cid), "simply-open-camper-gx-%06llx", (unsigned long long)((ESP.getEfuseMac() >> 24) & 0xFFFFFF));
  s_c_id = cid;

  esp_mqtt_client_config_t cfg;
  memset(&cfg, 0, sizeof(cfg));
  cfg.broker.address.hostname = s_c_host.c_str();
  cfg.broker.address.port = c.port;
  cfg.broker.address.transport = MQTT_TRANSPORT_OVER_TCP;
  cfg.credentials.client_id = s_c_id.c_str();
  if (!s_c_user.empty()) cfg.credentials.username = s_c_user.c_str();
  if (!s_c_pass.empty()) cfg.credentials.authentication.password = s_c_pass.c_str();
  // 60 s: bei schwachem WLAN fuehren einzelne verlorene Lebenszeichen nicht gleich zur Trennung
  cfg.session.keepalive = 60;
  cfg.network.reconnect_timeout_ms = 5000;
  cfg.network.timeout_ms = 20000;   // schwaches WLAN: laengere Funkloecher ueberstehen ("Network timeout while reading")
  cfg.buffer.size = 1024;
  cfg.buffer.out_size = 512;
  cfg.task.stack_size = CERBO_MQTT_STACK;
  cfg.task.priority = 4;
#if defined(BOARD_P4) && BOARD_P4
  heap_caps_malloc_extmem_enable(16);   // P4: Puffer (1024 + 512 B) und Client-Struktur ins PSRAM, Stack entsteht erst beim Start
#endif
  s_client = esp_mqtt_client_init(&cfg);
#if defined(BOARD_P4) && BOARD_P4
  heap_caps_malloc_extmem_enable(APP_EXTMEM_MIN);
#endif
  if (!s_client) {
    set_status(tr("MQTT-Client konnte nicht starten"));
    s_retry_ms = millis() | 1;
    return;
  }
  esp_mqtt_client_register_event(s_client, MQTT_EVENT_ANY, mqtt_event, nullptr);
  if (esp_mqtt_client_start(s_client) != ESP_OK) {   // meist: Task-Stack nicht anlegbar ("Error create mqtt task")
    esp_mqtt_client_destroy(s_client);
    s_client = nullptr;
    mem_short();
    return;
  }
  s_retry_ms = 0;
  char b[96];
  snprintf(b, sizeof(b), tr("Verbinde mit %s …"), s_c_host.c_str());
  set_status(b);
}

static void send_keepalive() {
  std::string portal;
  {
    Lock l;
    portal = s_portal;
  }
  if (portal.empty()) return;
  bool full = s_full;
  s_full = false;
  std::string t = "R/" + portal + "/keepalive";
  const char *pl = full ? "" : KA_SUPPRESS;
  esp_mqtt_client_enqueue(s_client, t.c_str(), pl, strlen(pl), 0, 0, true);
}

static bool s_task_on = false;   // Task laeuft nur, solange ein GX eingerichtet ist (spart internen RAM)

// Beobachtete Einzelpfade: abonnieren + aktuellen Wert anfordern bzw. abmelden (nur im Cerbo-Task)
static void watch_pump(const std::string &portal) {
  std::vector<std::string> sub, unsub;
  {
    Lock l;
    if (s_w_resub) {
      s_w_resub = false;
      s_w_sub.clear();
      for (auto &kv : s_watch) sub.push_back(kv.first);
    } else {
      sub.swap(s_w_sub);
    }
    unsub.swap(s_w_unsub);
  }
  for (auto &p : unsub) {
    bool base = false;   // von den festen Abos abgedeckte Pfade nicht abmelden
    for (const char *t : SUBS) base |= p == t;
    if (!base) esp_mqtt_client_unsubscribe(s_client, ("N/" + portal + "/" + p).c_str());
  }
  for (auto &p : sub) {
    esp_mqtt_client_subscribe(s_client, ("N/" + portal + "/" + p).c_str(), 0);
    std::string r = "R/" + portal + "/" + p;   // GX schickt den aktuellen Wert
    esp_mqtt_client_enqueue(s_client, r.c_str(), "", 0, 0, 0, true);
  }
}

#if WITH_GXOUT
// Abgelegte Nachrichten von gx_out senden (nur Cerbo-Task, verbunden): Katalog zuerst, dann Werte, zuletzt Lebenszeichen
static void out_pump() {
  OutMsg m[OUT_SLOTS];
  {
    Lock l;
    for (int i = 0; i < OUT_SLOTS; i++) {
      m[i] = s_out[i];
      s_out[i] = OutMsg();
    }
  }
  static const int ORDER[OUT_SLOTS] = {0, 2, 3, 4, 5, 6, 7, 1};
  for (int i : ORDER) {
    if (!m[i].buf) continue;
    const char *t = m[i].buf, *d = m[i].buf + m[i].tlen + 1;
    bool cat = i == 0;
    esp_mqtt_client_enqueue(s_client, t, d, (int)m[i].dlen, 0, cat ? 1 : 0, true);
    if (cat) {
      s_out_reg = m[i].dlen > 0;
      snprintf(s_out_cat_topic, sizeof(s_out_cat_topic), "%s", t);
    }
    heap_caps_free(m[i].buf);
  }
}

// GX gewechselt oder ausgetragen: beim bisherigen GX abmelden (leerer retained Katalog), bevor der Client endet.
// Blockierend senden – eine Nachricht in der Outbox ginge beim Zerstoeren des Clients verloren.
static void out_drop_old() {
  if (!s_out_drop) return;
  s_out_drop = false;
  if (s_client && s_connected && s_out_reg && s_out_cat_topic[0]) {
    esp_mqtt_client_publish(s_client, s_out_cat_topic, "", 0, 0, 1);
    log_i("Cerbo GX: Panel-Werte beim bisherigen GX abgemeldet");
  }
  s_out_reg = false;
}

bool cerbo_out_put(CerboOut what, const char *topic, const char *data, size_t len) {
  if (!s_mtx || !topic) return false;
  size_t tl = strlen(topic);
  if (!tl || tl >= sizeof(s_out_cat_topic) || (len && !data)) return false;
  char *b = (char *)heap_caps_malloc_prefer(tl + len + 2, 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT, MALLOC_CAP_DEFAULT);
  if (!b) return false;
  memcpy(b, topic, tl + 1);
  if (len) memcpy(b + tl + 1, data, len);
  b[tl + 1 + len] = 0;
  Lock l;
  int slot = what == CERBO_OUT_CAT ? 0 : what == CERBO_OUT_HB ? 1 : -1;
  if (slot < 0)
    for (int i = 2; i < OUT_SLOTS; i++)
      if (!s_out[i].buf) {
        slot = i;
        break;
      }
  if (s_cfg.host.empty() || slot < 0) {
    heap_caps_free(b);
    return false;
  }
  out_free(s_out[slot]);   // Katalog/Lebenszeichen: nur der neueste zaehlt
  s_out[slot].buf = b;
  s_out[slot].tlen = tl;
  s_out[slot].dlen = len;
  return true;
}

bool cerbo_out_idle() {
  if (!s_mtx) return true;
  Lock l;
  for (auto &m : s_out)
    if (m.buf) return false;
  return true;
}

bool cerbo_out_take_fresh() {
  if (!s_out_fresh) return false;
  s_out_fresh = false;
  return true;
}

// Befehls-Topic abonnieren bzw. abbestellen (nur Cerbo-Task, verbunden)
static void in_pump() {
  char want[sizeof(s_in_want)];
  bool resub;
  {
    Lock l;
    memcpy(want, s_in_want, sizeof(want));
    resub = s_in_resub;
    s_in_resub = false;
  }
  if (!resub && !strcmp(want, s_in_subbed)) return;
  // Schlaegt ein Aufruf fehl (Outbox voll, Verbindung bricht gerade ab), bleibt s_in_subbed so, dass der naechste
  // Durchlauf es erneut versucht – nie "abonniert" melden, was nicht abonniert ist.
  if (s_in_subbed[0] && strcmp(want, s_in_subbed) != 0) {
    const char *old = s_in_subbed;
    if (esp_mqtt_client_unsubscribe(s_client, old) < 0) return;
    s_in_subbed[0] = 0;
  }
  const char *t = want;
  if (t[0] && esp_mqtt_client_subscribe(s_client, t, 0) < 0) {
    s_in_subbed[0] = 0;   // auch beim Neu-Abonnieren nach dem Verbinden: naechster Durchlauf versucht es wieder
    return;
  }
  memcpy(s_in_subbed, want, sizeof(s_in_subbed));
}

void cerbo_out_listen(const char *topic) {
  if (!s_mtx) return;
  if (!topic) topic = "";
  size_t tl = strlen(topic);
  if (tl >= sizeof(s_in_want)) return;
  InMsg *fr = nullptr;
  {
    Lock l;
    if (!strcmp(s_in_want, topic)) return;
    memcpy(s_in_want, topic, tl + 1);
    in_clear();   // Befehle fuer das alte Topic gelten nicht mehr
    if (tl && !s_inq) {
      s_inq = (InMsg *)heap_caps_malloc_prefer(sizeof(InMsg) * IN_SLOTS, 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT, MALLOC_CAP_DEFAULT);
      if (!s_inq) s_in_want[0] = 0;   // kein Speicher: nicht zuhoeren
    } else if (!tl && s_inq) {
      fr = s_inq;
      s_inq = nullptr;
    }
  }
  if (fr) heap_caps_free(fr);
}

bool cerbo_out_cmd_take(char *buf, size_t cap, size_t &len, uint32_t &age_ms) {
  if (!s_mtx || !s_inq_n || !buf || !cap) return false;
  Lock l;
  if (!s_inq || !s_inq_n) return false;
  InMsg &m = s_inq[s_inq_head];
  s_inq_head = (uint8_t)((s_inq_head + 1) % IN_SLOTS);
  s_inq_n = s_inq_n - 1;
  len = m.len < cap ? m.len : cap - 1;
  memcpy(buf, m.d, len);
  buf[len] = 0;
  age_ms = millis() - m.ms;
  return true;
}

void cerbo_out_cmd_info(CerboCmdInfo &o) {
  o = CerboCmdInfo();
  if (!s_mtx) return;
  Lock l;
  o.want = s_in_want;
  o.queued = s_inq_n;
  o.dropped = s_in_drop;
  o.subscribed = s_connected && s_in_want[0] && !strcmp(s_in_want, s_in_subbed);   // s_in_subbed: nur lesend, kurzer Text
}
#endif

static void cerbo_task(void *) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
    bool quit = false;
    {
      Lock l;
      if (s_cfg.host.empty() && !s_client) {   // nicht (mehr) eingerichtet: Task beenden (erst nach der Sperre)
        s_task_on = false;
        quit = true;
      }
    }
    if (quit) vTaskDelete(nullptr);
    bool net = net_connected() || net_ap_active();
    if (s_restart && net) {
      s_restart = false;
#if WITH_GXOUT
      out_drop_old();
#endif
      stop_client();
      start_client();
    } else if (!s_client && s_retry_ms && net && millis() - s_retry_ms >= CERBO_RETRY_MS) {
      start_client();   // nach Speichermangel (setzt s_retry_ms bei erneutem Fehlschlag neu)
    }
    if (!s_client || !s_connected) continue;
    uint32_t now = millis();
    bool have_portal;
    {
      Lock l;
      have_portal = !s_portal.empty();
      if (have_portal && s_status != "OK" && (s_d.seen[T_BATTERY] || s_d.seen[T_SOLAR] || s_d.seen[T_DC])) {
        s_status = "OK";
        s_ver++;
      } else if (!have_portal && s_status == tr("Verbunden, warte auf Daten …")) {
        s_status = tr("Verbunden, warte auf die Portal-ID des GX …");
        s_ver++;
      }
    }
    std::vector<std::pair<std::string, std::string>> wq;
    {
      Lock l;
      wq.swap(s_wq);
    }
    if (have_portal)
      for (auto &w : wq) esp_mqtt_client_enqueue(s_client, w.first.c_str(), w.second.c_str(), w.second.size(), 0, 0, true);
    if (have_portal) {
      std::string portal;
      {
        Lock l;
        portal = s_portal;
      }
      watch_pump(portal);
    }
#if WITH_GXOUT
    out_pump();   // Panel-Werte an den Treiber soc-gx (eigene Topics, braucht keine Portal-ID)
    in_pump();    // Befehle vom Treiber: soc/<host>/set abonnieren, solange gx_out zuhoert
#endif
    if (have_portal && (s_full || !s_ka_ms || now - s_ka_ms >= KEEPALIVE_MS)) {
      s_ka_ms = now ? now : 1;
      send_keepalive();
    }
  }
}

static void ensure_task() {
  Lock l;
  if (s_task_on || s_cfg.host.empty()) return;
  s_task_on = xTaskCreatePinnedToCore(cerbo_task, "cerbo", 4096, nullptr, 3, nullptr, 0) == pdPASS;
}

void cerbo_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateRecursiveMutex();
  load_config();
  {
    Lock l;
    s_portal = s_cfg.portal;
  }
  s_restart = true;
  ensure_task();
}

// ---------------------------------------------------------------- Kacheln
static void blank(VictronInfo &v) {
  v.bat_v = v.bat_i = v.pv_w = v.yield_kwh = v.load_i = NAN;
  v.soc = v.consumed_ah = v.aux = NAN;
  v.in_v = v.in_i = NAN;
  v.power_w = v.ac_w = v.ac_v = v.ac_i = v.ac_limit = NAN;
  v.aux_mode = 3;
}

static bool tile(int t, VictronInfo &v) {
  Lock l;
  if (s_cfg.host.empty()) return false;
  const Data &d = s_d;
  v = VictronInfo();
  blank(v);
  v.key = std::string(CERBO_KEY_PREFIX) + TILE_ID[t];
  v.mac = "Cerbo GX " + s_cfg.host;
  v.gx = true;
  v.has = d.seen[t];
  v.age_s = s_connected ? 0 : (s_disc_ms ? (int32_t)((millis() - s_disc_ms) / 1000) : -1);
  v.status = s_status;
  // MultiPlus/Quattro: Begrenzung und Schalter an allen drei Kacheln (Netz, Ladegeraet, Wechselrichter)
  bool vb_ctl = d.vebus && d.vb_inst >= 0 && (t == T_GRID || t == T_CHARGER || (t == T_INVERTER && !d.inv));
  if (vb_ctl) {
    v.ac_limit = d.vb_limit;
    v.mode = d.vb_mode;
    v.can_limit = !isnan(d.vb_limit) && d.vb_limit_adj != 0;
    v.can_mode = d.vb_mode >= 0 && d.vb_mode_adj != 0;
    v.mode_set = 0;
  } else if (t == T_CHARGER && d.charger && d.chg_inst >= 0) {   // eigenstaendiges Ladegeraet
    v.ac_limit = d.chg_limit;
    v.mode = d.chg_mode;
    v.can_limit = !isnan(d.chg_limit);
    v.can_mode = d.chg_mode >= 0;
    v.mode_set = 1;
  } else if (t == T_INVERTER && d.inv && d.inv_inst >= 0 && d.inv_mode >= 0) {   // Phoenix am GX (VE.Direct)
    v.mode = d.inv_mode;
    v.can_mode = true;
    v.mode_set = 2;   // Ein (2) / Aus (4) / ECO (5) – gleiche Werte wie per Bluetooth
  }
  switch (t) {
    case T_SOLAR: {
      v.kind = VIC_SOLAR;
      v.name = tr("Solar");
      v.pv_w = d.pv_w;
      v.bat_v = d.bat_v;
      v.bat_i = d.pv_i;
      v.state = d.sol_state;
      if (!d.yield.empty()) {
        float y = 0;
        for (auto &e : d.yield) y += e.second;
        v.yield_kwh = y;
      }
      break;
    }
    case T_GRID:
      v.kind = VIC_GRID;
      v.name = tr("Netz");
      v.ac_source = d.ac_source;
      // Leistung wie VRM/Home Assistant: Systemwert (Summe der Phasen) von Netz bzw. Generator;
      // die Eingangsleistung des Multi nur, wenn der GX keinen Systemwert liefert
      v.ac_w = d.ac_source == 2 ? d.genset_w : d.grid_w;
      if (d.vebus) {
        if (isnan(v.ac_w)) v.ac_w = d.vb_in_p;
        v.ac_v = d.vb_in_v;
        v.ac_i = d.vb_in_i;
        v.ac_connected = d.vb_connected;
      } else {
        v.ac_i = d.chg_ac_i;
      }
      if (v.ac_connected < 0 && d.ac_source >= 0) v.ac_connected = (d.ac_source == 240 || d.ac_source == 0) ? 0 : 1;
      break;
    case T_CHARGER:
      v.kind = VIC_CHARGER;
      v.name = tr("Ladegerät");
      if (d.vebus) {
        v.state = d.vb_state;
        v.power_w = d.vb_dc_w;
        v.bat_v = d.vb_dc_v;
        v.bat_i = d.vb_dc_i;
      } else {
        v.state = d.chg_state;
        v.bat_v = d.chg_v;
        v.bat_i = d.chg_i;
        v.power_w = d.dc_charger_w;
        if (isnan(v.power_w) && !isnan(d.chg_v) && !isnan(d.chg_i)) v.power_w = d.chg_v * d.chg_i;
      }
      break;
    case T_BATTERY:
      v.kind = VIC_SHUNT;
      v.name = tr("Batterie");
      v.soc = d.soc;
      v.bat_v = d.bat_v;
      v.bat_i = d.bat_i;
      v.power_w = !isnan(d.bat_w) ? d.bat_w : (!isnan(d.bat_v) && !isnan(d.bat_i) ? d.bat_v * d.bat_i : NAN);
      v.consumed_ah = isnan(d.consumed) ? NAN : fabsf(d.consumed);
      v.remaining_min = (isnan(d.ttg_s) || d.ttg_s < 0) ? -1 : (int)(d.ttg_s / 60);
      break;
    case T_INVERTER:
      v.kind = VIC_INVERTER;
      if (d.inv) {
        v.name = !d.inv_custom.empty() ? d.inv_custom : tr("Wechselrichter");
        v.state = d.inv_state;
        if (d.inv_mode == 5 && d.inv_state == 9) v.state = VIC_STATE_ECO_ON;   // ECO mit Last (wie per Bluetooth)
        v.ac_w = d.inv_p;
        v.ac_v = d.inv_v;
        v.ac_i = d.inv_i;
        v.bat_v = !isnan(d.inv_dc_v) ? d.inv_dc_v : d.bat_v;
      } else {   // MultiPlus/Quattro
        v.name = tr("Wechselrichter");
        v.state = d.vb_state;
        v.ac_w = d.vb_out_p;
        v.ac_v = d.vb_out_v;
        v.ac_i = d.vb_out_i;
        v.bat_v = !isnan(d.vb_dc_v) ? d.vb_dc_v : d.bat_v;
      }
      break;
    case T_DC:
      v.kind = VIC_DCSYS;
      v.name = tr("DC-System");
      v.power_w = d.dcsys_w;
      v.bat_v = d.bat_v;
      v.bat_i = (!isnan(d.dcsys_w) && !isnan(d.bat_v) && d.bat_v > 1) ? d.dcsys_w / d.bat_v : NAN;
      break;
  }
  return true;
}

// Ein einzelner Solarregler (die Summenkachel "Solar" bleibt zusaetzlich)
static bool mppt_tile(int inst, VictronInfo &v) {
  Lock l;
  if (s_cfg.host.empty()) return false;
  v = VictronInfo();
  blank(v);
  v.key = std::string(CERBO_KEY_PREFIX) + MPPT_PREFIX + std::to_string(inst);
  v.mac = "Cerbo GX " + s_cfg.host;
  v.gx = true;
  v.kind = VIC_SOLAR;
  v.age_s = s_connected ? 0 : (s_disc_ms ? (int32_t)((millis() - s_disc_ms) / 1000) : -1);
  v.status = s_status;
  auto it = s_d.mppt.find(inst);
  if (it == s_d.mppt.end()) {
    v.name = std::string(tr("Solarregler")) + " " + std::to_string(inst);
    return true;
  }
  const Mppt &m = it->second;
  v.has = true;
  v.name = !m.custom.empty() ? m.custom : !m.product.empty() ? m.product : std::string(tr("Solarregler")) + " " + std::to_string(inst);
  v.pv_w = m.pv_w;
  v.bat_v = m.v;
  v.bat_i = m.i;
  v.state = m.state;
  v.yield_kwh = m.yield;
  return true;
}

// DC-DC-Lader bzw. Lichtmaschinenregler am GX als DC-DC-Kachel (wie Orion per Bluetooth)
static bool dcdc_tile(int id, VictronInfo &v) {
  Lock l;
  if (s_cfg.host.empty()) return false;
  v = VictronInfo();
  blank(v);
  v.key = std::string(CERBO_KEY_PREFIX) + DCDC_PREFIX + std::to_string(id);
  v.mac = "Cerbo GX " + s_cfg.host;
  v.gx = true;
  v.kind = VIC_DCDC;
  v.age_s = s_connected ? 0 : (s_disc_ms ? (int32_t)((millis() - s_disc_ms) / 1000) : -1);
  v.status = s_status;
  int k = id / ALT_OFFSET;
  if (k > 4) k = 4;
  std::string def = std::string(tr(DC_NAME[k])) + " " + std::to_string(id - k * ALT_OFFSET);
  auto it = s_d.dcdc.find(id);
  if (it == s_d.dcdc.end()) {
    v.name = def;
    return true;
  }
  const Dcdc &x = it->second;
  v.has = !isnan(x.out_v) || !isnan(x.in_v);
  v.name = !x.custom.empty() ? x.custom : !x.product.empty() ? x.product : def;
  v.in_v = x.in_v;
  v.in_i = !isnan(x.in_i) ? x.in_i : (!isnan(x.in_p) && !isnan(x.in_v) && x.in_v > 1) ? x.in_p / x.in_v : NAN;
  v.bat_v = x.out_v;
  v.bat_i = !isnan(x.out_i) ? x.out_i : (!isnan(x.out_p) && !isnan(x.out_v) && x.out_v > 1) ? x.out_p / x.out_v : NAN;
  v.power_w = !isnan(x.out_p) ? x.out_p : (!isnan(x.out_v) && !isnan(x.out_i)) ? x.out_v * x.out_i : NAN;
  v.state = x.state;
  if (x.mode >= 0 && !x.alt) {   // DC-DC-Lader meldet einen Schalter: ueber den GX ein-/ausschaltbar
    v.can_mode = true;
    v.mode_set = 1;
    v.mode = (x.mode == 0 || x.mode == 4) ? 4 : 1;
  }
  return true;
}

bool cerbo_get(const std::string &key, VictronInfo &out) {
  if (!cerbo_is_key(key)) return false;
  std::string id = key.substr(strlen(CERBO_KEY_PREFIX));
  if (id.rfind(MPPT_PREFIX, 0) == 0) return mppt_tile(atoi(id.c_str() + strlen(MPPT_PREFIX)), out);
  if (id.rfind(DCDC_PREFIX, 0) == 0) return dcdc_tile(atoi(id.c_str() + strlen(DCDC_PREFIX)), out);
  for (int t = 0; t < T_COUNT; t++)
    if (id == TILE_ID[t]) return tile(t, out);
  return false;
}

std::vector<VictronInfo> cerbo_list() {
  std::vector<VictronInfo> r;
  for (int t = 0; t < T_COUNT; t++) {
    VictronInfo v;
    if (t == T_INVERTER) {   // nur, wenn der GX einen Wechselrichter meldet
      Lock l;
      if (!s_d.seen[T_INVERTER]) continue;
    }
    if (tile(t, v)) r.push_back(v);
  }
  std::vector<int> insts;
  {
    Lock l;
    for (auto &e : s_d.mppt) insts.push_back(e.first);
  }
  if (insts.size() > 1)   // einzelne Regler erst ab zwei – sonst reicht die Summenkachel
    for (int i : insts) {
      VictronInfo v;
      if (mppt_tile(i, v)) r.push_back(v);
    }
  std::vector<int> dc;
  {
    Lock l;
    for (auto &e : s_d.dcdc) dc.push_back(e.first);
  }
  for (int i : dc) {   // jeder DC-DC-Lader / Lichtmaschinenregler eine Kachel
    VictronInfo v;
    if (dcdc_tile(i, v)) r.push_back(v);
  }
  return r;
}

// ---------------------------------------------------------------- Einstellen (W/<portal>/...)
static bool queue_write(const std::string &path, const std::string &value) {
  Lock l;
  if (!s_connected || s_portal.empty() || s_wq.size() > 8) return false;
  s_wq.push_back({"W/" + s_portal + "/" + path, "{\"value\": " + value + "}"});
  return true;
}

static bool tile_of(const std::string &key, int &t) {
  if (!cerbo_is_key(key)) return false;
  std::string id = key.substr(strlen(CERBO_KEY_PREFIX));
  for (t = 0; t < T_COUNT; t++)
    if (id == TILE_ID[t]) return true;
  return false;
}

bool cerbo_set_limit(const std::string &key, float amps) {
  int t;
  if (!tile_of(key, t) || isnan(amps) || amps < 0 || amps > 200) return false;
  std::string path;
  char val[16];
  snprintf(val, sizeof(val), "%.1f", amps);
  {
    Lock l;
    Data &d = s_d;
    if (d.vebus && d.vb_inst >= 0 && (t == T_GRID || t == T_CHARGER || (t == T_INVERTER && !d.inv))) {
      if (d.vb_limit_adj == 0) return false;
      path = "vebus/" + std::to_string(d.vb_inst) + "/Ac/ActiveIn/CurrentLimit";
      d.vb_limit = amps;   // gleich anzeigen, der GX bestaetigt mit dem neuen Wert
    } else if (t == T_CHARGER && d.charger && d.chg_inst >= 0 && !isnan(d.chg_limit)) {
      path = "charger/" + std::to_string(d.chg_inst) + "/Ac/In/CurrentLimit";
      d.chg_limit = amps;
    } else {
      return false;
    }
    s_ver++;
  }
  return queue_write(path, val);
}

bool cerbo_set_mode(const std::string &key, int mode) {
  if (cerbo_is_key(key) && key.compare(strlen(CERBO_KEY_PREFIX), strlen(DCDC_PREFIX), DCDC_PREFIX) == 0) {
    int id = atoi(key.c_str() + strlen(CERBO_KEY_PREFIX) + strlen(DCDC_PREFIX));
    if ((mode != 1 && mode != 4) || id >= ALT_OFFSET) return false;
    {
      Lock l;
      auto it = s_d.dcdc.find(id);
      if (it == s_d.dcdc.end() || it->second.mode < 0) return false;
      it->second.mode = mode;   // gleich anzeigen, der GX bestaetigt
      s_ver++;
    }
    return queue_write("dcdc/" + std::to_string(id) + "/Mode", std::to_string(mode));
  }
  int t;
  if (!tile_of(key, t)) return false;
  std::string path;
  {
    Lock l;
    Data &d = s_d;
    if (d.vebus && d.vb_inst >= 0 && (t == T_GRID || t == T_CHARGER || (t == T_INVERTER && !d.inv))) {
      if (d.vb_mode_adj == 0 || mode < 1 || mode > 4) return false;
      path = "vebus/" + std::to_string(d.vb_inst) + "/Mode";
      d.vb_mode = mode;
    } else if (t == T_CHARGER && d.charger && d.chg_inst >= 0 && d.chg_mode >= 0) {
      if (mode != 1 && mode != 4) return false;
      path = "charger/" + std::to_string(d.chg_inst) + "/Mode";
      d.chg_mode = mode;
    } else if (t == T_INVERTER && d.inv && d.inv_inst >= 0 && d.inv_mode >= 0) {   // Phoenix am GX (VE.Direct)
      if (mode != 2 && mode != 4 && mode != 5) return false;
      path = "inverter/" + std::to_string(d.inv_inst) + "/Mode";
      d.inv_mode = mode;   // gleich anzeigen, der GX bestaetigt mit dem neuen Wert
    } else {
      return false;
    }
    s_ver++;
  }
  return queue_write(path, std::to_string(mode));
}

// ---------------------------------------------------------------- Ein-/Ausgaenge als Punkte eines Satelliten "GX"
static const char *fluid_text(int f) {
  static const char *T[] = {"Kraftstoff", "Frischwasser", "Grauwasser", "Livewell", "Öl", "Schwarzwasser", "Benzin",
                            "Diesel", "Flüssiggas", "LNG", "Hydrauliköl", "Rohwasser"};
  return f >= 0 && f < (int)(sizeof(T) / sizeof(T[0])) ? T[f] : "Tank";
}
static const char *temp_text(int t) {
  static const char *T[] = {"Batterie", "Kühlschrank", "Temperatur", "Raum", "Außen", "Warmwasser", "Gefrierfach"};
  return t >= 0 && t < (int)(sizeof(T) / sizeof(T[0])) ? T[t] : "Temperatur";
}
static const char *input_text(int t) {
  static const char *T[] = {"", "", "Tür", "Bilgepumpe", "Bilgealarm", "Einbruchalarm", "Rauchmelder", "Feueralarm",
                            "CO2-Alarm", "Generator"};
  return t >= 2 && t < (int)(sizeof(T) / sizeof(T[0])) ? T[t] : "Digitaleingang";
}
// Name: eigener Name am GX, sonst Art + Nummer ("Frischwasser 20" waere verwirrend: Nummer nur ohne eigenen Namen,
// wenn es mehrere gleicher Art gibt, entscheidet der Nutzer per Umbenennen im Editor)
static std::string gx_name(const std::string &custom, const char *what) { return custom.empty() ? std::string(tr(what)) : custom; }

std::vector<SatPoint> cerbo_points() {
  std::vector<SatPoint> r;
  if (!s_mtx) return r;
  Lock l;
  int32_t age = s_connected ? 0 : -1;
  auto mk = [&](SatPointKind k, const char *kname, int idx, const std::string &name, uint8_t cls, const char *unit) {
    SatPoint p;
    p.kind = k;
    p.idx = (uint8_t)idx;
    p.id = std::string(kname) + std::to_string(idx);
    p.name = name;
    p.cls = cls;
    p.unit = unit;
    p.age_s = age;
    p.status = s_connected ? "OK" : tr("GX nicht verbunden");
    return p;
  };
  for (auto &it : s_d.relay) {
    const GxRelay &x = it.second;
    if (x.state < 0 || it.first > 50) continue;
    bool manual = x.func == 2;   // nur "manuell" darf das Panel schalten, sonst steuert der GX selbst
    std::string nm = !x.name.empty() ? x.name : std::string(tr("Relais ")) + std::to_string(it.first + 1);
    SatPoint p = manual ? mk(SP_SWITCH, "switch", it.first + 1, nm, SC_ONOFF, "")
                        : mk(SP_INPUT, "input", 200 + it.first, nm, SC_ONOFF, "");
    p.ok = true;
    p.on = x.state == 1;
    p.value = p.on ? 1 : 0;
    r.push_back(p);
  }
  for (auto &it : s_d.tank) {
    const GxTank &x = it.second;
    if (x.own || isnan(x.level) || it.first < 0 || it.first > 198) continue;
    SatPoint p = mk(SP_TANK, "tank", it.first + 1, gx_name(x.custom, fluid_text(x.fluid)), SC_LEVEL, "%");
    p.ok = true;
    p.value = x.level;
    if (!isnan(x.remaining) && !isnan(x.capacity) && x.capacity > 0) {
      char b[48];
      snprintf(b, sizeof(b), "%d von %d l", (int)lroundf(x.remaining * 1000), (int)lroundf(x.capacity * 1000));
      p.status = b;
    }
    r.push_back(p);
  }
  for (auto &it : s_d.temp) {
    const GxTemp &x = it.second;
    if (x.own || isnan(x.t) || it.first < 0 || it.first > 198) continue;
    std::string nm = gx_name(x.custom, temp_text(x.type));
    SatPoint p = mk(SP_TEMP, "temp", it.first + 1, nm, SC_TEMP, "°C");
    p.ok = true;
    p.value = x.t;
    r.push_back(p);
    if (!isnan(x.hum)) {
      SatPoint h = mk(SP_ANALOG, "analog", it.first + 1, nm + tr(" Feuchte"), SC_HUMIDITY, "%");
      h.ok = true;
      h.value = x.hum;
      r.push_back(h);
    }
  }
  for (auto &it : s_d.din) {
    const GxInput &x = it.second;
    if (x.state < 0 || x.type <= 1 || it.first < 0 || it.first > 198) continue;   // aus bzw. Impulszaehler
    bool door = x.type == 2;
    SatPoint p = mk(SP_INPUT, "input", it.first + 1, gx_name(x.custom, input_text(x.type)), door ? SC_BINARY : SC_ONOFF, "");
    p.ok = true;
    // State: 0 low, 1 high, 2 aus, 3 an, 4 nein, 5 ja, 6 offen, 7 zu, 8 ok, 9 Alarm, 10 laeuft, 11 steht
    p.on = door ? x.state == 7 : (x.state == 1 || x.state == 3 || x.state == 5 || x.state == 9 || x.state == 10);
    p.value = p.on ? 1 : 0;
    r.push_back(p);
  }
  return r;
}

std::vector<CerboTank> cerbo_tanks() {
  std::vector<CerboTank> r;
  if (!s_mtx || s_cfg.host.empty()) return r;
  Lock l;
  for (auto &it : s_d.tank) {
    const GxTank &x = it.second;
    if (x.own || isnan(x.level)) continue;   // eigene Werte des Panels (Treiber soc-gx)
    CerboTank t;
    t.inst = it.first;
    t.name = gx_name(x.custom, fluid_text(x.fluid));
    t.fluid = x.fluid;
    t.level = x.level;
    t.remaining_l = isnan(x.remaining) ? NAN : x.remaining * 1000;   // GX meldet m3
    t.capacity_l = isnan(x.capacity) ? NAN : x.capacity * 1000;
    r.push_back(t);
  }
  return r;
}

std::vector<CerboTemp> cerbo_temps() {
  std::vector<CerboTemp> r;
  if (!s_mtx || s_cfg.host.empty()) return r;
  Lock l;
  for (auto &it : s_d.temp) {
    const GxTemp &x = it.second;
    if (x.own || isnan(x.t)) continue;
    CerboTemp t;
    t.inst = it.first;
    t.name = gx_name(x.custom, temp_text(x.type));
    t.type = x.type;
    t.t = x.t;
    t.hum = x.hum;
    r.push_back(t);
  }
  return r;
}

std::vector<CerboNote> cerbo_notes() {
  std::vector<CerboNote> r;
  if (!s_mtx || s_cfg.host.empty()) return r;
  {
    Lock l;
    for (auto &it : s_d.note) {
      const GxNote &x = it.second;
      if (x.type < 0 || x.desc.empty()) continue;   // leerer bzw. geloeschter Platz
      CerboNote n;
      n.idx = it.first;
      n.type = x.type;
      n.active = x.active == 1;
      n.acked = x.acked == 1;
      n.time = x.time;
      n.desc = x.desc;
      n.device = x.device;
      n.value = x.value;
      r.push_back(n);
    }
  }
  std::sort(r.begin(), r.end(), [](const CerboNote &a, const CerboNote &b) { return a.time > b.time; });
  return r;
}

int cerbo_notes_unacked() {
  if (!s_mtx || s_cfg.host.empty()) return 0;
  Lock l;
  int n = 0;
  for (auto &it : s_d.note) n += it.second.type >= 0 && !it.second.desc.empty() && it.second.acked == 0;
  return n;
}

bool cerbo_note_ack(int idx) {
  {
    Lock l;
    auto it = s_d.note.find(idx);
    if (it == s_d.note.end() || it->second.acked != 0) return false;
    it->second.acked = 1;   // gleich anzeigen, der GX bestaetigt
    s_ver++;
  }
  return queue_write("platform/0/Notifications/" + std::to_string(idx) + "/Acknowledged", "1");
}

void cerbo_watch(const std::vector<std::string> &paths) {
  if (!s_mtx) return;
  Lock l;
  for (auto it = s_watch.begin(); it != s_watch.end();) {
    if (std::find(paths.begin(), paths.end(), it->first) == paths.end()) {
      s_w_unsub.push_back(it->first);
      it = s_watch.erase(it);
    } else {
      ++it;
    }
  }
  for (auto &p : paths)
    if (!p.empty() && !s_watch.count(p) && s_watch.size() < 64) {
      s_watch[p] = GxVal();
      s_w_sub.push_back(p);
    }
  if (s_watch.empty()) {   // Seite zu: Speicher freigeben
    std::vector<std::string>().swap(s_w_sub);
  }
}

bool cerbo_path_get(const std::string &path, CerboVal &out) {
  if (!s_mtx) return false;
  Lock l;
  auto it = s_watch.find(path);
  if (it == s_watch.end()) return false;
  out.has = it->second.has;
  out.is_str = it->second.is_str;
  out.num = it->second.num;
  out.str = it->second.str;
  return true;
}

bool cerbo_path_set(const std::string &path, float value) {
  if (isnan(value) || path.empty()) return false;
  char b[24];
  if (fabsf(value - roundf(value)) < 1e-6f) snprintf(b, sizeof(b), "%ld", (long)lroundf(value));
  else snprintf(b, sizeof(b), "%.4g", (double)value);
  {
    Lock l;
    auto it = s_watch.find(path);
    if (it != s_watch.end() && !it->second.is_str) {   // gleich anzeigen, der GX bestaetigt mit dem neuen Wert
      it->second.num = value;
      it->second.has = true;
      s_ver++;
    }
  }
  return queue_write(path, b);
}

bool cerbo_note_ack_all() {
  {
    Lock l;
    for (auto &it : s_d.note)
      if (it.second.acked == 0) it.second.acked = 1;
    s_ver++;
  }
  return queue_write("platform/0/Notifications/AcknowledgeAll", "1");
}

bool cerbo_set_relay(int idx, bool on) {
  int n = idx - 1;
  {
    Lock l;
    auto it = s_d.relay.find(n);
    if (it == s_d.relay.end() || it->second.func != 2) return false;
    it->second.state = on ? 1 : 0;   // gleich anzeigen, der GX bestaetigt
    s_ver++;
  }
  return queue_write("system/0/Relay/" + std::to_string(n) + "/State", on ? "1" : "0");
}

std::string cerbo_debug_text() {
  char b[160];
  if (!s_disc_count) snprintf(b, sizeof(b), "keine Trennung seit dem Start");
  else
    snprintf(b, sizeof(b), "%lu Trennung(en) seit dem Start, zuletzt vor %lu s (%s)", (unsigned long)s_disc_count,
             (unsigned long)((millis() - s_last_disc_ms) / 1000), s_last_err[0] ? s_last_err : "ohne Fehlermeldung");
  return b;
}

#else   // ---------------------------------------------------------------- ausgebaut

void cerbo_begin() {}
uint32_t cerbo_version() { return 0; }
bool cerbo_configured() { return false; }
bool cerbo_connected() { return false; }
std::string cerbo_debug_text() { return ""; }
std::string cerbo_status() { return ""; }
std::string cerbo_portal_id() { return ""; }
CerboConfig cerbo_config() { return CerboConfig(); }
void cerbo_set_config(const CerboConfig &) {}
bool cerbo_get(const std::string &, VictronInfo &) { return false; }
std::vector<VictronInfo> cerbo_list() { return {}; }
bool cerbo_set_limit(const std::string &, float) { return false; }
bool cerbo_set_mode(const std::string &, int) { return false; }
std::vector<SatPoint> cerbo_points() { return {}; }
bool cerbo_set_relay(int, bool) { return false; }
std::vector<CerboTank> cerbo_tanks() { return {}; }
std::vector<CerboTemp> cerbo_temps() { return {}; }
std::vector<CerboNote> cerbo_notes() { return {}; }
int cerbo_notes_unacked() { return 0; }
bool cerbo_note_ack(int) { return false; }
bool cerbo_note_ack_all() { return false; }
void cerbo_watch(const std::vector<std::string> &) {}
bool cerbo_path_get(const std::string &, CerboVal &) { return false; }
bool cerbo_path_set(const std::string &, float) { return false; }

#endif

const char *cerbo_mode_text(int m) {
  switch (m) {
    case 1: return "Nur Laden";
    case 2: return "Nur Wechselrichter";
    case 3: return "Ein";
    case 4: return "Aus";
    default: return "–";
  }
}

const char *cerbo_source_text(int s) {
  switch (s) {
    case 0: return "Unbekannt";
    case 1: return "Netz";
    case 2: return "Generator";
    case 3: return "Landstrom";
    case 240: return "nicht verbunden";
    default: return "–";
  }
}

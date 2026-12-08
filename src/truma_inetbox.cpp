// Truma iNet Box per Bluetooth LE (siehe truma_inetbox.h)
//
// Ablauf
//   Das Panel wirbt mit dem Dienst der Truma-App (61808880-…) und stellt selbst den kleinen "Handy"-Dienst 73a58d00-…
//   bereit (Merkmal 73a58d01, lesen/benachrichtigen – die Box abonniert es; der Inhalt ist unbekannt und bleibt leer).
//   Die Box verbindet sich. Das Panel wartet auf die Verschluesselung und fordert sie nach 1,5 s selbst an (bei der
//   Vorlage scheiterte die Kopplung, wenn das zu frueh geschah). Danach sucht es die Dienste der Box und fragt ab.
//   Werbung laeuft nur, solange das Protokoll eingeschaltet ist, die Box getrennt ist und gekoppelt bzw. das
//   Kopplungsfenster offen ist. Die Box haelt nur eine Verbindung – ein gekoppeltes Handy kann sie belegen.
// Heizung (Dienst 00010000-0004-0001-0000-0000fe088214):
//   00010001 Solltemperatur UInt16 LE, (°C + 273) * 10; 0 = Heizung aus, ein Wert > 0 schaltet zugleich ein
//   00010002 Geblaese       0 aus, 1 Eco, 10 High
//   00010004 Warmwasser     UInt16 LE: 0 aus, 3130 (40 °C), 3330 (60 °C), 4730 Boost (Kennwert, keine Temperatur)
//   00000108 Meldung        (auch im Panel-Dienst 00030000-…): [0] 1 Warnung / 2 Stoerung, Rest Text, leer = keine
// Messwerte (Dienst 00000000-0003-0001-0000-0000fe088214): 00000001 Raum, 00000003 Wasser (Rohwert / 10 - 273 °C),
//   00000004 Spannung an der Box (Rohwert / 10 V). Ob der Brenner laeuft, liefert die Box nicht.
#include "truma_inetbox.h"
#include "settings.h"
#include "i18n/i18n.h"

#if !WITH_TRUMA_INETBOX
void inetbox_begin() {}
uint32_t inetbox_version() { return 0; }
bool inetbox_get(TrumaHeatInfo &) { return false; }
void inetbox_set_heat(bool, float, uint8_t) {}
void inetbox_set_water(TrumaWater) {}
void inetbox_debug() {}
void inetbox_debug_fan(uint16_t) {}
void inetbox_pair_start() {}
bool inetbox_pairing() { return false; }
bool inetbox_paired() { return false; }
void inetbox_forget() {}
void inetbox_disconnect() {}
void inetbox_set_ondemand(bool, uint8_t) {}
bool inetbox_ondemand() { return false; }
uint8_t inetbox_ondemand_min() { return 5; }
void inetbox_demand(bool) {}
void inetbox_ble_setup() {}
void inetbox_ble_loop() {}
#else

#include <Arduino.h>
#include <atomic>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

static const char *UUID_ADV = "61808880-b7b3-11e4-b3a4-0002a5d5c51b";
static const char *UUID_PHONE_SVC = "73a58d00-c5a1-4f8e-8f55-1def871ddc81";
static const char *UUID_PHONE_CHR = "73a58d01-c5a1-4f8e-8f55-1def871ddc81";
static const char *UUID_HEATER = "00010000-0004-0001-0000-0000fe088214";
static const char *UUID_PANEL = "00030000-0004-0001-0000-0000fe088214";
static const char *UUID_MEAS = "00000000-0003-0001-0000-0000fe088214";
static const char *UUID_TARGET = "00010001-0004-0001-0000-0000fe088214";
static const char *UUID_FAN = "00010002-0004-0001-0000-0000fe088214";
static const char *UUID_WATER = "00010004-0004-0001-0000-0000fe088214";
static const char *UUID_FAULT = "00000108-0004-0001-0000-0000fe088214";
static const char *UUID_M_ROOM = "00000001-0003-0001-0000-0000fe088214";
static const char *UUID_M_WATER = "00000003-0003-0001-0000-0000fe088214";
static const char *UUID_M_VOLT = "00000004-0003-0001-0000-0000fe088214";

static const uint32_t PAIR_MS = 3 * 60 * 1000;
static const uint32_t POLL_MS = 15000;
static const uint32_t NOHEAT_RETRY_MS = 60000;   // Box ohne Heizung: so oft die Dienste neu suchen
static const uint32_t SEC_DELAY_MS = 1500;      // so lange darf die Box selbst verschluesseln, dann fragt das Panel
static const uint32_t SEC_TIMEOUT_MS = 20000;
static const uint16_t W_LOW = 3130, W_HIGH = 3330, W_BOOST = 4730;
static const uint8_t FAN_ECO = 1, FAN_HIGH = 10;
static const uint16_t NO_CONN = BLE_HS_CONN_HANDLE_NONE;

// ---------------------------------------------------------------- Zustand
static SemaphoreHandle_t s_mtx;
namespace {   // dateilokal: gleichnamige Typen anderer Dateien duerfen sich nicht vermischen
struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mtx); }
};
enum WKind : uint8_t { WK_TARGET = 1, WK_FAN, WK_WATER };
struct WriteReq { WKind k; uint16_t v; };
}  // namespace
static std::atomic<uint32_t> s_ver{1};
static Preferences s_prefs;
static QueueHandle_t s_wq;

static bool s_paired = false;
static std::string s_peer;                     // Identitaetsadresse der gekoppelten Box
static volatile bool s_pairing = false;
static uint32_t s_pair_until = 0;
static bool s_was_on = false;                  // Protokoll war in der letzten Runde eingeschaltet

static NimBLEServer *s_srv = nullptr;
static volatile uint16_t s_conn = NO_CONN;    // Verbindung zur Box (Box = Central, Panel = Peripheral)
static volatile bool s_conn_new = false;      // neu verbunden, Einrichtung steht aus
static volatile bool s_conn_bonded = false;   // Gegenstelle war beim Verbinden schon gekoppelt
static volatile bool s_auth_failed = false;   // Kopplung/Verschluesselung abgelehnt
static uint32_t s_conn_ms = 0;
static bool s_sec_asked = false;
static bool s_adv_ours = false;               // die laufende Werbung ist unsere
static volatile bool s_ready = false;         // Dienste gefunden, Abfragen laufen
static uint32_t s_next_poll = 0;
static uint8_t s_poll_fail = 0;
static bool s_noheat = false;                 // Box verbunden, aber ohne Heizungsdienst (keine Heizung am LIN-Bus)
// Modus "Bei Bedarf" (Einstellung, ab Werk aus): Die Box haelt nur eine Verbindung – solange das Panel verbunden ist,
// kommt die Truma-App nicht dran. Dann nur alle s_od_min Minuten kurz verbinden und abfragen, ausserdem solange die
// Heizungsseite offen ist und fuer Befehle; sonst keine Werbung (die Box verbindet sich nur auf unsere Werbung hin).
static bool s_od = false;
static uint8_t s_od_min = 5;
static uint32_t s_od_next = 0;                // naechste Hintergrund-Abfrage
static volatile uint32_t s_od_until = 0;      // bis dahin verbunden bleiben (Heizungsseite offen, Befehl)
static uint32_t s_od_try = 0;                 // Beginn des laufenden Verbindungsversuchs (0 = keiner)
static bool s_od_polled = false;              // in dieser Verbindung schon abgefragt
static const uint32_t OD_TRY_MS = 60000;      // so lange auf die Box warten (z. B. Handy verbunden), dann bis spaeter
static const uint32_t OD_HOLD_MS = 60000;     // nach einem Befehl bzw. geschlossener Seite noch verbunden bleiben
static const uint32_t OD_OPEN_MS = 10 * 60000;   // offene Heizungsseite: hoechstens so lange am Stueck

static NimBLERemoteCharacteristic *s_c_target, *s_c_fan, *s_c_water, *s_c_room, *s_c_wtemp, *s_c_volt, *s_c_fault_h,
    *s_c_fault_p;

// Werte (unter s_mtx)
static bool s_has = false;
static uint16_t s_target_raw = 0;              // 0 = Heizung aus
static uint8_t s_fan = 0;
static uint16_t s_water = 0;
static float s_room = NAN, s_wtemp = NAN, s_volt = NAN;
static uint8_t s_fault_sev = 0;                // 0 keine, 1 Warnung, 2 Stoerung, sonst unbekannt
static char s_fault[100] = "";   // Meldungstext der Box (ganzer Satz, UTF-8)
static uint32_t s_last_rx_ms = 0;
static uint8_t s_want_target = 20;             // Solltemperatur fuer das naechste Einschalten
static char s_status[96] = "Nicht gekoppelt";

static void set_status(const char *s) {
  Lock l;
  if (strcmp(s_status, s)) {
    strncpy(s_status, s, sizeof(s_status) - 1);
    s_status[sizeof(s_status) - 1] = 0;
    s_ver++;
  }
}

static float raw_to_c(uint16_t raw) { return raw / 10.0f - 273.0f; }

// ---------------------------------------------------------------- Server-Rueckrufe (NimBLE-Host-Task: nur Merker setzen)
namespace {
class SrvCB : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *srv, NimBLEConnInfo &ci) override {
    if (s_conn != NO_CONN || !ble_proto_on(BLE_P_INETBOX) || (!s_pairing && !s_paired)) {
      srv->disconnect(ci.getConnHandle());
      return;
    }
    s_conn_bonded = ci.isBonded();
    s_auth_failed = false;
    s_conn_ms = millis();
    s_ready = false;
    s_conn = ci.getConnHandle();
    s_conn_new = true;
  }
  void onDisconnect(NimBLEServer *, NimBLEConnInfo &ci, int reason) override {
    if (ci.getConnHandle() != s_conn) return;
    s_conn = NO_CONN;
    s_ready = false;
    s_ver++;
    log_i("iNet Box getrennt (Grund %d)", reason);
  }
  void onAuthenticationComplete(NimBLEConnInfo &ci) override {
    if (ci.getConnHandle() == s_conn && !ci.isEncrypted()) s_auth_failed = true;
  }
};
}  // namespace
static SrvCB s_srv_cb;

// ---------------------------------------------------------------- Werbung
static void adv_update(bool want) {
  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  bool active = adv->isAdvertising();
  if (!active) s_adv_ours = false;   // abgelaufen, durch Verbindung beendet oder von anderen gestoppt
  if (want && !active) {
    // Jedes Mal neu setzen: panelsat.cpp nutzt dieselbe Werbung kurz fuer Schaltbefehle an Satelliten
    NimBLEAdvertisementData d, sr;
    d.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
    d.setCompleteServices(NimBLEUUID(UUID_ADV));
    sr.setName("SOC Panel");
    adv->setAdvertisementData(d);
    adv->setScanResponseData(sr);
    adv->enableScanResponse(true);
    adv->setConnectableMode(BLE_GAP_CONN_MODE_UND);
    adv->setMinInterval(160);   // 100 ms
    adv->setMaxInterval(240);   // 150 ms
    s_adv_ours = adv->start(0);
  } else if (!want && active && s_adv_ours) {
    adv->stop();
    s_adv_ours = false;
  }
}

// ---------------------------------------------------------------- Lesen
static bool read_raw(NimBLERemoteCharacteristic *c, uint8_t *out, size_t &n, size_t max) {
  n = 0;
  if (!c || s_conn == NO_CONN) return false;
  NimBLEAttValue v = c->readValue();
  n = v.size() < max ? v.size() : max;
  memcpy(out, v.data(), n);
  return true;
}
// UInt16 LE; false = nicht lesbar oder falsche Laenge
static bool read_u16(NimBLERemoteCharacteristic *c, uint16_t &out) {
  uint8_t b[4];
  size_t n;
  if (!read_raw(c, b, n, sizeof(b)) || n != 2) return false;
  out = b[0] | (b[1] << 8);
  return true;
}
static float read_meas(NimBLERemoteCharacteristic *c, bool volt) {
  uint16_t raw;
  if (!read_u16(c, raw) || raw == 0 || raw == 0xFFFF) return NAN;
  float v = volt ? raw / 10.0f : raw_to_c(raw);
  if (volt) return v > 0 && v <= 40 ? v : NAN;
  return v >= -40 && v <= 100 ? v : NAN;
}
// Meldung: [0] Schwere, Rest Text; leer oder nur Nullen = keine. Der Text ist ein ganzer Satz mit Umlauten (UTF-8):
// vollstaendig uebernehmen, nur gueltige UTF-8-Zeichen, Steuerzeichen als Leerzeichen, keine doppelten Leerzeichen.
static void read_fault(NimBLERemoteCharacteristic *c, uint8_t &sev, char *txt, size_t txt_n) {
  uint8_t b[128];
  size_t n;
  if (!read_raw(c, b, n, sizeof(b))) return;
  while (n && !b[n - 1]) n--;
  if (!n || sev) return;   // keine Meldung, oder es gibt schon eine (Heizung zuerst)
  sev = b[0];
  size_t k = 0;
  for (size_t i = 1; i < n;) {
    uint8_t ch = b[i];
    size_t len = ch < 0x80 ? 1 : (ch & 0xE0) == 0xC0 ? 2 : (ch & 0xF0) == 0xE0 ? 3 : (ch & 0xF8) == 0xF0 ? 4 : 0;
    bool ok = len && i + len <= n;
    for (size_t j = 1; ok && j < len; j++) ok = (b[i + j] & 0xC0) == 0x80;
    if (!ok) {   // kaputtes Byte: ueberspringen
      i++;
      continue;
    }
    if (len == 1 && ch < 32) {
      if (k && txt[k - 1] != ' ' && k + 1 < txt_n) txt[k++] = ' ';
    } else if (len == 1 && ch == ' ' && (!k || txt[k - 1] == ' ')) {
      // doppeltes Leerzeichen weglassen
    } else {
      if (k + len >= txt_n) break;   // passt nicht mehr ganz: lieber kuerzer als ein halbes Zeichen
      memcpy(txt + k, b + i, len);
      k += len;
    }
    i += len;
  }
  while (k && txt[k - 1] == ' ') k--;
  txt[k] = 0;
}

static void poll() {
  uint16_t t, w, f;
  bool ok_t = read_u16(s_c_target, t), ok_w = read_u16(s_c_water, w);
  uint8_t fb[4];
  size_t fn;
  bool ok_f = read_raw(s_c_fan, fb, fn, sizeof(fb)) && (fn == 1 || fn == 2);
  f = ok_f ? (fn == 2 ? fb[0] | (fb[1] << 8) : fb[0]) : 0;
  if (!ok_t || !ok_w || !ok_f) {
    if (++s_poll_fail >= 3 && s_conn != NO_CONN) {
      set_status("Box antwortet nicht – trenne");
      s_srv->disconnect(s_conn);
    }
    return;
  }
  s_poll_fail = 0;
  s_od_polled = true;
  float room = read_meas(s_c_room, false), wt = read_meas(s_c_wtemp, false), volt = read_meas(s_c_volt, true);
  uint8_t sev = 0;
  char txt[sizeof(s_fault)] = "";
  read_fault(s_c_fault_h, sev, txt, sizeof(txt));
  read_fault(s_c_fault_p, sev, txt, sizeof(txt));
  Lock l;
  auto same = [](float a, float b) { return (isnan(a) && isnan(b)) || a == b; };
  bool changed = !s_has || s_target_raw != t || s_fan != f || s_water != w || !same(s_room, room) || !same(s_wtemp, wt) ||
                 !same(s_volt, volt) || s_fault_sev != sev || strcmp(s_fault, txt);
  s_has = true;
  s_target_raw = t;
  s_fan = (uint8_t)f;
  s_water = w;
  s_room = room;
  s_wtemp = wt;
  s_volt = volt;
  if (s_fault_sev != sev || strcmp(s_fault, txt))   // nur bei Aenderung, damit Rueckmeldungen den ganzen Text zeigen
    log_w("iNet Box: Meldung Schwere %u: %s", sev, sev ? txt : "(keine)");
  s_fault_sev = sev;
  strncpy(s_fault, txt, sizeof(s_fault) - 1);
  if (t) {
    float c = raw_to_c(t);
    if (c >= 5 && c <= 30) s_want_target = (uint8_t)lroundf(c);
  }
  s_last_rx_ms = millis();
  if (changed) s_ver++;
}

// ---------------------------------------------------------------- Schreiben (mit Bestaetigung, danach zuruecklesen)
static bool do_write(const WriteReq &r) {
  NimBLERemoteCharacteristic *c = r.k == WK_TARGET ? s_c_target : r.k == WK_FAN ? s_c_fan : s_c_water;
  if (!c || s_conn == NO_CONN) return false;
  uint8_t b[2] = {(uint8_t)(r.v & 0xFF), (uint8_t)(r.v >> 8)};
  size_t n = r.k == WK_FAN ? 1 : 2;   // Geblaese: ein Byte (wie die App)
  if (!c->writeValue(b, n, true)) return false;
  uint8_t back[4];
  size_t bn;
  if (!read_raw(c, back, bn, sizeof(back)) || (bn != 1 && bn != 2)) return false;
  uint16_t v = bn == 2 ? back[0] | (back[1] << 8) : back[0];
  if (v != r.v) log_w("iNet Box: %u geschrieben, Box meldet %u", r.v, v);
  return v == r.v;
}

// ---------------------------------------------------------------- Verbindung einrichten
// Dienste der Box vollstaendig neu suchen und die Merkmale merken. true = Heizungsdienst mit Soll, Geblaese, Wasser.
// truma: mindestens ein Truma-Dienst (…-0000fe088214) vorhanden; list: alle Dienste (Fehlersuche)
static bool discover(NimBLEClient *c, bool &truma, std::string &list) {
  truma = false;
  list.clear();
  s_c_target = s_c_fan = s_c_water = s_c_room = s_c_wtemp = s_c_volt = s_c_fault_h = s_c_fault_p = nullptr;
  if (!c) return false;
  for (NimBLERemoteService *sv : c->getServices(true)) {
    std::string u = sv->getUUID().toString();
    list += u + " ";
    if (u.find("fe088214") != std::string::npos) truma = true;
  }
  NimBLERemoteService *heat = c->getService(NimBLEUUID(UUID_HEATER));
  if (heat) {
    s_c_target = heat->getCharacteristic(NimBLEUUID(UUID_TARGET));
    s_c_fan = heat->getCharacteristic(NimBLEUUID(UUID_FAN));
    s_c_water = heat->getCharacteristic(NimBLEUUID(UUID_WATER));
    s_c_fault_h = heat->getCharacteristic(NimBLEUUID(UUID_FAULT));
  }
  NimBLERemoteService *panel = c->getService(NimBLEUUID(UUID_PANEL));
  s_c_fault_p = panel ? panel->getCharacteristic(NimBLEUUID(UUID_FAULT)) : nullptr;
  NimBLERemoteService *meas = c->getService(NimBLEUUID(UUID_MEAS));
  s_c_room = meas ? meas->getCharacteristic(NimBLEUUID(UUID_M_ROOM)) : nullptr;
  s_c_wtemp = meas ? meas->getCharacteristic(NimBLEUUID(UUID_M_WATER)) : nullptr;
  s_c_volt = meas ? meas->getCharacteristic(NimBLEUUID(UUID_M_VOLT)) : nullptr;
  return s_c_target && s_c_fan && s_c_water;
}

// Fehlersuche (serieller Befehl "inetbox"): alle Truma-Merkmale der Box roh auslesen – z. B. um zu sehen, welcher
// Wert sich aendert, wenn man am CP Plus "Lueften" waehlt. Danach Dienste neu suchen (getCharacteristics(true)
// verwirft die gemerkten Merkmal-Zeiger).
static volatile bool s_dump_req = false;
static void dump_all() {
  NimBLEClient *c = s_srv->getClient(s_srv->getPeerInfoByHandle(s_conn));
  if (!c) return;
  log_printf("iNet Box: Geblaese roh %u, Soll roh %u, Wasser roh %u\n", s_fan, s_target_raw, s_water);
  for (NimBLERemoteService *sv : c->getServices(true)) {
    std::string su = sv->getUUID().toString();
    if (su.find("fe088214") == std::string::npos) continue;
    log_printf("Dienst %s\n", su.c_str());
    for (NimBLERemoteCharacteristic *ch : sv->getCharacteristics(true)) {
      char hex[3 * 20 + 1] = "";
      if (ch->canRead()) {
        NimBLEAttValue v = ch->readValue();
        size_t n = v.size() < 20 ? v.size() : 20;
        for (size_t i = 0; i < n; i++) snprintf(hex + 3 * i, 4, "%02X ", v.data()[i]);
      }
      log_printf("  %s %s%s%s: %s\n", ch->getUUID().toString().c_str(), ch->canRead() ? "r" : "-",
                 ch->canWrite() || ch->canWriteNoResponse() ? "w" : "-", ch->canNotify() ? "n" : "-",
                 ch->canRead() ? hex : "(nicht lesbar)");
    }
  }
  bool truma;
  std::string sl;
  discover(c, truma, sl);
  log_printf("iNet Box: Liste fertig\n");
}

static void drop(uint16_t h, const char *why) {
  log_w("iNet Box: %s", why);
  set_status(why);
  if (s_srv && h != NO_CONN) s_srv->disconnect(h);
}

static void setup_session(uint16_t h) {
  NimBLEConnInfo ci = s_srv->getPeerInfoByHandle(h);
  if (!ci.isEncrypted()) {
    uint32_t age = millis() - s_conn_ms;
    if (s_auth_failed) return drop(h, s_pairing ? "Kopplung abgelehnt – Bluetooth-Taste an der iNet Box drücken"
                                                : "Verschlüsselung abgelehnt – neu koppeln?");
    if (!s_sec_asked && age > SEC_DELAY_MS) {
      s_sec_asked = true;
      NimBLEDevice::startSecurity(h);
    }
    if (age > SEC_TIMEOUT_MS) return drop(h, s_pairing ? "Kopplung fehlgeschlagen – Bluetooth-Taste an der iNet Box drücken"
                                                       : "Verschlüsselung fehlgeschlagen – neu koppeln?");
    return;
  }
  NimBLEAddress id = ci.getIdAddress();
  std::string ids = id.toString();
  bool pairing = s_pairing;
  if (!pairing && ids != s_peer) {
    if (!s_conn_bonded) NimBLEDevice::deleteBond(id);   // eben erst mitgekoppelt: wieder vergessen
    return drop(h, "Fremdes Gerät abgewiesen");
  }
  set_status("Lese Dienste …");
  bool truma;
  std::string sl;
  bool heat_ok = discover(s_srv->getClient(ci), truma, sl);
  if (!heat_ok) {
    // Fehlersuche: wer hat sich verbunden, welche Dienste bietet er an (nur in diesem Fall)
    log_w("iNet Box: Gegenstelle %s (Adresse %s), Heizungsdienst fehlt (Soll %d, Gebläse %d, Wasser %d), Dienste: %s",
          ids.c_str(), ci.getAddress().toString().c_str(), s_c_target != nullptr, s_c_fan != nullptr,
          s_c_water != nullptr, sl.empty() ? "keine" : sl.c_str());
    if (!truma) {   // gar keine Truma-Dienste: fremdes Geraet
      if (pairing && !s_conn_bonded) NimBLEDevice::deleteBond(id);
      return drop(h, "Keine Truma iNet Box (keine Truma-Dienste)");
    }
    // Truma-Box ohne Heizungsdienst – meist haengt (noch) keine Heizung an ihrem LIN-Bus. Gekoppelt und verbunden
    // bleiben (sonst trennt/koppelt es im Sekundentakt); poll() sucht die Dienste jede Minute neu.
  }
  if (s_conn != h) return;   // waehrenddessen getrennt
  if (pairing) {
    {
      Lock l;
      s_paired = true;
      s_pairing = false;
      s_peer = ids;
    }
    s_prefs.begin("inetbox", false);
    s_prefs.putBool("paired", true);
    s_prefs.putString("peer", ids.c_str());
    s_prefs.end();
    log_i("iNet Box gekoppelt: %s", ids.c_str());
  }
  s_poll_fail = 0;
  s_noheat = !heat_ok;
  if (!heat_ok) s_od_polled = true;   // Bei Bedarf: nichts abzufragen, beim naechsten Mal neu suchen
  s_next_poll = heat_ok ? 0 : millis() + NOHEAT_RETRY_MS;
  s_ready = true;
  set_status(heat_ok ? "Verbunden" : "Box verbunden – keine Heizung erkannt");
}

// ---------------------------------------------------------------- Bluetooth-Task (truma.cpp)
void inetbox_ble_setup() {
  if (s_srv) return;
  // Wie iNet X/Hymer: Bonding, Just Works, Secure Connections (aeltere Boxen koppeln dann klassisch)
  NimBLEDevice::setSecurityAuth(true, false, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
  // Der GATT-Server muss vor Scan und Verbindungen stehen (NimBLE setzt ihn sonst nicht zurueck). Er kostet nur einen
  // Dienst; erreichbar ist er erst, wenn die Werbung laeuft (Protokoll eingeschaltet).
  s_srv = NimBLEDevice::createServer();
  s_srv->setCallbacks(&s_srv_cb, false);
  s_srv->advertiseOnDisconnect(false);
  NimBLEService *svc = s_srv->createService(UUID_PHONE_SVC);
  svc->createCharacteristic(UUID_PHONE_CHR, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  if (!s_srv->start()) log_e("iNet Box: GATT-Server startet nicht");
}

void inetbox_ble_loop() {
  if (!s_srv) return;
  if (!ble_proto_on(BLE_P_INETBOX)) {
    if (s_was_on) {
      s_was_on = false;
      s_pairing = false;
      adv_update(false);
      if (s_conn != NO_CONN) s_srv->disconnect(s_conn);
      set_status("Ausgeschaltet");
    }
    return;
  }
  if (!s_was_on) {
    s_was_on = true;
    set_status(s_paired ? "Warte auf iNet Box …" : "Nicht gekoppelt");
  }
  if (s_pairing && (int32_t)(millis() - s_pair_until) >= 0) {
    s_pairing = false;
    set_status(s_paired ? "Warte auf iNet Box …" : "Nicht gekoppelt");
  }
  // Bei Bedarf: nur verbinden, wenn abgefragt werden soll, die Heizungsseite offen ist oder ein Befehl wartet
  bool want = true;
  if (s_od && !s_pairing) {
    uint32_t now = millis();
    bool hold = (int32_t)(s_od_until - now) > 0 || uxQueueMessagesWaiting(s_wq) > 0;
    want = hold || (int32_t)(now - s_od_next) >= 0;
    if (s_conn == NO_CONN) {
      if (want && !s_od_try) s_od_try = now;
      if (s_od_try && !hold && now - s_od_try > OD_TRY_MS) {   // Box kommt nicht (z. B. Handy verbunden): spaeter
        s_od_try = 0;
        s_od_next = now + s_od_min * 60000UL;
        want = false;
        set_status("Bei Bedarf – Box nicht erreicht");
      }
    } else {
      s_od_try = 0;
      if (s_ready && s_od_polled && !hold) {   // abgefragt, nichts offen: Box fuer die Truma-App freigeben
        s_od_next = now + s_od_min * 60000UL;
        s_od_polled = false;
        set_status("Bei Bedarf – getrennt bis zur nächsten Abfrage");
        s_srv->disconnect(s_conn);
        return;
      }
    }
  }
  uint16_t h = s_conn;
  adv_update((s_pairing || s_paired) && h == NO_CONN && want);
  if (h == NO_CONN) {
    if (s_ready) s_ready = false;
    return;
  }
  if (s_conn_new) {
    s_conn_new = false;
    s_sec_asked = false;
    s_od_polled = false;
    set_status(s_pairing ? "Box verbunden – kopple …" : "Box verbunden – verschlüssele …");
  }
  if (!s_ready) {
    setup_session(h);
    return;
  }
  // Befehle der Oberflaeche
  WriteReq r;
  bool wrote = false;
  while (s_conn != NO_CONN && xQueueReceive(s_wq, &r, 0) == pdTRUE) {
    wrote = true;
    if (s_noheat) set_status("Box verbunden – keine Heizung erkannt");   // nichts zu schalten
    else if (!do_write(r)) set_status("Befehl wurde nicht bestätigt");
    else set_status("Verbunden");
    s_ver++;
  }
  if (wrote && !s_noheat) s_next_poll = 0;
  if (s_noheat && s_conn != NO_CONN && (int32_t)(millis() - s_next_poll) >= 0) {
    // Box ohne Heizung: Dienste neu suchen – haengt inzwischen eine Heizung dran, normal weiter
    bool truma;
    std::string sl;
    s_next_poll = millis() + NOHEAT_RETRY_MS;
    if (!discover(s_srv->getClient(s_srv->getPeerInfoByHandle(s_conn)), truma, sl)) return;
    log_i("iNet Box: Heizung jetzt erkannt");
    s_noheat = false;
    s_poll_fail = 0;
    s_next_poll = 0;
    set_status("Verbunden");
  }
  if (s_dump_req && s_conn != NO_CONN) {
    s_dump_req = false;
    dump_all();
  }
  if (s_conn != NO_CONN && (int32_t)(millis() - s_next_poll) >= 0) {
    poll();
    s_next_poll = millis() + POLL_MS;
  }
}

void inetbox_debug() {
  s_dump_req = true;
  log_printf("iNet Box: %s\n", s_ready ? "lese alle Werte der Box ..." : "nicht verbunden - Liste kommt, sobald die Box verbunden ist");
}

static void queue_write(WKind k, uint16_t v);
// Fehlersuche (serieller Befehl "inetbox fan <n>"): Geblaesewert roh schreiben, danach alles auslesen
void inetbox_debug_fan(uint16_t v) {
  log_printf("iNet Box: schreibe Geblaese %u\n", v);
  queue_write(WK_FAN, v);
  s_dump_req = true;
}

// ---------------------------------------------------------------- oeffentliche API
void inetbox_begin() {
  s_mtx = xSemaphoreCreateRecursiveMutex();
  s_wq = xQueueCreate(8, sizeof(WriteReq));
  s_prefs.begin("inetbox", true);
  s_paired = s_prefs.getBool("paired", false);
  s_peer = s_prefs.getString("peer", "").c_str();
  s_want_target = s_prefs.getUChar("tgt", 20);
  s_od = s_prefs.getBool("od", false);
  s_od_min = s_prefs.getUChar("odmin", 5);
  s_prefs.end();
  if (s_want_target < 5 || s_want_target > 30) s_want_target = 20;
  if (s_od_min < 1 || s_od_min > 120) s_od_min = 5;
  strncpy(s_status, s_paired ? "Warte auf iNet Box …" : "Nicht gekoppelt", sizeof(s_status) - 1);
}

uint32_t inetbox_version() { return s_ver; }

bool inetbox_get(TrumaHeatInfo &o) {
  o = TrumaHeatInfo();
  o.key = TRUMA_HEAT_KEY_INETBOX;
  o.source = "Truma iNet Box";
  o.mode_names[0] = "Eco";
  o.mode_names[1] = "High";
  o.mode_count = 2;
  o.water_boost = true;
  o.energy_writable = false;
  o.energy_style = HES_NONE;   // Energieart ist ueber die Box nicht bekannt
  Lock l;
  // Bei Bedarf ist die Box meist getrennt: Werte gelten bis zur uebernaechsten Abfrage als aktuell
  o.connected = s_ready || (s_od && s_has && s_last_rx_ms && millis() - s_last_rx_ms < s_od_min * 120000UL + 60000);
  o.has = s_has;
  o.heat_on = s_target_raw != 0;
  o.room_target = o.heat_on ? raw_to_c(s_target_raw) : (float)s_want_target;
  o.room_actual = s_room;
  o.heat_mode = s_fan == FAN_HIGH ? 1 : 0;
  o.running = false;           // nicht bekannt
  o.water = s_water == 0 ? TW_OFF : s_water == W_BOOST ? TW_BOOST : s_water >= W_HIGH ? TW_HOT : TW_ECO;
  o.water_actual = s_wtemp;
  o.battery_v = s_volt;
  o.error = s_fault_sev ? (s_fault_sev == 1 ? 1 : 2) : 0;
  o.age_s = s_last_rx_ms ? (int32_t)((millis() - s_last_rx_ms) / 1000) : -1;
  o.busy = uxQueueMessagesWaiting(s_wq) > 0;
  char b[sizeof(s_fault) + 32];
  if (s_ready && s_fault_sev) {
    snprintf(b, sizeof(b), s_fault_sev == 1 ? tr("Warnung %s") : tr("Störung %s"), s_fault[0] ? s_fault : "?");
    o.status = b;
  } else if (s_pairing && s_conn == NO_CONN) {
    o.status = tr("Kopplung läuft – Bluetooth-Taste an der iNet Box drücken");
  } else {
    o.status = tr(s_status);
  }
  return true;
}

static void queue_write(WKind k, uint16_t v) {
  WriteReq w{k, v};
  s_od_until = millis() + OD_HOLD_MS;   // Bei Bedarf: dafuer verbinden und danach kurz bleiben
  xQueueSend(s_wq, &w, 0);
  s_ver++;
}

void inetbox_set_heat(bool on, float t, uint8_t mode) {
  uint8_t cur, tgt;
  bool box_on;
  {
    Lock l;
    cur = s_want_target;
    box_on = !s_has || s_target_raw != 0;
  }
  // Die Box kennt nur ganze Grad: Schritte nach oben aufrunden, nach unten abrunden
  if (isnan(t)) t = cur;
  float r = t > cur ? ceilf(t) : floorf(t);
  tgt = (uint8_t)(r < 5 ? 5 : r > 30 ? 30 : r);
  if (tgt != cur) {
    {
      Lock l;
      s_want_target = tgt;
    }
    s_prefs.begin("inetbox", false);
    s_prefs.putUChar("tgt", tgt);
    s_prefs.end();
    s_ver++;
  }
  if (!on) {
    // Reihenfolge wie die App: erst Geblaese aus, dann Solltemperatur 0. Ist sie schon aus, nur die Zahl merken.
    if (box_on) {
      queue_write(WK_FAN, 0);
      queue_write(WK_TARGET, 0);
    }
    return;
  }
  queue_write(WK_FAN, mode == 1 ? FAN_HIGH : FAN_ECO);
  queue_write(WK_TARGET, (uint16_t)((tgt + 273) * 10));
}

void inetbox_set_water(TrumaWater w) {
  queue_write(WK_WATER, w == TW_OFF ? 0 : w == TW_ECO ? W_LOW : w == TW_HOT ? W_HIGH : W_BOOST);
}

void inetbox_pair_start() {
  s_pairing = true;
  s_pair_until = millis() + PAIR_MS;
  set_status("Kopplung läuft – Bluetooth-Taste an der iNet Box drücken");
}

bool inetbox_pairing() { return s_pairing; }
bool inetbox_paired() { return s_paired; }

void inetbox_disconnect() {
  // Werbung und Verbindung beendet der Bluetooth-Task in der naechsten Runde (Protokoll ist dann aus)
  s_pairing = false;
}

void inetbox_set_ondemand(bool on, uint8_t minutes) {
  if (minutes < 1 || minutes > 120) minutes = 5;
  if (on == s_od && minutes == s_od_min) return;
  if (on && !s_od) s_od_next = millis();   // gleich einmal abfragen, danach im Takt
  s_od = on;
  s_od_min = minutes;
  s_od_try = 0;
  s_prefs.begin("inetbox", false);
  s_prefs.putBool("od", on);
  s_prefs.putUChar("odmin", minutes);
  s_prefs.end();
  if (!on) set_status(s_paired ? "Warte auf iNet Box …" : "Nicht gekoppelt");
  s_ver++;
}
bool inetbox_ondemand() { return s_od; }
uint8_t inetbox_ondemand_min() { return s_od_min; }
void inetbox_demand(bool open) { s_od_until = millis() + (open ? OD_OPEN_MS : OD_HOLD_MS); }

void inetbox_forget() {
  std::string id;
  {
    Lock l;
    id = s_peer;
    s_paired = false;
    s_pairing = false;
    s_peer.clear();
    s_has = false;
    s_target_raw = 0;
    s_fault_sev = 0;
  }
  if (s_srv && s_conn != NO_CONN) s_srv->disconnect(s_conn);
  // Nur die Kopplung mit dieser Box loeschen – iNet X, Hymer, Akkus bleiben gekoppelt. Nur wenn Bluetooth laeuft
  // (sonst ist NimBLE nicht gestartet, z. B. "Bluetooth am Panel aus").
  extern bool truma_ble_ready();
  for (int i = truma_ble_ready() ? NimBLEDevice::getNumBonds() - 1 : -1; i >= 0; i--) {
    NimBLEAddress a = NimBLEDevice::getBondedAddress(i);
    if (!id.empty() && a.toString() == id) NimBLEDevice::deleteBond(a);
  }
  s_prefs.begin("inetbox", false);
  s_prefs.putBool("paired", false);
  s_prefs.remove("peer");
  s_prefs.end();
  set_status("Nicht gekoppelt");
}

#endif

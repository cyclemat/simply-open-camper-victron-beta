// RS485 am Panel – siehe rs485.h. Beta: an echter Hardware noch nicht getestet.
#include "app_config.h"
#include "rs485.h"

#if WITH_RS485
#include <Arduino.h>
#include <HardwareSerial.h>
#include <Preferences.h>
#include <algorithm>
#include <map>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_heap_caps.h"
#include "hobby.h"
#include "votronic.h"
#include "panelsat.h"
#include "i18n/i18n.h"

namespace {

const uint32_t SAT_POLL_MS = 500;        // jeder erreichbare Satellit etwa so oft
const uint32_t SAT_RETRY_MS = 10000;     // nicht erreichbare so oft
const uint32_t SAT_FIRST_MS = 250;       // Wartezeit auf das erste Zeichen einer Antwort
const uint32_t SAT_GAP_MS = 120;         // Pause zwischen zwei Zeilen einer Antwort
const uint32_t SAT_REPLY_MAX_MS = 3000;  // laengste Antwort
const uint32_t MB_TIMEOUT_MS = 200;
const uint32_t MB_POLL_MS = 2000;
const uint32_t MB_RETRY_MS = 10000;
const uint8_t MB_NEW_ADDR = 1;           // Neuanschluss-Adresse (Werkseinstellung der Platinen)
const uint8_t MB_FIRST_ADDR = 2;

SemaphoreHandle_t s_mtx = nullptr;
struct Lock {
  Lock() { xSemaphoreTakeRecursive(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGiveRecursive(s_mtx); }
};

Rs485Cfg s_cfg[RS485_BUSES];
TaskHandle_t s_task[RS485_BUSES] = {};
volatile bool s_stop[RS485_BUSES] = {};
std::string s_status[RS485_BUSES];
uint32_t s_ver = 1;
volatile uint32_t s_search_until = 0;
uint32_t s_rx_ok[RS485_BUSES] = {}, s_rx_bad[RS485_BUSES] = {}, s_timeouts[RS485_BUSES] = {};

// Satelliten
struct SatNode {
  uint32_t ok_ms = 0, next_ms = 0;
  uint8_t fails = 0;
  bool online = false;
  bool all = true;       // beim naechsten Aufruf alles anfordern (neu / war weg)
};
std::map<std::string, SatNode> s_sats;
struct SatCmd {
  std::string sat, json;
  uint8_t tries = 0;
};
std::vector<SatCmd> s_cmds;

// Modbus
struct MbDev {
  uint8_t ch = 0;        // 0 = Platz frei
  std::string name, fw;
  bool online = false;
  uint8_t fails = 0;
  uint32_t bits = 0, next_ms = 0;
};
MbDev s_mb[RS485_MB_DEVS];
struct MbCmd {
  uint8_t slot, ch;
  bool on;
};
std::vector<MbCmd> s_mbcmds;

void logf(const char *fmt, ...) {
  char b[200];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(b, sizeof(b), fmt, ap);
  va_end(ap);
  log_printf("[rs485] %s\n", b);
}

bool searching() { return s_search_until && (int32_t)(s_search_until - millis()) > 0; }

void set_status(int bus, const std::string &t) {
  Lock l;
  if (s_status[bus] != t) {
    s_status[bus] = t;
    s_ver++;
  }
}

// ---------------------------------------------------------------- Einstellungen
void key(char *out, const char *base, int n) { snprintf(out, 8, "%s%d", base, n); }

void load_cfg() {
  Preferences p;
  if (!p.begin("rs485", true)) return;
  char k[8];
  for (int b = 0; b < RS485_BUSES; b++) {
    Rs485Cfg &c = s_cfg[b];
    key(k, "on", b); c.on = p.getBool(k, false);
    key(k, "md", b); c.mode = p.getUChar(k, b == 0 ? RS485_M_SAT : RS485_M_MODBUS);
    key(k, "un", b); c.uart = p.getChar(k, 1);
    key(k, "rx", b); c.rx = p.getChar(k, -1);
    key(k, "tx", b); c.tx = p.getChar(k, -1);
    key(k, "de", b); c.de = p.getChar(k, -1);
    key(k, "bd", b); c.baud = p.getULong(k, 0);
  }
  std::string all = p.getString("sats", "").c_str();
  size_t a = 0;
  while (a < all.size()) {
    size_t e = all.find(',', a);
    if (e == std::string::npos) e = all.size();
    if (e > a) s_sats[all.substr(a, e - a)] = SatNode();
    a = e + 1;
  }
  for (int i = 0; i < RS485_MB_DEVS; i++) {
    key(k, "c", i); s_mb[i].ch = std::min<uint8_t>(RS485_MB_CH, p.getUChar(k, 0));
    key(k, "n", i); s_mb[i].name = p.getString(k, "").c_str();
    key(k, "f", i); s_mb[i].fw = p.getString(k, "").c_str();
  }
  p.end();
}

void save_cfg(int b) {
  Preferences p;
  if (!p.begin("rs485", false)) return;
  char k[8];
  const Rs485Cfg &c = s_cfg[b];
  key(k, "on", b); p.putBool(k, c.on);
  key(k, "md", b); p.putUChar(k, c.mode);
  key(k, "un", b); p.putChar(k, c.uart);
  key(k, "rx", b); p.putChar(k, c.rx);
  key(k, "tx", b); p.putChar(k, c.tx);
  key(k, "de", b); p.putChar(k, c.de);
  key(k, "bd", b); p.putULong(k, c.baud);
  p.end();
}

void save_sats() {
  std::string all;
  {
    Lock l;
    for (auto &e : s_sats) all += (all.empty() ? "" : ",") + e.first;
  }
  Preferences p;
  if (!p.begin("rs485", false)) return;
  p.putString("sats", all.c_str());
  p.end();
}

void save_mb(int i) {
  Preferences p;
  if (!p.begin("rs485", false)) return;
  char k[8];
  key(k, "c", i); p.putUChar(k, s_mb[i].ch);
  key(k, "n", i); p.putString(k, s_mb[i].name.c_str());
  key(k, "f", i); p.putString(k, s_mb[i].fw.c_str());
  p.end();
}

// ---------------------------------------------------------------- Schnittstelle
struct Port {
  HardwareSerial ser;
  int8_t de;
  Port(const Rs485Cfg &c, uint32_t baud) : ser(c.uart), de(c.de) {
    ser.setRxBufferSize(1024);
    ser.begin(baud, SERIAL_8N1, c.rx, c.tx);
    if (de >= 0) {
      pinMode(de, OUTPUT);
      digitalWrite(de, LOW);
    }
  }
  ~Port() {
    ser.end();
    if (de >= 0) pinMode(de, INPUT);
  }
  void drain() {
    while (ser.available()) ser.read();
  }
  void send(const uint8_t *d, size_t n) {
    drain();
    if (de >= 0) digitalWrite(de, HIGH);
    ser.write(d, n);
    ser.flush();   // wartet, bis alles gesendet ist – erst dann die Leitung freigeben
    if (de >= 0) digitalWrite(de, LOW);
  }
};

// ================================================================ Modus "Satelliten"
#if WITH_SATELLITES
void sat_send_json(Port &p, const JsonDocument &d) {
  std::string j;
  serializeJson(d, j);
  std::string l = sat_line_seal(j);
  p.send((const uint8_t *)l.data(), l.size());
}

// Eine gueltige Zeile eines Satelliten: uebernehmen, unbekannte Satelliten aufnehmen. Liefert die Kennung.
std::string sat_take(JsonDocument &d) {
  std::string sat = d["sat"] | "";
  if (sat.empty() || sat.rfind("Display-", 0) == 0) return "";
  bool added = false;
  {
    Lock l;
    auto it = s_sats.find(sat);
    if (it == s_sats.end()) {
      s_sats[sat] = SatNode();
      added = true;
      s_ver++;
    }
  }
  if (added) {
    logf("neuer Satellit: %s", sat.c_str());
    save_sats();
  }
  if (!(d["end"] | 0)) panelsat_rs485_feed(d.as<JsonObjectConst>());
  return sat;
}

// Zeilen lesen bis "end" von want (oder Zeitablauf). want leer = nur zuhoeren (Rundruf), window_ms lang.
// Liefert true, wenn die Antwort vollstaendig kam.
bool sat_listen(int bus, Port &p, char *line, const std::string &want, uint32_t window_ms) {
  uint32_t start = millis(), last = start;
  size_t len = 0;
  bool skip = false, any = false;
  for (;;) {
    uint32_t now = millis();
    if (want.empty()) {
      if (now - start > window_ms) return false;
    } else {
      if (now - start > SAT_REPLY_MAX_MS) return false;
      if (now - last > (any ? SAT_GAP_MS : window_ms)) return false;
    }
    if (!p.ser.available()) {
      vTaskDelay(pdMS_TO_TICKS(1));
      continue;
    }
    int ch = p.ser.read();
    if (ch < 0) continue;
    last = millis();
    any = true;
    if (ch != '\n') {
      if (len < SAT_RS485_LINE_MAX) line[len++] = (char)ch;
      else skip = true;
      continue;
    }
    size_t n = len;
    bool bad = skip;
    len = 0;
    skip = false;
    if (bad || !n) continue;
    if (!sat_line_open(line, n)) {
      s_rx_bad[bus]++;
      continue;
    }
    JsonDocument d;
    if (deserializeJson(d, line, n)) continue;
    if (d["sat"].isNull()) continue;   // eigenes Echo (Wandler ohne Echo-Unterdrueckung)
    s_rx_ok[bus]++;
    std::string sat = sat_take(d);
    if (!want.empty() && sat == want && (d["end"] | 0)) return true;
  }
}

void sat_mark(const std::string &sat, bool ok) {
  Lock l;
  auto it = s_sats.find(sat);
  if (it == s_sats.end()) return;
  SatNode &n = it->second;
  uint32_t now = millis();
  bool was = n.online;
  if (ok) {
    n.ok_ms = now ? now : 1;
    n.fails = 0;
    n.online = true;
    n.all = false;
    n.next_ms = now + SAT_POLL_MS;
  } else {
    if (n.fails < 255) n.fails++;
    if (n.fails >= 3) {
      n.online = false;
      n.all = true;
    }
    n.next_ms = now + (n.online ? SAT_POLL_MS : SAT_RETRY_MS);
  }
  if (was != n.online) {
    s_ver++;
    logf("%s: %s", sat.c_str(), n.online ? "verbunden" : "antwortet nicht mehr");
  }
}

void sat_task(void *arg) {
  int bus = (int)(intptr_t)arg;
  Rs485Cfg c;
  {
    Lock l;
    c = s_cfg[bus];
  }
  uint32_t baud = c.baud ? c.baud : SAT_RS485_BAUD;
  Port *p = new Port(c, baud);
  char *line = (char *)heap_caps_malloc(SAT_RS485_LINE_MAX + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!line) line = (char *)malloc(SAT_RS485_LINE_MAX + 1);
  logf("Bus %d Satelliten: UART%d RX %d TX %d DE %d, %lu Baud", bus + 1, c.uart, c.rx, c.tx, c.de, (unsigned long)baud);
  uint32_t start = millis(), who_ms = 0;
  {
    Lock l;
    for (auto &e : s_sats) e.second = SatNode();
  }
  while (!s_stop[bus] && line) {
    uint32_t now = millis();
    // 1. Befehle (Schalten/Dimmen) haben Vorrang; ohne Quittung bis zu dreimal
    SatCmd cmd;
    bool have = false;
    {
      Lock l;
      if (!s_cmds.empty()) {
        cmd = s_cmds.front();
        have = true;
      }
    }
    if (have) {
      JsonDocument d;
      d["to"] = cmd.sat;
      d["cmd"] = serialized(cmd.json);
      sat_send_json(*p, d);
      bool ok = sat_listen(bus, *p, line, cmd.sat, SAT_FIRST_MS);
      sat_mark(cmd.sat, ok);
      Lock l;
      if (!s_cmds.empty() && s_cmds.front().sat == cmd.sat && s_cmds.front().json == cmd.json) {
        if (ok || ++s_cmds.front().tries >= 3) s_cmds.erase(s_cmds.begin());
      }
      if (!ok) s_timeouts[bus]++;
      continue;
    }
    // 2. Rundruf: neue Satelliten (die ersten 60 s und bei offener Suche jede Sekunde, sonst alle 10 s)
    uint32_t who_every = (now - start < 60000 || searching()) ? 1000 : 10000;
    if (!who_ms || now - who_ms >= who_every) {
      who_ms = now ? now : 1;
      JsonDocument d;
      d["who"] = 1;
      sat_send_json(*p, d);
      sat_listen(bus, *p, line, "", SAT_RS485_WHO_SLOT_MS + 60);
      continue;
    }
    // 3. den Satelliten abfragen, der am laengsten faellig ist
    std::string due;
    bool all = false;
    size_t count = 0, online = 0;
    {
      Lock l;
      int32_t best = -1;
      for (auto &e : s_sats) {
        count++;
        if (e.second.online) online++;
        int32_t over = (int32_t)(now - e.second.next_ms);
        if (over >= 0 && over > best) {
          best = over;
          due = e.first;
          all = e.second.all;
        }
      }
    }
    if (!count) set_status(bus, tr("Suche Satelliten …"));
    else {
      char b[64];
      snprintf(b, sizeof(b), tr("%d von %d Satelliten verbunden"), (int)online, (int)count);
      set_status(bus, b);
    }
    if (due.empty()) {
      vTaskDelay(pdMS_TO_TICKS(10));
      continue;
    }
    JsonDocument d;
    d["to"] = due;
    d["poll"] = 1;
    if (all) d["all"] = 1;
    sat_send_json(*p, d);
    bool ok = sat_listen(bus, *p, line, due, SAT_FIRST_MS);
    if (!ok) s_timeouts[bus]++;
    sat_mark(due, ok);
  }
  free(line);
  delete p;
  {
    Lock l;
    for (auto &e : s_sats) e.second.online = false;
    s_cmds.clear();
    s_ver++;
  }
  set_status(bus, "");
  s_task[bus] = nullptr;
  vTaskDelete(nullptr);
}
#endif   // WITH_SATELLITES

// ================================================================ Modus "Modbus RTU" (Waveshare-Relaisplatinen)
void put_crc(uint8_t *d, size_t n) {
  uint16_t c = sat_crc16_modbus(d, n);
  d[n] = c & 0xFF;
  d[n + 1] = c >> 8;
}

bool s_mb_echo = false;   // der Wandler gibt das Gesendete zurueck (bei Lesebefehlen gelernt)

// Anfrage senden, Antwort lesen. Liefert die Laenge der Antwort in out (ab Adresse, ohne Echo),
// 0 = keine Antwort, -1 = Ausnahme-Antwort (Geraet lehnt ab), -2 = Daten, aber ungueltig (Kollision/Stoerung)
int mb_txn(int bus, Port &p, const uint8_t *body, size_t n, uint8_t *out, size_t cap) {
  uint8_t req[16];
  if (n + 2 > sizeof(req)) return 0;
  memcpy(req, body, n);
  put_crc(req, n);
  n += 2;
  bool same_reply = req[1] == 0x05 || req[1] == 0x06;   // Antwort = Anfrage: nicht vom Echo zu unterscheiden
  p.send(req, n);
  uint8_t buf[96];
  size_t len = 0;
  uint32_t start = millis();
  while (millis() - start < MB_TIMEOUT_MS) {
    while (p.ser.available() && len < sizeof(buf)) buf[len++] = (uint8_t)p.ser.read();
    size_t off = 0;
    bool echo = len >= n && !memcmp(buf, req, n);
    if (echo && (!same_reply || s_mb_echo)) off = n;
    if (same_reply && s_mb_echo && len < 2 * n) {   // erst das Echo da: weiter auf die Antwort warten
      vTaskDelay(pdMS_TO_TICKS(2));
      continue;
    }
    if (len >= off + 5) {
      const uint8_t *r = buf + off;
      size_t want = (r[1] & 0x80) ? 5 : (r[1] == 0x01 || r[1] == 0x02 || r[1] == 0x03 || r[1] == 0x04) ? (size_t)r[2] + 5 : 8;
      if (len >= off + want) {
        bool ok = sat_crc16_modbus(r, want - 2) == (uint16_t)(r[want - 2] | r[want - 1] << 8) &&
                  (req[0] == 0 || r[0] == req[0]) && (r[1] & 0x7F) == req[1];
        if (!ok) {
          s_rx_bad[bus]++;
          return -2;
        }
        if (!same_reply) s_mb_echo = echo;
        s_rx_ok[bus]++;
        if (r[1] & 0x80) return -1;
        if (want > cap) return 0;
        memcpy(out, r, want);
        return (int)want;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(2));
  }
  size_t own = (len >= n && !memcmp(buf, req, n)) ? n : 0;   // nur das eigene Echo, keine Antwort
  if (own && !same_reply) s_mb_echo = true;
  if (len > own && !(same_reply && !s_mb_echo && own)) {
    s_rx_bad[bus]++;
    return -2;
  }
  s_timeouts[bus]++;
  return 0;
}

// Softwareversion (Register 0x8000): >0 = Version * 100, 0 = keine Antwort, <0 = gestoert
int mb_version(int bus, Port &p, uint8_t addr) {
  uint8_t q[] = {addr, 0x03, 0x80, 0x00, 0x00, 0x01}, r[16];
  int n = mb_txn(bus, p, q, sizeof(q), r, sizeof(r));
  if (n == -2) return -2;
  if (n < 7 || r[2] != 2) return n == -1 ? -1 : 0;
  int v = r[3] << 8 | r[4];
  return v ? v : 1;
}

// Relaiszustaende lesen (Funktion 01): true = Antwort gueltig
bool mb_read(int bus, Port &p, uint8_t addr, uint8_t qty, uint32_t &bits) {
  uint8_t q[] = {addr, 0x01, 0x00, 0x00, 0x00, qty}, r[16];
  int n = mb_txn(bus, p, q, sizeof(q), r, sizeof(r));
  if (n < 6 || r[2] < (qty + 7) / 8) return false;
  bits = 0;
  for (int i = 0; i < r[2] && i < 4; i++) bits |= (uint32_t)r[3 + i] << (8 * i);
  if (qty < 32) bits &= (1UL << qty) - 1;
  return true;
}

int mb_free_slot() {
  for (int i = 0; i < RS485_MB_DEVS; i++)
    if (!s_mb[i].ch) return i;
  return -1;
}

std::string mb_fw_text(int v) {
  char b[16];
  snprintf(b, sizeof(b), "V%d.%02d", v / 100, v % 100);
  return b;
}

// Kanalzahl durch Probieren: die groesste Zahl, die die Platine ohne Fehlermeldung liest
uint8_t mb_probe_channels(int bus, Port &p, uint8_t addr) {
  static const uint8_t TRY[] = {32, 16, 8, 4, 2, 1};
  for (uint8_t q : TRY) {
    uint32_t bits;
    if (mb_read(bus, p, addr, q, bits)) return q;
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  return 0;
}

void mb_adopt(int slot, uint8_t ch, int ver) {
  bool fresh;
  {
    Lock l;
    MbDev &d = s_mb[slot];
    fresh = !d.ch;
    d.ch = ch;
    if (d.name.empty()) {
      char b[40];
      snprintf(b, sizeof(b), tr("Relaisplatine %d"), slot + 1);
      d.name = b;
    }
    d.fw = ver > 1 ? mb_fw_text(ver) : "";
    d.online = true;
    d.fails = 0;
    d.next_ms = millis();
    s_ver++;
  }
  save_mb(slot);
  if (fresh) logf("neue Relaisplatine: Adresse %d, %d Kanaele", slot + MB_FIRST_ADDR, ch);
}

// Neuanschluss: antwortet etwas auf Adresse 1, bekommt es die naechste freie Adresse
void mb_probe_new(int bus, Port &p, uint8_t &collisions) {
  int ver = mb_version(bus, p, MB_NEW_ADDR);
  if (ver == -2) {
    if (++collisions >= 3) set_status(bus, tr("Gestörte Antwort auf Adresse 1 – bitte nur EIN neues Gerät anstecken"));
    return;
  }
  collisions = 0;
  if (ver <= 0) return;
  uint8_t ch = mb_probe_channels(bus, p, MB_NEW_ADDR);
  if (!ch) return;
  int slot;
  {
    Lock l;
    slot = mb_free_slot();
  }
  if (slot < 0) {
    set_status(bus, tr("Neues Gerät gefunden, aber alle Plätze sind belegt"));
    return;
  }
  uint8_t addr = slot + MB_FIRST_ADDR;
  uint8_t q[] = {MB_NEW_ADDR, 0x06, 0x40, 0x00, 0x00, addr}, r[16];
  mb_txn(bus, p, q, sizeof(q), r, sizeof(r));
  for (int i = 0; i < 4; i++) {   // pruefen, ob die Platine unter der neuen Adresse antwortet
    vTaskDelay(pdMS_TO_TICKS(100));
    int v2 = mb_version(bus, p, addr);
    if (v2 > 0) {
      mb_adopt(slot, ch, v2);
      return;
    }
  }
  set_status(bus, tr("Neues Gerät gefunden, die Adresse ließ sich aber nicht umstellen"));
}

void mb_task(void *arg) {
  int bus = (int)(intptr_t)arg;
  Rs485Cfg c;
  {
    Lock l;
    c = s_cfg[bus];
  }
  uint32_t baud = c.baud ? c.baud : 9600;
  Port *p = new Port(c, baud);
  logf("Bus %d Modbus: UART%d RX %d TX %d DE %d, %lu Baud", bus + 1, c.uart, c.rx, c.tx, c.de, (unsigned long)baud);
  uint32_t probe_ms = 0, scan_ms = 0;
  uint8_t collisions = 0, scan_slot = 0;
  s_mb_echo = false;
  while (!s_stop[bus]) {
    uint32_t now = millis();
    // 1. Schaltbefehle: schreiben, dann die Zustaende zur Kontrolle zuruecklesen
    MbCmd cmd;
    bool have = false;
    {
      Lock l;
      if (!s_mbcmds.empty()) {
        cmd = s_mbcmds.front();
        s_mbcmds.erase(s_mbcmds.begin());
        have = true;
      }
    }
    if (have) {
      uint8_t addr = cmd.slot + MB_FIRST_ADDR, qty;
      {
        Lock l;
        qty = s_mb[cmd.slot].ch;
      }
      uint8_t q[] = {addr, 0x05, 0x00, cmd.ch, (uint8_t)(cmd.on ? 0xFF : 0x00), 0x00}, r[16];
      for (int t = 0; t < 3; t++) {
        mb_txn(bus, *p, q, sizeof(q), r, sizeof(r));
        uint32_t bits;
        if (qty && mb_read(bus, *p, addr, qty, bits)) {
          Lock l;
          s_mb[cmd.slot].bits = bits;
          s_mb[cmd.slot].online = true;
          s_mb[cmd.slot].fails = 0;
          s_mb[cmd.slot].next_ms = millis() + MB_POLL_MS;
          s_ver++;
          if (((bits >> cmd.ch) & 1) == (cmd.on ? 1u : 0u)) break;
        }
        vTaskDelay(pdMS_TO_TICKS(30));
      }
      continue;
    }
    // 2. Neuanschluss auf Adresse 1 (bei offener Suche oefter)
    if (!probe_ms || now - probe_ms >= (searching() ? 700u : 3000u)) {
      probe_ms = now ? now : 1;
      mb_probe_new(bus, *p, collisions);
      continue;
    }
    // 3. bei offener Suche: Platinen wiederfinden, die schon eine Adresse haben, dem Panel aber fehlen
    if (searching() && now - scan_ms >= 400) {
      scan_ms = now;
      int slot = scan_slot;
      scan_slot = (scan_slot + 1) % RS485_MB_DEVS;
      bool known;
      {
        Lock l;
        known = s_mb[slot].ch != 0;
      }
      if (!known) {
        int ver = mb_version(bus, *p, slot + MB_FIRST_ADDR);
        if (ver > 0) {
          uint8_t ch = mb_probe_channels(bus, *p, slot + MB_FIRST_ADDR);
          if (ch) mb_adopt(slot, ch, ver);
        }
        continue;
      }
    }
    // 4. bekannte Platinen reihum lesen
    int due = -1;
    size_t count = 0, online = 0;
    uint8_t qty = 0;
    {
      Lock l;
      for (int i = 0; i < RS485_MB_DEVS; i++) {
        if (!s_mb[i].ch) continue;
        count++;
        if (s_mb[i].online) online++;
        if (due < 0 && (int32_t)(now - s_mb[i].next_ms) >= 0) {
          due = i;
          qty = s_mb[i].ch;
        }
      }
    }
    if (collisions < 3) {
      if (!count) set_status(bus, tr("Warte auf eine neue Relaisplatine (Adresse 1) …"));
      else {
        char b[64];
        snprintf(b, sizeof(b), tr("%d von %d Geräten verbunden"), (int)online, (int)count);
        set_status(bus, b);
      }
    }
    if (due < 0) {
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    uint32_t bits = 0;
    bool ok = mb_read(bus, *p, due + MB_FIRST_ADDR, qty, bits);
    Lock l;
    MbDev &d = s_mb[due];
    bool was = d.online;
    uint32_t old = d.bits;
    if (ok) {
      d.bits = bits;
      d.online = true;
      d.fails = 0;
    } else if (d.fails < 255 && ++d.fails >= 3) {
      d.online = false;
    }
    d.next_ms = millis() + (d.online ? MB_POLL_MS : MB_RETRY_MS);
    if (was != d.online || old != d.bits) s_ver++;
  }
  delete p;
  {
    Lock l;
    for (auto &d : s_mb) d.online = false;
    s_mbcmds.clear();
    s_ver++;
  }
  set_status(bus, "");
  s_task[bus] = nullptr;
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------- starten / stoppen
void bus_stop(int bus) {
  if (!s_task[bus]) return;
  s_stop[bus] = true;
  for (int i = 0; i < 250 && s_task[bus]; i++) vTaskDelay(pdMS_TO_TICKS(20));
}

void bus_apply(int bus) {
  bus_stop(bus);
  Rs485Cfg c, other;
  {
    Lock l;
    c = s_cfg[bus];
    other = s_cfg[1 - bus];
  }
  if (!c.on) {
    set_status(bus, "");
    return;
  }
  if (c.rx < 0 || c.tx < 0 || c.uart < 1 || c.uart >= rs485_uart_count()) {
    set_status(bus, tr("Schnittstelle, RX- und TX-Pin einstellen"));
    return;
  }
  if (other.on && s_task[1 - bus]) {
    if (other.mode == c.mode) {
      set_status(bus, tr("Dieser Modus läuft schon auf dem anderen Bus"));
      return;
    }
    if (other.uart == c.uart) {
      set_status(bus, tr("Diese Schnittstelle nutzt schon der andere Bus"));
      return;
    }
  }
  if ((hobby_cfg().uart_on && hobby_cfg().uart == c.uart) || (votronic_cfg().uart_on && votronic_cfg().uart == c.uart)) {
    set_status(bus, tr("Diese Schnittstelle ist schon belegt (Hobby oder Votronic)"));
    return;
  }
  s_stop[bus] = false;
  s_rx_ok[bus] = s_rx_bad[bus] = s_timeouts[bus] = 0;
  if (c.mode == RS485_M_MODBUS) {
    xTaskCreatePinnedToCore(mb_task, "rs485mb", 4096, (void *)(intptr_t)bus, 2, &s_task[bus], 1);
  } else {
#if WITH_SATELLITES
    xTaskCreatePinnedToCore(sat_task, "rs485sat", 6144, (void *)(intptr_t)bus, 2, &s_task[bus], 1);
#else
    set_status(bus, tr("Satelliten sind in dieser Firmware nicht enthalten"));
#endif
  }
}

}  // namespace

// ---------------------------------------------------------------- oeffentlich
void rs485_begin() {
  s_mtx = xSemaphoreCreateRecursiveMutex();
  load_cfg();
  for (int b = 0; b < RS485_BUSES; b++) bus_apply(b);
}

Rs485Cfg rs485_cfg(int bus) {
  if (!s_mtx || bus < 0 || bus >= RS485_BUSES) return Rs485Cfg();
  Lock l;
  return s_cfg[bus];
}

void rs485_set_cfg(int bus, const Rs485Cfg &c) {
  if (!s_mtx || bus < 0 || bus >= RS485_BUSES) return;
  {
    Lock l;
    const Rs485Cfg &o = s_cfg[bus];
    if (o.on == c.on && o.mode == c.mode && o.uart == c.uart && o.rx == c.rx && o.tx == c.tx && o.de == c.de && o.baud == c.baud)
      return;
    s_cfg[bus] = c;
    if (s_cfg[bus].mode > RS485_M_MODBUS) s_cfg[bus].mode = RS485_M_SAT;
    s_ver++;
  }
  save_cfg(bus);
  bus_apply(bus);
}

std::string rs485_status(int bus) {
  if (!s_mtx || bus < 0 || bus >= RS485_BUSES) return "";
  Lock l;
  if (!s_cfg[bus].on) return tr("Aus");
  return s_status[bus];
}

int rs485_uart_count() { return SOC_UART_HP_NUM; }

uint32_t rs485_version() {
  if (!s_mtx) return 0;
  Lock l;
  return s_ver;
}

bool rs485_active() {
  if (!s_mtx) return false;
  for (int b = 0; b < RS485_BUSES; b++)
    if (s_task[b]) return true;
  return false;
}

void rs485_search(uint32_t ms) {
  uint32_t until = millis() + ms;
  s_search_until = until ? until : 1;
}

void rs485_print_debug() {
  if (!s_mtx) return;
  Lock l;
  for (int b = 0; b < RS485_BUSES; b++) {
    const Rs485Cfg &c = s_cfg[b];
    log_printf("RS485 Bus %d: %s, Modus %s, UART%d RX %d TX %d DE %d, Baud %lu, Task %s\n", b + 1, c.on ? "an" : "aus",
               c.mode == RS485_M_MODBUS ? "Modbus" : "Satelliten", c.uart, c.rx, c.tx, c.de, (unsigned long)c.baud,
               s_task[b] ? "laeuft" : "-");
    log_printf("  Status: %s | gueltig %lu, ungueltig %lu, ohne Antwort %lu\n", s_status[b].c_str(), (unsigned long)s_rx_ok[b],
               (unsigned long)s_rx_bad[b], (unsigned long)s_timeouts[b]);
  }
  uint32_t now = millis();
  for (auto &e : s_sats)
    log_printf("  Satellit %s: %s, zuletzt vor %ld s, Aussetzer %u\n", e.first.c_str(), e.second.online ? "verbunden" : "weg",
               e.second.ok_ms ? (long)((now - e.second.ok_ms) / 1000) : -1L, e.second.fails);
  for (int i = 0; i < RS485_MB_DEVS; i++)
    if (s_mb[i].ch)
      log_printf("  Modbus Adresse %d: %s (%s), %d Kanaele, %s, Relais %08lx\n", i + MB_FIRST_ADDR, s_mb[i].name.c_str(),
                 s_mb[i].fw.c_str(), s_mb[i].ch, s_mb[i].online ? "verbunden" : "weg", (unsigned long)s_mb[i].bits);
  log_printf("  Wandler-Echo: %s\n", s_mb_echo ? "ja" : "nein");
}

// ---------------------------------------------------------------- Satelliten
std::vector<Rs485Sat> rs485_sats() {
  std::vector<Rs485Sat> r;
  if (!s_mtx) return r;
  Lock l;
  uint32_t now = millis();
  for (auto &e : s_sats) {
    Rs485Sat s;
    s.id = e.first;
    s.online = e.second.online;
    s.age_s = e.second.ok_ms ? (int32_t)((now - e.second.ok_ms) / 1000) : -1;
    r.push_back(s);
  }
  return r;
}

bool rs485_sat_online(const std::string &sat) {
  if (!s_mtx) return false;
  Lock l;
  auto it = s_sats.find(sat);
  return it != s_sats.end() && it->second.online;
}

bool rs485_sat_cmd(const std::string &sat, const std::string &cmd_json) {
  if (!s_mtx) return false;
  Lock l;
  auto it = s_sats.find(sat);
  if (it == s_sats.end() || !it->second.online) return false;
  // derselbe Schalter nochmal (z. B. Schieberegler): den wartenden Befehl ersetzen statt anzuhaengen
  for (size_t i = 1; i < s_cmds.size(); i++)
    if (s_cmds[i].sat == sat && s_cmds[i].json.compare(0, 24, cmd_json, 0, 24) == 0) {
      s_cmds[i].json = cmd_json;
      s_cmds[i].tries = 0;
      return true;
    }
  if (s_cmds.size() >= 16) return false;
  SatCmd c;
  c.sat = sat;
  c.json = cmd_json;
  s_cmds.push_back(c);
  return true;
}

void rs485_sat_forget(const std::string &sat) {
  if (!s_mtx) return;
  {
    Lock l;
    if (!s_sats.erase(sat)) return;
    s_ver++;
  }
  save_sats();
}

// ---------------------------------------------------------------- Modbus
std::vector<Rs485Dev> rs485_devices() {
  std::vector<Rs485Dev> r;
  if (!s_mtx) return r;
  Lock l;
  for (int i = 0; i < RS485_MB_DEVS; i++) {
    if (!s_mb[i].ch) continue;
    Rs485Dev d;
    d.slot = i;
    d.addr = i + MB_FIRST_ADDR;
    d.channels = s_mb[i].ch;
    d.name = s_mb[i].name;
    d.fw = s_mb[i].fw;
    d.online = s_mb[i].online;
    d.bits = s_mb[i].bits;
    r.push_back(d);
  }
  return r;
}

void rs485_dev_rename(uint8_t slot, const std::string &name) {
  if (!s_mtx || slot >= RS485_MB_DEVS) return;
  {
    Lock l;
    if (!s_mb[slot].ch || name.empty()) return;
    s_mb[slot].name = name.substr(0, 32);
    s_ver++;
  }
  save_mb(slot);
}

void rs485_dev_forget(uint8_t slot) {
  if (!s_mtx || slot >= RS485_MB_DEVS) return;
  {
    Lock l;
    s_mb[slot] = MbDev();
    s_ver++;
  }
  save_mb(slot);
}

std::vector<SatPoint> rs485_points() {
  std::vector<SatPoint> r;
  if (!s_mtx) return r;
  Lock l;
  for (int i = 0; i < RS485_MB_DEVS; i++) {
    const MbDev &d = s_mb[i];
    for (int c = 0; c < d.ch; c++) {
      SatPoint p;
      p.kind = SP_SWITCH;
      p.idx = (uint8_t)(i * RS485_MB_CH + c + 1);
      p.id = sat_point_id(SP_SWITCH, p.idx);
      p.name = d.name + " " + std::to_string(c + 1);
      p.cls = SC_BINARY;
      p.ok = d.online;
      p.on = (d.bits >> c) & 1;
      p.value = p.on ? 1 : 0;
      p.age_s = 0;
      if (!d.online) p.status = tr(TXT_SAT_OFFLINE);
      r.push_back(p);
    }
  }
  return r;
}

std::string rs485_point_device(uint8_t idx) {
  if (!s_mtx || idx < 1) return "";
  int slot = (idx - 1) / RS485_MB_CH;
  if (slot >= RS485_MB_DEVS) return "";
  Lock l;
  return s_mb[slot].name;
}

bool rs485_switch(uint8_t idx, bool on, std::string *err) {
  int slot = idx ? (idx - 1) / RS485_MB_CH : RS485_MB_DEVS, ch = idx ? (idx - 1) % RS485_MB_CH : 0;
  if (!s_mtx || slot >= RS485_MB_DEVS) {
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  Lock l;
  MbDev &d = s_mb[slot];
  if (ch >= d.ch) {
    if (err) *err = tr("Schalter nicht gefunden.");
    return false;
  }
  if (!d.online || s_mbcmds.size() >= 32) {
    if (err) *err = tr("Die Relaisplatine ist gerade nicht erreichbar.");
    return false;
  }
  MbCmd c = {(uint8_t)slot, (uint8_t)ch, on};
  s_mbcmds.push_back(c);
  d.bits = on ? (d.bits | (1UL << ch)) : (d.bits & ~(1UL << ch));   // sofort anzeigen, die Platine bestaetigt
  d.next_ms = millis() + MB_POLL_MS;
  s_ver++;
  return true;
}

#endif   // WITH_RS485

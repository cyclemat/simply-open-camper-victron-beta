// Akkus, die sich als "BT-Battery" melden (PowerBoozt, Wattstunde Nova, Caratec): Rahmen lesen und auswerten.
// Ohne Arduino/NimBLE, damit sich der Teil am PC testen laesst (tools/test_btbat.cpp).
//
// Dienst FFF0, Antworten auf FFF1, Anfrage ":015150000EFE~" an FFF1 oder FFF2 (je nach Funkmodul).
// Antwort ":" + Hex-Text + "~", dazwischen koennen Nullbytes und davor "AT\r\n" des Funkmoduls stehen. Als Bytes:
//   [0..1] 01 54 · [3] Schluessel · [12] 16 Zellen je 2 (mV) · [44] Zustand 2 · [48] 4 Temperaturen je 1 (-40 °C) ·
//   [54] Strom 4 (mA, Bit 31 = entladen) · [62] Spannung 2 (mV) · [67] Zyklen 2 · [69] Ladestand · [70] Nennkap. 4 (mAh)
// Alle Bytes sind mit dem Schluesselbyte [3] XOR-verknuepft. Beim PowerBoozt ist es 0, also Klartext.
// Die Pruefsumme stimmt bei Nova nicht und wird deshalb nicht geprueft, dafuer die Werte auf Plausibilitaet.
// Protokollwissen aus aiobmsble (pwrboozt_bms, ws_nova_bms; Apache-2.0), eigene Umsetzung.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

struct BtBatValues {
  std::vector<uint16_t> cells;   // mV
  float volt = 0, amp = 0;       // amp < 0 = entladen
  float temp = 0;                // Mittel der Fuehler
  bool has_temp = false;
  int soc = 0, cycles = 0, cap_ah = 0;
  uint16_t state = 0;            // roh, z. B. F000 Ruhe, F001 laden, F002 entladen
  uint32_t alarms = 0;           // Schutzbits 2..11 des Zustands
};

static const char BTBAT_REQ[] = ":015150000EFE~";

static inline int btbat_nib(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

// Ersten vollstaendigen Datenrahmen suchen; out = entschluesselte Bytes ohne ':' und '~'
static inline bool btbat_frame(const std::string &rx, std::string &out) {
  for (size_t a = rx.find(':'); a != std::string::npos; a = rx.find(':', a + 1)) {
    size_t e = rx.find('~', a);
    if (e == std::string::npos) return false;
    std::string p;
    int hi = -1;
    bool good = true;
    for (size_t i = a + 1; i < e && good; i++) {
      if (!rx[i]) continue;   // Fuellbytes
      int n = btbat_nib(rx[i]);
      if (n < 0) good = false;
      else if (hi < 0) hi = n;
      else {
        p += (char)(hi << 4 | n);
        hi = -1;
      }
    }
    if (!good || hi >= 0 || p.size() < 75) continue;   // 74 Byte Werte + Pruefsumme
    uint8_t key = (uint8_t)p[3];
    for (auto &ch : p) ch = (char)((uint8_t)ch ^ key);
    if ((uint8_t)p[0] != 0x01 || (uint8_t)p[1] != 0x54) continue;
    out = p;
    return true;
  }
  return false;
}

static inline bool btbat_parse(const std::string &d, BtBatValues &r) {
  if (d.size() < 75) return false;
  auto u = [&](size_t o, int n) -> uint32_t {
    uint32_t x = 0;
    for (int i = 0; i < n; i++) x = x << 8 | (uint8_t)d[o + i];
    return x;
  };
  r = BtBatValues();
  for (int k = 0; k < 16; k++) {
    uint32_t mv = u(12 + 2 * k, 2);
    if (mv > 1000 && mv < 5000) r.cells.push_back((uint16_t)mv);
  }
  r.state = (uint16_t)u(44, 2);
  r.alarms = r.state & 0x0FFC;
  int sum = 0, cnt = 0;
  for (int k = 0; k < 4; k++) {
    int t = (int)u(48 + k, 1);
    if (!t) continue;   // kein Fuehler
    sum += t - 40;
    cnt++;
  }
  r.has_temp = cnt > 0;
  if (cnt) r.temp = (float)sum / cnt;
  uint32_t c = u(54, 4);
  r.amp = (c & 0x7FFFFFFFu) / 1000.0f * ((c & 0x80000000u) ? -1.0f : 1.0f);
  r.volt = u(62, 2) / 1000.0f;
  r.cycles = (int)u(67, 2);
  r.soc = (int)u(69, 1);
  r.cap_ah = (int)((u(70, 4) + 500) / 1000);
  return r.volt > 5 && r.volt < 70 && r.soc <= 100 && r.amp > -2000 && r.amp < 2000;
}

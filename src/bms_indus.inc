// Thetford iNDUS (Sanitaersystem: Toilette, Grau-/Schwarzwassertank, Dosierung, optional Frischwasser) per Bluetooth –
// eingebunden in bms.cpp. BETA, UNGETESTET (kein Geraet zum Testen).
// Protokoll aus der Thetford-App rekonstruiert: docs/protokolle/thetford_indus_ble.md – eigene Umsetzung.
// Dienst a6b80001-…, Schreiben …0002, Notify …0003. Klartext-Rahmen "[<Base><Aktion>,<n>,<item>…]", ohne Pruefsumme,
// ohne Anmeldung. GET = "[<B>3,1,<item>]", Antwort "[<B>5,<n>,<item>,<wert>,<fehler>]".
// NUR LESEN: Fuellstaende, Kartuschen, Meldung, Spannung, Temperatur. Service-Parameter (Base 2: PWM, Stroeme,
// Kalibrierung), Aktionen (Base 8) und das Firmware-Update werden nie gesendet.
// Kurz verbinden, lesen, trennen – alle INDUS_POLL_MS, damit die Thetford-App dazwischen verbinden kann.
#if BMS_INDUS_ON

static bool indus_connect(Bat &b, NimBLEClient *c) {
  NimBLERemoteService *s = c->getService(NimBLEUUID(IN_SERVICE));
  NimBLERemoteCharacteristic *wr = s ? s->getCharacteristic(NimBLEUUID(IN_WRITE)) : nullptr;
  NimBLERemoteCharacteristic *nt = s ? s->getCharacteristic(NimBLEUUID(IN_NOTIFY)) : nullptr;
  if (!wr || !nt) {
    logf("%s: iNDUS-Dienst bzw. Kanaele fehlen – kein iNDUS?", b.name.c_str());
    return false;
  }
  std::string mac = b.mac;
  if (!nt->subscribe(true, [mac](NimBLERemoteCharacteristic *, uint8_t *d, size_t n, bool) { pq_rx(mac, d, n); }, true)) {
    logf("%s: Notify nicht abonnierbar", b.name.c_str());
    return false;
  }
  b.wr = wr;
  b.wr_resp = wr->canWrite();
  b.next_poll = millis() + 300;
  if (b.model_text.empty()) b.model_text = bms_model_text(b.model);
  if (!b.has) logf("%s: verbunden (iNDUS)", b.name.c_str());
  return true;
}

// Antwort auf base/item im Empfangspuffer: 1 = Wert, -1 = Geraet meldet Fehler (Wert nicht verfuegbar), 0 = noch keine
static int in_find(const std::string &rx, int base, int item, long &val) {
  size_t i = 0;
  while ((i = rx.find('[', i)) != std::string::npos) {
    size_t e = rx.find(']', i);
    if (e == std::string::npos) break;
    std::string f = rx.substr(i + 1, e - i - 1);
    i = e + 1;
    int b = -1, a = -1, n = 0, it = -1, err = 0;
    long v = 0;
    if (sscanf(f.c_str(), "%1d%1d,%d,%d,%ld,%d", &b, &a, &n, &it, &v, &err) < 5) continue;
    if (b != base || a != 5 || it != item) continue;
    val = v;
    return err == 0 ? 1 : -1;
  }
  return 0;
}

// Einen Wert lesen ("[<B>3,1,<item>]"); false = keine Antwort bzw. nicht verfuegbar
static bool in_get(const std::string &mac, NimBLERemoteCharacteristic *wr, int base, int item, long &val,
                   uint32_t ms = 1500) {
  char q[24];
  int n = snprintf(q, sizeof(q), "[%d3,1,%d]", base, item);
  bool resp;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    b->rx.clear();
    resp = b->wr_resp;
  }
  if (!pq_write(wr, (const uint8_t *)q, n, resp)) return false;
  uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    delay(30);
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    int r = in_find(b->rx, base, item, val);
    if (r) return r > 0;
  }
  Lock l;
  Bat *b = find_mac(mac);
  pq_note((const uint8_t *)q, n, true, b ? b->rx : std::string());
  return false;
}

static int in_pct(long v) { return v < 0 ? -1 : v > 100 ? 100 : (int)v; }

// full = auch die seltenen Werte (Ausstattung, Tankgroessen, Schwellen) – beim ersten Mal und jede 3. Abfrage
static bool indus_poll(const std::string &mac, NimBLERemoteCharacteristic *wr, bool full) {
  IndusVals x;
  {
    Lock l;
    Bat *b = find_mac(mac);
    if (!b) return false;
    x = b->in;   // Ausstattung/Schwellen vom letzten Mal behalten
  }
  long v;
  // Schwarzwasser zuerst – antwortet das Geraet darauf nicht, ist die Abfrage gescheitert
  if (!in_get(mac, wr, 3, 7, v)) return false;
  x.lvl[0] = in_pct(v);
  long gs = -1;
  in_get(mac, wr, 3, 4, gs);   // Sensorstatus Grauwasser: die App zeigt den Tank nur bei < 3
  x.lvl[1] = (gs < 0 || gs < 3) && in_get(mac, wr, 3, 5, v) ? in_pct(v) : -1;
  x.err = in_get(mac, wr, 3, 65, v) ? (int32_t)v : 0;
  x.volt = in_get(mac, wr, 3, 8, v) ? v / 1000.0f : NAN;
  x.temp = in_get(mac, wr, 3, 9, v) ? v / 10.0f : NAN;
  if (full) {
    x.fw = in_get(mac, wr, 4, 50, v) ? (int8_t)(v == 1) : (int8_t)0;
    x.crtu = in_get(mac, wr, 3, 1, v) ? (int8_t)(v != 0) : (int8_t)0;
    x.vol[0] = in_get(mac, wr, 4, 7, v) ? (int)v : -1;    // Tankvolumen Schwarz-/Grauwasser (vermutl. Liter)
    x.vol[1] = in_get(mac, wr, 4, 4, v) ? (int)v : -1;
    x.full[0] = in_get(mac, wr, 4, 9, v) ? in_pct(v) : -1;   // "voll"-Schwellen in %
    x.full[1] = in_get(mac, wr, 4, 6, v) ? in_pct(v) : -1;
    x.warn[0] = in_get(mac, wr, 4, 8, v) ? in_pct(v) : -1;   // Warnschwellen in %
    x.warn[1] = in_get(mac, wr, 4, 5, v) ? in_pct(v) : -1;
  }
  x.lvl[2] = x.fw == 1 && in_get(mac, wr, 3, 78, v) ? in_pct(v) : -1;
  if (x.crtu == 1) {   // Kartuschen A/B/C: eingesetzt? Fuellstand
    static const int PRES[3] = {41, 48, 55}, LVL[3] = {42, 49, 56};
    for (int k = 0; k < 3; k++)
      x.cart[k] = in_get(mac, wr, 3, PRES[k], v) && v ? (in_get(mac, wr, 3, LVL[k], v) ? (int)v : -2) : -1;
  } else {
    for (int &c : x.cart) c = -1;
  }
  Lock l;
  Bat *b = find_mac(mac);
  if (!b) return false;
  if (!b->has || x.err != b->in.err)
    logf("%s: Schwarz %d %%, Grau %d %%, Frisch %d %%, Meldung %ld, %.1f V", b->name.c_str(), x.lvl[0], x.lvl[1], x.lvl[2],
         (long)x.err, x.volt);
  b->in = x;
  b->volt = x.volt;
  b->temp = x.temp;
  return true;
}
#endif

// Meldung (ERROR_WARNING_1, 7-stellig) als kurzer Text; level: 0 Info/keine, 1 Warnung/Fehler. "" = keine Meldung.
// Texte nach den Meldungen der Thetford-App, gekuerzt.
std::string bms_indus_msg(int32_t code, int *level) {
  struct E {
    int32_t code;
    uint8_t lvl;
    const char *t;
  };
  static const E TAB[] = {
      {1000800, 1, "Toilettenventil klemmt (Positionsschalter fehlen)"},
      {1060500, 1, "Zerhacker blockiert"}, {2050106, 1, "Zerhacker blockiert"},
      {2030100, 1, "Toilettenventil klemmt"}, {2050100, 1, "Toilettenventil klemmt"},
      {2050208, 1, "Toilettenventil klemmt"}, {2080100, 1, "Toilettenventil klemmt"},
      {2000300, 0, "Spülwasser füllt nicht nach – Frischwasser prüfen"},
      {2050300, 1, "Spülwasser füllt nicht nach – Frischwasser prüfen"},
      {2070211, 0, "Spülwasser füllt nicht nach – Frischwasser prüfen"},
      {2110300, 0, "Spülwasser füllt nicht nach – Frischwasser prüfen"},
      {2060000, 0, "Entleeren fertig"}, {2060500, 0, "Entleeren abgebrochen"},
      {2060210, 1, "Entleeren mit Fehler abgebrochen"}, {2100600, 1, "Entleeren mit Fehler abgebrochen"},
      {2100601, 1, "Entleeren mit Fehler abgebrochen"},
      {2070000, 0, "Bereit für die Wintereinlagerung"}, {2070700, 0, "Einlagerung: alle Kartuschen entfernen"},
      {2070701, 1, "Einlagerung: alle Kartuschen entfernen"}, {2070702, 1, "Einlagerung: alle Kartuschen entfernen"},
      {2070210, 1, "Einlagerung mit Fehler abgebrochen"}, {2070500, 0, "Einlagerung abgebrochen"},
      {2140000, 0, ""}, {2150000, 0, ""}, {2160000, 0, ""},   // "Modul funktioniert" = alles in Ordnung
      {3000100, 1, "Grauwasser-Sensor nicht angeschlossen"}, {3010100, 1, "Schwarzwasser-Sensor nicht angeschlossen"},
      {3020100, 1, "Frischwasser-Sensor nicht angeschlossen"},
      {4000100, 1, "Grauwassertank fast voll"}, {4000200, 1, "Grauwassertank voll"},
      {4010100, 1, "Schwarzwassertank fast voll"}, {4010200, 1, "Schwarzwassertank voll"},
      {6010100, 1, "Keine Verbindung zum Tankmodul"}, {6020100, 1, "Keine Verbindung zum Dosiermodul"},
      {6030100, 1, "Keine Verbindung zum Frischwasser-Sensor"}, {7000100, 1, "Keine Verbindung zum Bedienfeld"},
      {7010100, 1, "Keine Verbindung zum Entsorgungsmodul"},
      {8000100, 1, "Batteriespannung zu niedrig"}, {8010100, 1, "Batteriespannung zu niedrig"},
      {8020100, 1, "Batteriespannung zu niedrig"},
      {9000100, 1, "Frost – iNDUS gesperrt"}, {9010100, 1, "Frost – iNDUS gesperrt"}, {9020100, 1, "Frost – iNDUS gesperrt"},
  };
  if (level) *level = 0;
  if (code <= 0) return "";
  for (auto &e : TAB)
    if (e.code == code) {
      if (level) *level = e.lvl;
      return e.t;
    }
  if (code / 100000 == 50 || code / 100000 == 51 || code / 100000 == 52) {   // Kartuschen (50 Spuel-, 51 Grau-, 52 Schwarzwasser)
    int what = code / 100 % 100;
    static const char *K[] = {"Neue Kartusche eingesetzt", "Kartusche fehlt", "Kartusche im falschen Steckplatz",
                              "Kartusche leer", "Kartusche fast leer", "Kartuschen passen nicht zusammen"};
    if (what <= 5) {
      if (level) *level = what ? 1 : 0;
      return K[what];
    }
  }
  if (level) *level = 1;
  return "Meldung " + std::to_string(code);
}

// Online-Update des Zigbee-Funkmoduls (ESP32-H2) ueber die Leitung (RX/TX, ohne Reset-Pin).
// "Combi": ein Knopf hebt BEIDE Programme des Moduls auf ihren eigenen neuesten Stand – jedes aber nur, wenn fuer
// genau dieses Programm wirklich eine neuere Version vorliegt:
//   - Zigbee-Programm (ota_0): eigene Versionsreihe (zigbee-h2-coordinator, z. B. 1.1.1)
//   - BT-Programm   (ota_1): eigene Versionsreihe (h2-bt/version.txt, z. B. 1.1.0)
// Technik ueber Kreuz: erst den BT-Bereich aus dem laufenden Zigbee schreiben, dann in den BT-Bereich booten und von
// dort den Zigbee-Bereich schreiben (siehe zbd_fw_update in zb_direct.*). Wirkt erst, wenn im Modul beide Programme
// den Update-Empfaenger haben (zuerst einmal ueber die Komplett-Datei/USB aufspielen).
#pragma once
#include <string>
#include "zb_direct.h"   // WITH_ZB_DIRECT

// Nur Panels mit der direkten H2-Leitung (P4). Satelliten/kleine Panels haben kein H2-Modul.
#if WITH_ZB_DIRECT && !defined(PANEL_SATELLITE)
#define WITH_H2_UPDATE 1
#else
#define WITH_H2_UPDATE 0
#endif

#if WITH_H2_UPDATE

struct H2UpdInfo {
  int state = 0;        // 0 Leerlauf, 1 laeuft, 2 fertig, 3 Fehler
  bool avail = false;   // irgendein Update verfuegbar
  bool zb_avail = false, bt_avail = false;
  bool checked = false;   // online schon geprueft (sonst ist "kein Update" noch keine Aussage)
  std::string zb_run, zb_new, bt_run, bt_new;   // laufende bzw. neueste Versionen ("" = unbekannt)
  std::string msg;      // Fortschritt/Fehlertext
};

H2UpdInfo h2_update_get();
void h2_update_tick();                 // taeglich pruefen (aus dem main-Loop)
void h2_update_check_now();            // sofort pruefen (Knopf/serieller Befehl)
bool h2_update_start(int source, std::string &err);   // source: 0 Internet, 1 SD-Karte
bool h2_update_force_sd(std::string &err);             // TEST: beide SD-Abbilder erzwungen senden (ohne Versionscheck)
void h2_update_info_json(std::string &out);
int h2_update_state();
// Laeuft das H2 als BT-Modul (Bluetooth-Programm), spricht es kein JSON – der Updater geht dann nicht. Darum: Merker
// setzen und das Panel neu starten. Im Einmal-Start bleibt das BT-Modul aus, Zigbee direkt laeuft (schaltet das H2 per
// HCI "SOCZ" auf Zigbee), beide Programme werden aktualisiert, danach startet das Panel normal (H2 wieder als BT).
// source: 0 Internet, 1 SD-Karte (beide Dateien, ohne Versionsvergleich).
bool h2_update_request_once(int source, std::string &err);
int h2_update_once();   // dieser Start ist der Einmal-Start: 0 nein, 1 Internet, 2 SD (Merker beim ersten Aufruf geloescht)

#else   // Platzhalter, wenn nicht gebaut
struct H2UpdInfo {
  int state = 0;
  bool avail = false, zb_avail = false, bt_avail = false, checked = false;
  std::string zb_run, zb_new, bt_run, bt_new, msg;
};
inline H2UpdInfo h2_update_get() { return {}; }
inline void h2_update_tick() {}
inline void h2_update_check_now() {}
inline bool h2_update_start(int, std::string &err) {
  err = "Nicht verfügbar";
  return false;
}
inline bool h2_update_force_sd(std::string &err) {
  err = "Nicht verfügbar";
  return false;
}
inline void h2_update_info_json(std::string &out) { out = "{\"state\":0,\"avail\":false}"; }
inline int h2_update_state() { return 0; }
inline bool h2_update_request_once(int, std::string &err) {
  err = "Nicht verfügbar";
  return false;
}
inline int h2_update_once() { return 0; }
#endif

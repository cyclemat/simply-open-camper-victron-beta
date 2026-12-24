// Zigbee direkt: Panel <-> Zigbee-Funkmodul (ESP32-H2) per UART – Protokoll siehe zb_link.h.
// Grundgeruest (2026-11-18): Geraeteliste, letzte Werte, Anlernen, Schalten. Kacheln/Treiber folgen.
#pragma once
#include <ArduinoJson.h>
#include <string>

#ifndef WITH_ZB_DIRECT
#define WITH_ZB_DIRECT 0
#endif
#ifndef ZBD_TX
#define ZBD_TX 27   // P4 TXD2 -> Steckplatz J9 Pin 1 (CrowPanel Advanced 7" V1.2)
#endif
#ifndef ZBD_RX
#define ZBD_RX 28   // P4 RXD2 <- Steckplatz J11 Pin 1
#endif
#if WITH_ZB_DIRECT
#include <driver/uart.h>
#ifndef ZBD_UART
#define ZBD_UART UART_NUM_3   // P4; rundes Panel: UART_NUM_2 auf der UART-Buchse hinten (platformio.ini)
#endif
#endif
// Ab Werk an? P4: Modul steckt im Steckplatz = an. Rundes Panel: Modul ist Zubehoer = aus (Editor schaltet ein)
#ifndef ZBD_DEFAULT_ON
#define ZBD_DEFAULT_ON 1
#endif

void zbd_begin();                                  // startet nur, wenn eingeschaltet (NVS "zbd" on, ab Werk an)
bool zbd_enabled();
void zbd_set_enabled(bool on);
bool zbd_present();                                // Modul hat sich in den letzten 70 s gemeldet
void zbd_permit(int seconds);                      // Anlernen oeffnen (0 = schliessen)
bool zbd_send_cmd(JsonObjectConst cmd);            // beliebiger Befehl {"c":…} ans Modul
void zbd_status_json(JsonObject o);                // fuer /api/zbd
void zbd_debug(const char *args);                  // serieller Befehl "zb …"

// Fuer die Panel-Einstellungen
#include <vector>
struct ZbdInfo {
  bool started = false, present = false, ready = false;
  std::string fw, coord;
  std::string btver;   // Version des Bluetooth-Programms (ota_1) laut Modul, "" = keins/alt
  uint16_t pan = 0;
  uint8_t ch = 0;
  int open = 0;   // Anlernen offen: Restsekunden
};
struct ZbdDevice {
  std::string ieee, mf, model, desc;   // mf/model: aus der Treiberliste, sonst wie das Geraet sich meldet
  std::string name;                    // eigener Name ("" = keiner)
  bool done = false;
  int age = -1;            // Sekunden seit der letzten Meldung (-1 = noch keine)
  std::string summary;     // lesbare Werte, z. B. "An · 21,4 °C · Batterie 87 %"
};
ZbdInfo zbd_info();
std::vector<ZbdDevice> zbd_devices();
std::vector<std::string> zbd_log();
uint32_t zbd_structure_sig();                      // aendert sich, wenn Geraete/Zustand neu aufgebaut werden muessen
void zbd_remove(const std::string &ieee);          // Geraet abmelden und vergessen
void zbd_rename(const std::string &ieee, const std::string &name);   // eigener Name (im Modul gespeichert)

// Einstellungen eines Geraets: werden erst beim Oeffnen der Seite vom Modul geholt und nur so lange gehalten
// (zbd_config_close gibt den Speicher frei). Speichern schickt nur die geaenderten Werte ans Modul.
struct ZbdCfgItem {
  std::string name, unit, cur;     // cur: aktueller Wert als JSON ("" = unbekannt)
  uint8_t type = 0, group = 0;     // ZbdType (1 Ein/Aus, 2 Zahl, 3 Auswahl, 4 Text)
  float min = 0, max = 0, step = 0;
  std::vector<std::string> values; // Auswahlwerte bzw. [Ein, Aus]
};
void zbd_config_open(const std::string &ieee);     // Abfrage starten
bool zbd_config_get(std::vector<ZbdCfgItem> &out); // true = vollstaendig empfangen
void zbd_config_close();
bool zbd_set(const std::string &ieee, const std::string &json_values);   // {"name":wert,…}
std::vector<std::pair<std::string, std::string>> zbd_values(const std::string &ieee);   // Name -> Wert (Text)
void zbd_reset_network();                          // neues Netz (alle Geraete neu anlernen!)

// H2-Firmware-Update ueber die Leitung (RX/TX, ohne Reset-Pin) – "Combi": beide Programme (Zigbee ota_0, BT ota_1)
// nacheinander ueber Kreuz schreiben. Nur aufrufen, wenn das Modul die neue Update-Firmware hat (sonst "fw"-Fehler).
// Vorgehen: erst BT-Bereich aus dem laufenden Zigbee schreiben, dann in den BT-Bereich booten und von dort den
// Zigbee-Bereich schreiben, zurueck. Ein Abbild = nullptr -> dieser Bereich bleibt (schon aktuell).
// progress(pct, stage): Fortschritt 0..100 je Abschnitt; stage = kurzer Text ("BT-Programm"/"Zigbee-Programm").
// Rueckgabe "" = Erfolg, sonst eine deutsche Fehlermeldung. Laeuft lange (~1 min) -> nur aus einem eigenen Task.
std::string zbd_fw_update(const uint8_t *bt_img, size_t bt_size, const uint8_t *zb_img, size_t zb_size,
                          void (*progress)(int pct, const char *stage));
bool zbd_fw_busy();   // true waehrend eines laufenden H2-Updates (rx_task pausiert)

// Schaltbare Kanaele (Lampen, Steckdosen, Relais) wie Zigbee2MQTT-Geraete: Schluessel "zb:<ieee>" bzw. "zb:<ieee>#l2".
// z2m.cpp reicht z2m_get/z2m_all/z2m_toggle … fuer diese Schluessel hierher weiter (wie bei Shelly/WLED) – damit gibt
// es Kacheln, Editor-Geraeteliste, Regeln und Zusatzdisplays ohne Extra-Code.
#include "z2m.h"
#define ZBD_KEY_PREFIX "zb:"
inline bool zbd_is_key(const std::string &k) { return k.compare(0, 3, ZBD_KEY_PREFIX) == 0; }
bool zbd_get(const std::string &key, ControlView &out);
void zbd_all(std::vector<ControlView> &out);
size_t zbd_count();
uint32_t zbd_devices_version();   // aendert sich, wenn Kanaele dazukommen/wegfallen
uint32_t zbd_state_version();     // aendert sich bei jedem neuen Wert
// Alle Werte der Geraete als Punkte "satio:Zigbee/<punkt>" (zb_points.inc, ueber pt_ext.h): Hauptwert je Geraet ohne
// Lampen-/Schalterkachel (fuer neue Kacheln nach dem Anlernen) und Zaehler fuer neue Punkte
void zbd_main_points(std::vector<std::string> &keys);
uint32_t zbd_points_version();
void zbd_toggle(const std::string &key);   // fester Befehl nach dem bekannten Zustand (unbekannt: TOGGLE)
void zbd_set_on(const std::string &key, bool on);
void zbd_set_brightness_pct(const std::string &key, int pct);
void zbd_set_ct(const std::string &key, int mired);
void zbd_set_color_hs(const std::string &key, float hue, float sat);

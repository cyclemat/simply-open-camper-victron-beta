// iPixel-Color-LED-Anzeigen per Bluetooth (ab 0.2.50, Beta, an keiner Anzeige getestet).
// Die billigen LED-Matrix-Anzeigen (16x16 … 640x64 Pixel, App „iPixel Color“) zeigen Text, Bilder und GIF-Animationen.
// Das Panel findet sie in der Bluetooth-Suche, merkt sich bis zu IPX_MAX Anzeigen und schickt auf Wunsch:
//   - Text (im Panel aus der Inter-Schrift in Pixel umgerechnet) mit Farbe, Effekt (laufen, blinken …) und Tempo,
//   - Bilder/GIFs von der SD-Karte (Ordner panel/ipixel – die Anzeige spielt sie selbst ab),
//   - an/aus, Helligkeit, Uhr.
// Anzeigen einer GRUPPE (z. B. Augen links + rechts) bekommen alles gemeinsam: jede ihre eigene Datei
// („augen_links.gif“ / „augen_rechts.gif“), hochgeladen in einen Speicherplatz, danach starten alle gleichzeitig.
// Bedienung: Kachel „satio:iPixel/switch<n>“ antippen (Fenster mit Text/Animationen), Regel-Aktion, Weboberflaeche.
// Kurze Verbindungen ueber den Bluetooth-Verteiler (truma.cpp) nur zum Senden – die Anzeige nimmt nur EINE
// Verbindung an (App am Handy vorher schliessen). Kein eigener Task, Speicher nur waehrend des Sendens (PSRAM).
// Protokollwissen aus einer eigenen Auswertung der App (privat), eigene Umsetzung.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#if !defined(PANEL_SATELLITE) || !PANEL_SATELLITE
#include "app_config.h"
#endif

#ifndef WITH_IPIXEL
#if PANEL_SATELLITE || SOC_VICTRON_EDITION || BOARD_CROWPANEL146 || BOARD_FN28
#define WITH_IPIXEL 0
#else
#define WITH_IPIXEL 1
#endif
#endif

#define IPX_MAX 6
#define IPX_SAT_ID "iPixel"
#define IPX_DIR "/sd/panel/ipixel"
#define IPX_FILE_MAX (512 * 1024)   // groesste Bild-/GIF-Datei

class NimBLEAdvertisedDevice;

struct IpxDev {
  std::string mac, name;
  uint8_t n = 0;            // feste Nummer 1..IPX_MAX (Kachel "satio:iPixel/switch<n>")
  uint8_t type = 0;         // Bluetooth-Adresstyp
  uint16_t cid = 0;         // Kennung aus der Werbung (0 = unbekannt)
  uint8_t pid = 0;
  uint8_t side = 0;         // 0 allein, 1 links, 2 rechts (Gruppe: welche Datei)
  uint8_t grp = 0;          // 0 keine, 1..4 Gruppe
  uint8_t bri = 80;         // Helligkeit 0..100 (zuletzt gesendet)
  bool on = true;           // zuletzt gesendet: an
  uint16_t w = 0, h = 0;    // Pixel (vom Geraet beim Verbinden, 0 = noch unbekannt)
  uint8_t ledtype = 0xFF;   // Typ-Byte der Anzeige
  std::string pin;          // nur geschuetzte Anzeigen (4 bzw. 6 Ziffern)
  // Laufzeit
  std::string status, last;   // Stand („Gesendet“, Fehler), zuletzt gezeigt (Text/Datei)
  int rssi = 0;
  uint32_t seen_ms = 0;
};
struct IpxFound {
  std::string mac, name, pin;   // pin: nur Anzeigen mit 4-stelliger PIN (steht verschleiert in der Werbung)
  uint8_t type = 0;
  uint16_t cid = 0;
  uint8_t pid = 0, around = 0;
  int rssi = 0;
  bool configured = false;
};
// Text-Auftrag
struct IpxText {
  std::string text;
  uint32_t color = 0xF3A43B;   // RGB
  uint32_t bg = 0;             // Hintergrund RGB (0 = aus)
  uint8_t effect = 1;          // 0 steht, 1 laeuft nach links, 2 nach rechts, 3 hoch, 4 runter, 5 blinkt, 6 atmet,
                               // 7 Schneeflocken, 8 Laser
  uint8_t speed = 50;          // 0..100
  uint8_t rainbow = 0;         // Farbmodus der Anzeige (0 einfarbig, 1..9 Verlauf/Regenbogen)
};

#if WITH_IPIXEL
void ipixel_begin();
uint32_t ipixel_version();
std::vector<IpxDev> ipixel_list();
bool ipixel_get(const std::string &mac, IpxDev &out);
std::vector<IpxFound> ipixel_found();
void ipixel_search(uint32_t ms);   // Suche starten (0 = stoppen)
bool ipixel_searching();
std::string ipixel_add(const std::string &mac, uint8_t type, const std::string &name);   // "" = ok
void ipixel_remove(const std::string &mac);
std::string ipixel_set(const std::string &mac, const std::string &name, int side, int grp, const std::string *pin);
// Ziel: MAC einer Anzeige, "g<n>" = Gruppe n, "*" = alle. Bei einer Anzeige in einer Gruppe geht es an die Gruppe,
// wenn group_too. Rueckgabe: "" = Auftrag angenommen, sonst Fehlertext.
std::string ipixel_send_text(const std::string &target, const IpxText &t, bool group_too = true);
std::string ipixel_send_file(const std::string &target, const std::string &file, bool group_too = true);   // Name in IPX_DIR
std::string ipixel_power(const std::string &target, bool on, bool group_too = true);
std::string ipixel_brightness(const std::string &target, int pct, bool group_too = true);
std::string ipixel_clock(const std::string &target, int style, bool group_too = true);
std::string ipixel_raw(const std::string &target, const std::vector<uint8_t> &bytes);   // Diagnose (serieller Befehl)
bool ipixel_busy(int *pct = nullptr, std::string *what = nullptr);
std::string ipixel_last_result();   // Ergebnis des letzten Auftrags ("" = noch keiner)
int ipixel_sync_slot();             // Speicherplatz fuer den Gleichstart (1..99)
void ipixel_set_sync_slot(int slot);   // Auftrag laeuft (Fortschritt 0..100)
std::vector<std::string> ipixel_files();   // Bilder/GIFs auf der SD-Karte (Ordner ipixel), Seiten-Paare als ein Eintrag
std::string ipixel_store_file(const std::string &name, const uint8_t *data, size_t len);   // Hochladen ("" = ok)
std::string ipixel_delete_file(const std::string &name);   // loescht auch die Seiten-Dateien (_links/_rechts …)
std::string ipixel_target_of_key(const std::string &key);   // Kachel "satio:iPixel/switch<n>" -> MAC
bool ipixel_is_key(const std::string &key);
void ipixel_debug(const char *args);   // serieller Befehl "ipixel"
// Bluetooth-Verteiler (truma.cpp, Bluetooth-Task)
bool ipixel_ble_needed();
bool ipixel_on_adv(const NimBLEAdvertisedDevice *dev);
void ipixel_scan_wanted(bool &passive, bool &active);
bool ipixel_want_connect();
void ipixel_connect_now();   // fuehrt den anstehenden Auftrag aus (verbinden, senden, trennen)
#else
static inline void ipixel_begin() {}
static inline bool ipixel_is_key(const std::string &) { return false; }
static inline bool ipixel_ble_needed() { return false; }
static inline bool ipixel_on_adv(const NimBLEAdvertisedDevice *) { return false; }
static inline void ipixel_scan_wanted(bool &, bool &) {}
static inline bool ipixel_want_connect() { return false; }
static inline void ipixel_connect_now() {}
#endif

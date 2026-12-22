// Victron Cerbo GX (Venus OS) per MQTT: Solar, Netz/Landstrom, Ladegeraet, Batterie und DC-System.
// Am GX: Einstellungen -> Dienste -> MQTT (unverschluesselt, Port 1883) einschalten.
// Das Panel verbindet sich mit einem eigenen MQTT-Client direkt mit dem GX (unabhaengig vom Zigbee2MQTT-Broker),
// abonniert nur die benoetigten Werte und haelt den GX per Keepalive (R/<Portal-ID>/keepalive) am Senden.
// Die fuenf Werte erscheinen als Victron-Kacheln mit den Schluesseln "cerbo:solar", "cerbo:grid",
// "cerbo:charger", "cerbo:battery" und "cerbo:dc" (Anzeige ueber dieselben Funktionen wie Victron Instant Readout).
// Schalter: [features] cerbo in platformio.ini (-DWITH_CERBO=0 baut es aus)
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "victron.h"

#ifndef WITH_CERBO
#define WITH_CERBO 1
#endif

// Panel-Werte an den GX senden (gx_out.cpp, Beta): nur Panels mit Cerbo-Unterstuetzung, nicht Satelliten und nicht die
// Victron-Edition. Zur Laufzeit ab Werk aus.
#ifndef WITH_GXOUT
#if WITH_CERBO && !PANEL_SATELLITE && !SOC_VICTRON_EDITION
#define WITH_GXOUT 1
#else
#define WITH_GXOUT 0
#endif
#endif

// ProductName der Dienste unseres GX-Treibers "soc-gx" (muss zu PRODUCT_NAME in soc_gx.py passen). Solche Tanks und
// Temperaturen liest das Panel nie vom GX zurueck – sonst kaemen die eigenen Werte als GX-Geraete wieder herein.
#define GX_OWN_PRODUCT "Simple Open Camper"

#define CERBO_KEY_PREFIX "cerbo:"

inline bool cerbo_enabled() { return WITH_CERBO; }
inline bool cerbo_is_key(const std::string &k) { return k.rfind(CERBO_KEY_PREFIX, 0) == 0; }

struct CerboConfig {
  std::string host;         // IP oder Name des GX, leer = aus
  uint16_t port = 1883;
  std::string portal;       // Portal-ID, leer = automatisch erkennen
  std::string user, pass;   // nur noetig, wenn am GX ein Passwort fuer das lokale Netz gesetzt ist
};

void cerbo_begin();
uint32_t cerbo_version();                          // aendert sich bei neuen Werten/Konfiguration
bool cerbo_configured();
bool cerbo_connected();
std::string cerbo_debug_text();   // Trennungen seit dem Start und letzte Ursache (serieller Befehl "debug")
std::string cerbo_status();                        // "Verbunden", "GX nicht erreichbar", ...
std::string cerbo_portal_id();                     // erkannte bzw. eingestellte Portal-ID

CerboConfig cerbo_config();
void cerbo_set_config(const CerboConfig &c);       // speichert und verbindet neu

bool cerbo_get(const std::string &key, VictronInfo &out);
std::vector<VictronInfo> cerbo_list();             // leer, solange kein GX eingetragen ist

// Einstellen ueber den GX (nur Kacheln mit can_limit/can_mode): Eingangsstrom-Begrenzung in A bzw. Schalter
// (MultiPlus: 1 nur Laden, 2 nur Wechselrichter, 3 ein, 4 aus; Ladegeraet: 1 ein, 4 aus). false = nicht moeglich.
bool cerbo_set_limit(const std::string &key, float amps);
bool cerbo_set_mode(const std::string &key, int mode);

const char *cerbo_mode_text(int mode);             // Schalter des Wechselrichters/Laders: "Ein", "Nur Laden", ...
const char *cerbo_source_text(int src);            // aktiver AC-Eingang: "Netz", "Landstrom", "Generator", ...
// Ein-/Ausgaenge des GX (Relais, Tanks, Temperatursensoren, Digitaleingaenge) – nur was am GX eingerichtet ist.
// Erscheinen im Panel wie die Anschluesse eines Satelliten "GX" (panelsat.cpp, Schluessel "satio:GX/<punkt>").
struct SatPoint;
std::vector<SatPoint> cerbo_points();
bool cerbo_set_relay(int idx, bool on);   // idx = Punktnummer (Relais 1 = 1); nur Relais mit Funktion "manuell"

// Tanks und Temperatursensoren mit Art (Farbe/Symbol der Victron-Uebersicht, ui/ui_gxov.cpp). NAN/-1 = nicht gemeldet.
struct CerboTank {
  int inst = 0;              // Instanz am GX (Schluessel "gx:tank<inst>")
  std::string name;
  int fluid = -1;            // 0 Kraftstoff, 1 Frischwasser, 2 Grauwasser, 5 Schwarzwasser, 7 Diesel, 8 Fluessiggas …
  float level = NAN;         // %
  float remaining_l = NAN, capacity_l = NAN;
};
struct CerboTemp {
  int inst = 0;              // Instanz am GX (Schluessel "gx:temp<inst>")
  std::string name;
  int type = -1;             // 0 Batterie, 1 Kuehlschrank, 2 allgemein, 3 Raum, 4 Aussen, 5 Warmwasser, 6 Gefrierfach
  float t = NAN, hum = NAN;
};
std::vector<CerboTank> cerbo_tanks();
std::vector<CerboTemp> cerbo_temps();

// Meldungen des GX (Alarme, Warnungen, Infos) – wie die Glocke in GUI v2
struct CerboNote {
  int idx = 0;               // Platz am GX (Notifications/<idx>)
  int type = 0;              // 0 Warnung, 1 Alarm, 2 Info
  bool active = false;       // Zustand besteht noch
  bool acked = false;        // quittiert
  uint32_t time = 0;         // Unix-Sekunden
  std::string desc, device, value;
};
std::vector<CerboNote> cerbo_notes();   // neueste zuerst
int cerbo_notes_unacked();               // nicht quittierte (Zahl an der Leiste)
bool cerbo_note_ack(int idx);            // eine quittieren
bool cerbo_note_ack_all();               // alle quittieren

// Einzelne GX-Pfade (Einstellungsseite der Victron-Uebersicht), z. B. "settings/0/Settings/SystemSetup/HasDcSystem".
// cerbo_watch legt fest, welche Pfade gerade gebraucht werden (alte werden abgemeldet, neue abonniert und einmal
// angefordert); leere Liste = keine. Werte kommen asynchron (cerbo_version aendert sich).
struct CerboVal {
  bool has = false;      // GX liefert einen gueltigen Wert (null = Punkt gibt es nicht)
  bool is_str = false;
  float num = NAN;
  std::string str;
};
void cerbo_watch(const std::vector<std::string> &paths);
bool cerbo_path_get(const std::string &path, CerboVal &out);   // false = nicht beobachtet
bool cerbo_path_set(const std::string &path, float value);    // schreibt eine Zahl (W/…), zeigt sie gleich an

#if WITH_GXOUT
// Senden fuer gx_out.cpp (Panel-Werte an den Treiber soc-gx am GX, Topics soc/<host>/…). Der MQTT-Client gehoert dem
// Cerbo-Task: er sendet die abgelegten Nachrichten in seinem naechsten Takt (1 s), nur solange er verbunden ist.
// Katalog (retained, leer = Panel abmelden) und Lebenszeichen: jeweils nur die neueste; Werte: bis zu 6 in Reihenfolge.
// Inhalt wird kopiert (PSRAM). false = GX nicht eingerichtet, kein Speicher oder Warteschlange voll.
enum CerboOut : uint8_t { CERBO_OUT_CAT = 0, CERBO_OUT_HB = 1, CERBO_OUT_ST = 2 };
bool cerbo_out_put(CerboOut what, const char *topic, const char *data, size_t len);
bool cerbo_out_idle();          // alles an den MQTT-Client uebergeben (nichts wartet mehr)
bool cerbo_out_take_fresh();    // einmal true nach jedem (Wieder-)Verbinden: Katalog und alle Werte neu senden
// Befehle vom Treiber (soc/<host>/set): topic abonnieren, solange gx_out zuhoert ("" = abbestellen, Warteschlange
// freigeben). Der MQTT-Task legt nur ab (retained, gestueckelte und zu lange Nachrichten verwirft er); gx_out holt
// sie in loop() mit cerbo_out_cmd_take ab (aelteste zuerst, age_ms = Alter seit dem Empfang).
void cerbo_out_listen(const char *topic);
bool cerbo_out_cmd_take(char *buf, size_t cap, size_t &len, uint32_t &age_ms);
struct CerboCmdInfo {
  std::string want;          // gewuenschtes Topic ("" = hoert nicht zu)
  bool subscribed = false;   // beim GX abonniert
  uint8_t queued = 0;        // wartende Befehle
  uint32_t dropped = 0;      // verworfen (retained, zu lang, Warteschlange voll)
};
void cerbo_out_cmd_info(CerboCmdInfo &o);
#endif

// Weitere Wertequellen wie die Anschluesse eines Satelliten (seit 0.2.28): eigenstaendige Module (CARAWATER-Pumpe,
// Starlink …) melden sich einmal mit pt_ext_add() an. panelsat.cpp nimmt ihre Punkte in die Geraeteliste auf
// (Schluessel "satio:<sat>/<punkt>", gruppiert unter dem Namen <sat>), liest Werte und leitet Schaltbefehle weiter –
// ohne dass jede Stelle einzeln erweitert wird.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "sat_proto.h"

struct PtExt {
  const char *sat;                                         // Gruppenname/Kennung, z. B. "CARAWATER"
  const char *via;                                         // Anzeige "über …", z. B. "CARAWATER (Bluetooth)"
  std::vector<SatPoint> (*points)();                       // aktuelle Punkte (leer = Modul aus)
  uint32_t (*version)();                                   // aendert sich bei jeder neuen Meldung
  bool (*sw)(uint8_t idx, bool on, std::string *err);      // Schalter idx, nullptr = keine Schalter
  bool (*dim)(uint8_t idx, int pct, std::string *err) = nullptr;   // Dimmer 1..100 %, nullptr = nicht dimmbar
  // Bedienfenster wie bei MQTT-Geraeten (Rollo, Klima, Luefter, Schloss, Zahl, Auswahl, Text, Knopf; SatPoint.ctl):
  // ctl liefert, was sich einstellen laesst, cmd fuehrt es aus (what siehe PointCtl in sat_proto.h). nullptr = keins.
  bool (*ctl)(SatPointKind k, uint8_t idx, PointCtl &out) = nullptr;
  bool (*cmd)(SatPointKind k, uint8_t idx, char what, const std::string &value, std::string *err) = nullptr;
  // Farblicht (SatPoint.lt = SAT_LT_CCT/RGB/RGBW): Farbton/Saettigung bzw. Farbtemperatur (Mired), -1 = unveraendert
  bool (*light)(uint8_t idx, int hue, int sat, int ct, std::string *err) = nullptr;
  // Schalter mit SatPoint.pin_off: am Panel nur mit Code (Ziffernblock) ausschalten – prueft den Code und schaltet aus
  bool (*pin)(uint8_t idx, const std::string &pin, std::string *err) = nullptr;
};

void pt_ext_add(const PtExt *e);                           // einmal beim Start
const std::vector<const PtExt *> &pt_ext_all();
uint32_t pt_ext_version();
// Code fuer einen Schalter "satio:<sat>/switch<n>" pruefen und ausschalten (Wegfahr-Alarm, Alarmanlage)
bool pt_ext_pin(const std::string &key, const std::string &pin, std::string *err);

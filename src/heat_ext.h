// Weitere Heizungsquellen mit derselben Heizungskachel wie Truma/Alde (Hobby-Box, Webasto, Autoterm, Hcalory …).
// Jede Quelle meldet sich einmal beim Start mit heat_ext_add() an; danach finden Kachel, Vollbildseite, Weboberflaeche
// (/api/devices, /api/heat) und der Satellit sie ueber den Schluessel, ohne dass jede Stelle einzeln erweitert wird.
// Die eingebauten Quellen (CP Plus, iNet X, iNet Box, Alde) laufen weiter ueber ihre eigenen Wege.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "truma_heat.h"

struct HeatExt {
  const char *key;      // "trumaheat:hobby" – so liegt die Kachel im Layout
  const char *vendor;   // Hersteller fuer die Geraeteliste ("Truma", "Webasto" …)
  const char *link;     // Verbindung fuer die Geraeteliste ("BLE", "LIN", "RS485", "UART", "CI-BUS")
  bool (*get)(TrumaHeatInfo &out);           // false = aus bzw. noch nichts empfangen
  uint32_t (*version)();                     // aendert sich bei jeder neuen Meldung
  void (*set_heat)(bool on, float target_c, uint8_t mode);
  void (*set_water)(TrumaWater w);           // nullptr = kein Boiler
  void (*set_energy)(TrumaEnergy e, uint16_t p_w);   // nullptr = Energieart nicht waehlbar
  void (*set_vent)(uint8_t level);           // nullptr = kein Lueften
  void (*set_fan)(uint8_t idx);              // Klima: Luefterstufe (Index in fan_names), nullptr = keine Wahl
};

void heat_ext_add(const HeatExt *e);                       // einmal beim Start (vor der Oberflaeche)
const std::vector<const HeatExt *> &heat_ext_all();
const HeatExt *heat_ext_find(const std::string &key);     // nullptr = keine Zusatzquelle
std::vector<TrumaHeatInfo> heat_ext_list();               // alle Zusatzquellen mit Daten
uint32_t heat_ext_version();
// Befehle an eine Zusatzquelle; false = Schluessel unbekannt bzw. Funktion fehlt
bool heat_ext_heat(const std::string &key, bool on, float target_c, uint8_t mode);
bool heat_ext_water(const std::string &key, TrumaWater w);
bool heat_ext_energy(const std::string &key, TrumaEnergy e, uint16_t p_w);
bool heat_ext_vent(const std::string &key, uint8_t level);
bool heat_ext_fan(const std::string &key, uint8_t idx);

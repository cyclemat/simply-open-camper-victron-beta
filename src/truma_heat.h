// Gemeinsames Datenmodell fuer die Truma-Heizung (Combi/VarioHeat) – unabhaengig vom Bedienteil.
// Zwei Integrationen liefern es, jede mit eigenem Schalter beim Kompilieren:
//   truma_cpplus.cpp  (WITH_TRUMA_CPPLUS) – CP Plus ueber den LIN-Bus, das Panel spielt die iNet Box
//   truma_inetx.cpp   (WITH_TRUMA_INETX)  – iNet-X-Bedienteil per Bluetooth LE
//   truma_inetbox.cpp (WITH_TRUMA_INETBOX) – klassische iNet Box per Bluetooth LE (die Box verbindet sich zum Panel)
// Beide haengen nicht an der Oberflaeche und sind fuer den Satelliten wiederverwendbar.
#pragma once
#include <stdint.h>
#include <math.h>
#include <string>

#ifndef WITH_TRUMA_CPPLUS
#define WITH_TRUMA_CPPLUS 0
#endif
// CP-Plus-Ersatz: das Panel steuert die Combi direkt als LIN-Master (truma_combi.cpp), kommt mit dem CP-Plus-Modul
#ifndef WITH_TRUMA_COMBI
#define WITH_TRUMA_COMBI WITH_TRUMA_CPPLUS
#endif
// Autoterm Air 2D/4D per UART ueber dieselbe Heizungs-Schnittstelle (autoterm.cpp, Beta), kommt mit dem CP-Plus-Modul
#ifndef WITH_AUTOTERM
#define WITH_AUTOTERM WITH_TRUMA_CPPLUS
#endif
// Webasto W-Bus ueber dieselbe Heizungs-Schnittstelle (wbus.cpp, Beta), kommt mit dem CP-Plus-Modul
#ifndef WITH_WBUS
#define WITH_WBUS WITH_TRUMA_CPPLUS
#endif
#ifndef WITH_TRUMA_INETX
#define WITH_TRUMA_INETX 0
#endif
#ifndef WITH_TRUMA_INETBOX
#define WITH_TRUMA_INETBOX 0
#endif

#ifndef WITH_ALDE
#define WITH_ALDE 0
#endif

#define TRUMA_HEAT_PREFIX "trumaheat:"
#define TRUMA_HEAT_KEY_CPPLUS "trumaheat:cpplus"
#define TRUMA_HEAT_KEY_INETX "trumaheat:inetx"
#define TRUMA_HEAT_KEY_INETBOX "trumaheat:inetbox"   // klassische iNet Box per Bluetooth
#define TRUMA_HEAT_KEY_ALDE "trumaheat:alde"     // Alde Compact 3020/3030 (gleiche Kachel, eigenes Modul alde.cpp)
#define CPPLUS_AC_KEY "trumaheat:cpplus_ac"   // Klimaanlage (Aventa/Saphir) am CP Plus, Kachel "Klima" (heat_ext.h)
#define CPPLUS_ACC_KEY "trumaheat:cpplus_acc" // Klimaautomatik des CP Plus (AUTO bei ACC = ON), eigene Klima-Kachel
#define INETX_AC_KEY "trumaheat:inetx_ac"   // Truma Aventa am iNet X / mit eigener iNet-X-Schnittstelle
// Heizung an einem Satelliten: "trumaheat:sat/<Satellit>/<art>" (art = cpplus | inetx | inetbox | alde), siehe panelsat
#define TRUMA_HEAT_SAT_PREFIX "trumaheat:sat/"

// Wie das Bedienteil die Energiequelle waehlt (fuer die Bedienelemente)
enum HeatEnergyStyle : uint8_t {
  HES_TRUMA = 0,   // Gas / Mix 900/1800 W / Elektro 900/1800 W
  HES_INETX = 1,   // nur Elektrostufe 0/900/1800 W
  HES_ALDE = 2,    // Gas an/aus und Elektro aus/1/2/3 kW unabhaengig
  HES_NONE = 3,    // Energieart nicht bekannt/waehlbar (iNet Box) – keine Bedienelemente
};

enum TrumaWater : uint8_t { TW_OFF = 0, TW_ECO = 1, TW_HOT = 2, TW_BOOST = 3 };
enum TrumaEnergy : uint8_t { TE_NONE = 0, TE_GAS = 1, TE_ELECTRIC = 2, TE_MIX = 3 };

struct TrumaHeatInfo {
  std::string key;               // TRUMA_HEAT_KEY_* – so liegt die Kachel im Layout
  std::string source;            // "Truma CP Plus", "Truma iNet X"
  bool connected = false;        // Verbindung zum Bedienteil steht
  bool has = false;              // mindestens ein Status empfangen
  // Heizung
  bool heat_on = false;
  float room_target = NAN;       // °C (bzw. Stufe, siehe steps)
  uint8_t steps = 0;             // >0: Sollwert ist eine Stufe 1..steps statt °C (Drehknopf, z. B. Truma Trumatic C)
  float room_actual = NAN;       // °C
  uint8_t heat_mode = 0;         // Index in mode_names
  const char *mode_names[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
  uint8_t mode_count = 0;
  bool running = false;          // Brenner/Heizstab arbeitet gerade
  // Boiler
  TrumaWater water = TW_OFF;
  float water_actual = NAN;      // °C
  bool water_boost = true;       // Bedienteil kennt "Boost"
  bool water_hot = true;         // Bedienteil kennt "Heiss" (Alde: nur aus/an/Boost)
  // Energie
  TrumaEnergy energy = TE_GAS;
  uint16_t el_power = 0;         // W: Truma 0/900/1800, Alde 0/1000/2000/3000
  bool energy_writable = true;   // iNet X: Gas/Elektro folgt der Heizung, nur die Elektrostufe ist waehlbar
  HeatEnergyStyle energy_style = HES_TRUMA;
  bool has_el = true;            // HES_TRUMA: Elektro-Heizstab vorhanden (Combi direkt ohne E: nur Gas/Diesel)
  bool diesel = false;           // Brennstoff Diesel statt Gas (Combi D) – nur fuer die Beschriftung
  // Lueften (nur Umluft, Raumheizung aus): Index des Modus in mode_names, -1 = kann das Bedienteil nicht.
  // Ist heat_on und heat_mode == vent_mode, laeuft das Geblaese mit vent_level (1..10); room_target bleibt die
  // Temperatur fuer das naechste Heizen. Bisher nur Combi direkt (iNet Box: kennt kein Lueften, 2026-12-03 geprueft).
  int8_t vent_mode = -1;
  uint8_t vent_level = 0;
  // Klimaanlage/Luefter mit derselben Kachel (seit 0.2.28): aircon = Kachel und Fenster heissen "Klima", Symbol
  // Schneeflocke; die Modi stehen in mode_names (z. B. Kühlen/Heizen/Lüften/Auto). Lueftersstufen in fan_names
  // (0 = keine Wahl). has_water = false blendet den Boiler aus.
  bool aircon = false;
  bool has_water = true;
  uint8_t fan = 0;               // Index in fan_names
  const char *fan_names[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
  uint8_t fan_count = 0;
  // Sonstiges
  float outdoor = NAN;           // Aussentemperatur (Alde)
  float fluid = NAN;             // Glykol-/Vorlauftemperatur (Alde 3030, roter Bus)
  float battery_v = NAN;
  int error = 0;                 // 0 = kein Fehler
  int err_code = 0;              // Truma-Fehlernummer fuer den Klartext von der SD-Karte (auch Warnungen), 0 = keine
  std::string err_fam;           // Geraetefamilie fuer den Klartext: "G" Combi Gas, "D" Combi D, "DA" aeltere Combi D,
                                 // "" = unbekannt (dann gilt der Eintrag ohne Kennbuchstaben)
  bool busy = false;             // Befehl ist unterwegs
  int32_t age_s = -1;            // Sekunden seit dem letzten Status
  std::string status;            // "OK", "Warte auf CP Plus …", ...
  std::string sat;               // Panel: Heizung haengt an diesem Satelliten ("" = am Panel)
};

static inline bool truma_heat_is_key(const std::string &k) { return k.rfind(TRUMA_HEAT_PREFIX, 0) == 0; }
// Entkoken nur, wo das Panel vorher auf reinen Dieselbetrieb umstellen kann (CP Plus, Combi direkt) – nicht am iNet X
static inline bool truma_heat_can_decoke(const TrumaHeatInfo &h) { return h.diesel && h.energy_style == HES_TRUMA; }
static inline bool truma_heat_venting(const TrumaHeatInfo &h) { return h.heat_on && h.vent_mode >= 0 && h.heat_mode == h.vent_mode; }
// Schrittweite der Solltemperatur: Alde kann halbe Grad, die Truma-Bedienteile (CP Plus, iNet, Combi direkt) nur ganze –
// ein halber Schritt wurde dort gerundet und sah wie 1 Grad aus (Issue #5)
static inline float truma_heat_step(const TrumaHeatInfo &h) { return !h.steps && h.energy_style == HES_ALDE ? 0.5f : 1.0f; }
// naechste Solltemperatur von base aus (dir -1/+1), auf das Raster des Bedienteils, 5..30 °C (Stufen: 1..steps)
static inline float truma_heat_next(const TrumaHeatInfo &h, float base, int dir) {
  float s = truma_heat_step(h);
  float t = roundf(base / s) * s + dir * s;
  if (h.steps) return t < 1 ? 1 : t > h.steps ? h.steps : t;
  return t < 5 ? 5 : t > 30 ? 30 : t;
}

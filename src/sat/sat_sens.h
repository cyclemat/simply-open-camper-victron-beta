// Satellit: zusaetzliche Sensoren (bis SAT_SENS_MAX Steckplaetze, Weboberflaeche Karte "Weitere Sensoren", /api/sens).
//   I2C (gemeinsamer Bus mit MPU-6050/OLED): BME280/BMP280, SHT3x, SHT4x, AHT20, SCD40/41 (CO2), INA219, INA226,
//   ADS1115 (4 genaue Analogeingaenge, Spannung mit Faktor je Kanal)
//   GPIO: DHT22, HX711 (Waegezelle), Durchfluss (YF-S201, Impulse)
//   Tanks (erscheinen als Tank mit %): Ultraschall (JSN-SR04T, HC-SR04), Schwimmer mit Widerstandsgeber (Ohm, an
//   einem Analog-Pin mit Vorwiderstand), Schwimmerschalter voll/leer
// Jeder Typ laesst sich im Build abschalten (satellite/platformio.ini, Abschnitt [sensors]); SAT_SENS=0 = ganz aus.
// Punkte: Werte als "analog<SENS_IDX_BASE+...>" mit eigener Klasse/Einheit, Tanks als "tank<SENS_TANK_BASE+n>".
#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <functional>
#include <vector>
#include "../sat_proto.h"

#if !defined(PANEL_SATELLITE) || !PANEL_SATELLITE
// Panel (seit 0.2.35, Beta): dieselben Treiber als "Sensoren am Kabel" (src/wsens.cpp). I2C am Stecker des P4 (wie
// der E-Block) oder an eigenen Pins (zweiter I2C-Bus); ab Werk kein Sensor eingerichtet. Nur am Panel zusaetzlich,
// was der Satellit auf seiner GPIO-Karte hat (sat_io): MPU-6050 (Wasserwaage), DS18B20, Analogeingang, Tanksonden.
#include "../app_config.h"
#ifndef WITH_WSENS
#if SOC_VICTRON_EDITION || BOARD_CROWPANEL146 || BOARD_FN28
#define WITH_WSENS 0
#else
#define WITH_WSENS 1
#endif
#endif
#define SAT_SENS WITH_WSENS
#endif
#ifndef SAT_SENS
#define SAT_SENS 1
#endif
// Steckplaetze: Satellit 8 (analog51.. belegt der Shunt), Panel 16 (eigenes Geraet "Sensoren am Kabel")
#if !defined(PANEL_SATELLITE) || !PANEL_SATELLITE
#define SAT_SENS_MAX 16
#else
#define SAT_SENS_MAX 8
#endif
#define SENS_IDX_BASE 10    // Werte: analog11 … (Steckplatz*4 + Wert, Panel bis analog74); analog1–4 = eigene Analogeingaenge
#define SENS_TANK_BASE 4    // Tanks: tank5 … (Panel bis tank20; tank1–4 = Tanks mit Sonden)
#define SENS_FAN_SW_BASE 40     // Luefter: Schalter "switch41" … (Leistung, dimmbar; Satellit-Schalter sind 1..16)
#define SENS_FAN_AUTO_BASE 60   // Luefter: Schalter "switch61" … (Automatik an/aus)

// Gasflaschen-Waage (HX711): Zustand fuer das Fenster am Panel. pct -1 = keine Flaschengroesse eingestellt.
struct SensScale {
  String name;
  bool cal = false;          // kalibriert (Tara + bekanntes Gewicht)
  bool ok = false;           // Messwert vorhanden
  float total = NAN;         // Gewicht auf der Waage (kg)
  float net = NAN;           // Inhalt = Gewicht - Leergewicht (nur mit Flaschengroesse)
  float cap = 0, tare = 0;   // Fuellmenge voll, Leergewicht der Flasche (kg)
  int pct = -1;
  int32_t age_s = -1;
  String status;
};
// Durchflusszaehler: Zustand fuer das Fenster am Panel (Tank voll, nachgefuellt, Verbrauch auf 0 …)
struct SensFlow {
  String name;
  bool ok = false;
  float rate = NAN;          // l/min
  float total = NAN;         // Verbrauch gesamt (l)
  float today = NAN;         // Verbrauch heute (l)
  float yday = NAN;          // Verbrauch gestern (l)
  float size = 0;            // Tankgroesse (l), 0 = kein Tank
  float liters = NAN;        // Tankinhalt (l)
  float ppl = 450;           // Impulse je Liter
  float low = NAN;           // Reserve-Schwelle (l, nur AquaMeter)
  int32_t age_s = -1;
};
// Steckplatz zu einem Wert-Punkt "analog<idx>" der Sensoren am Kabel (-1 = kein Sensorwert)
inline int sat_sens_slot_of(uint8_t idx) { return idx > SENS_IDX_BASE ? (idx - SENS_IDX_BASE - 1) / 4 : -1; }
// Steckplatz zu einem Tank-Punkt "tank<idx>" der Sensoren am Kabel (-1 = keiner)
inline int sat_sens_tank_slot_of(uint8_t idx) { return idx > SENS_TANK_BASE ? idx - SENS_TANK_BASE - 1 : -1; }

#if SAT_SENS
void sat_sens_begin();
void sat_sens_loop();
uint32_t sat_sens_version();
void sat_sens_points(std::vector<SatPoint> &out);
void sat_sens_json(JsonObject o);                    // Einstellungen, Typen und Live-Werte fuer die Weboberflaeche
String sat_sens_set(JsonObjectConst o);              // "" = gespeichert, sonst Fehlertext
String sat_sens_action(JsonObjectConst o);           // Tara, Kalibrieren, voll/leer uebernehmen, Zaehler zuruecksetzen
bool sat_sens_scale(int slot, SensScale &out);       // false = in diesem Steckplatz keine HX711-Waage
// Flasche gewechselt bzw. Groesse geaendert: cap = Fuellmenge (kg). from_full = neue Flasche ist voll -> Leergewicht
// aus dem jetzt gemessenen Gewicht; sonst tare = Leergewicht (kg, < 0 = bisheriges behalten). "" = gespeichert.
String sat_sens_bottle(int slot, float cap, float tare, bool from_full);
// Durchflusszaehler (YF-S201) mit optionalem Wassertank: Zustand fuer das Fenster am Panel; false = kein Zaehler.
bool sat_sens_flow(int slot, SensFlow &out);
// how: "fill" = Tank voll, "add" = v l nachgefuellt, "setl" = Inhalt v l, "size" = Tankgroesse v l (0 = aus),
// "reset" = Verbrauch auf 0, "ppl" = v Impulse je Liter. "" = gespeichert, sonst Fehlertext.
String sat_sens_water(int slot, const char *how, float v);
// Belegte GPIOs (fuer die Pruefung in sat_io): pin, Bezeichnung, braucht Ausgang, braucht Analog
void sat_sens_for_pins(const std::function<void(int, const String &, bool, bool)> &f);
bool sat_sens_any();                                 // mindestens ein Sensor eingerichtet
// MPU-6050 (nur Panel, fuer die Wasserwaage): geglaettete Beschleunigung x/y/z in g; false = keiner/kein frischer Wert
bool sat_sens_accel(float *g, int32_t *age_s);
bool sat_sens_has_accel();                           // ein MPU-6050 ist eingerichtet
uint32_t sat_sens_tick_ms();                         // Takt fuer sat_sens_loop: 20 ms mit Kontakten, sonst 200 ms
// Luefter (Typ 25): ist idx ein Schalter der Luefter (Leistung SENS_FAN_SW_BASE+1.., Automatik SENS_FAN_AUTO_BASE+1..)?
// Schalten: val 0 aus, 1 an, 2 umschalten, >= SAT_VAL_BRI0 Leistung % (Leistungs-Schalter -> "von Hand").
bool sat_sens_is_sw_idx(uint8_t idx);
bool sat_sens_switch(uint8_t idx, uint8_t val);
bool sat_sens_has_fan();                             // mindestens ein Luefter eingerichtet
// Zusatz-UARTs (SC16IS752, serport.h) am selben I2C-Bus: Baustein 0..4 eingerichtet? Adresse und Quarz (Hz).
// Lesen ohne Sperre (aus beliebigem Task); I2C-Zugriff nur ueber den Bus der Sensoren.
bool sat_sens_sc16(int chip, uint8_t *addr, uint32_t *hz);
bool sat_sens_i2c_write(uint8_t addr, const uint8_t *d, size_t n);
bool sat_sens_i2c_read(uint8_t addr, uint8_t reg, uint8_t *d, size_t n);
// Uhrenmodul DS3231/DS1307 (Sensortyp 24): Uhr wurde gestellt -> beim naechsten Durchgang ins Modul schreiben;
// Zustand fuer die Anzeige (-1 = keins eingerichtet, 0 = antwortet nicht, 1 = laeuft bzw. Hinweis in status);
// am Panel ein-/ausschalten (legt einen Steckplatz an bzw. entfernt ihn; "" = ok, sonst Fehlertext)
void sat_sens_rtc_store();
int sat_sens_rtc_info(String *status);
String sat_sens_rtc_enable(bool on);
#else
inline void sat_sens_rtc_store() {}
inline int sat_sens_rtc_info(String *) { return -1; }
inline String sat_sens_rtc_enable(bool) { return "Diese Firmware hat keine Zusatzsensoren"; }
inline bool sat_sens_sc16(int, uint8_t *, uint32_t *) { return false; }
inline bool sat_sens_i2c_write(uint8_t, const uint8_t *, size_t) { return false; }
inline bool sat_sens_i2c_read(uint8_t, uint8_t, uint8_t *, size_t) { return false; }
inline uint32_t sat_sens_tick_ms() { return 200; }
inline bool sat_sens_is_sw_idx(uint8_t) { return false; }
inline bool sat_sens_switch(uint8_t, uint8_t) { return false; }
inline bool sat_sens_has_fan() { return false; }
inline bool sat_sens_accel(float *, int32_t *) { return false; }
inline bool sat_sens_has_accel() { return false; }
inline bool sat_sens_any() { return false; }
inline void sat_sens_begin() {}
inline void sat_sens_loop() {}
inline uint32_t sat_sens_version() { return 0; }
inline void sat_sens_points(std::vector<SatPoint> &) {}
inline void sat_sens_json(JsonObject) {}
inline String sat_sens_set(JsonObjectConst) { return "Diese Firmware hat keine Zusatzsensoren"; }
inline String sat_sens_action(JsonObjectConst) { return "Diese Firmware hat keine Zusatzsensoren"; }
inline bool sat_sens_scale(int, SensScale &) { return false; }
inline String sat_sens_bottle(int, float, float, bool) { return "Diese Firmware hat keine Zusatzsensoren"; }
inline bool sat_sens_flow(int, SensFlow &) { return false; }
inline String sat_sens_water(int, const char *, float) { return "Diese Firmware hat keine Zusatzsensoren"; }
inline void sat_sens_for_pins(const std::function<void(int, const String &, bool, bool)> &) {}
#endif

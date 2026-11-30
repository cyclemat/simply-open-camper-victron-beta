// ESP32-P4-Panels: eine Firmware fuer alle Boards.
// Jedes Board (und jede Board-Revision) ist ein Eintrag in P4_BOARDS (board_p4_boards.cpp) mit Pins und
// Display-Timings. Welches Board aktiv ist, steht in den Einstellungen (NVS "panel", Schluessel "p4_board") und
// laesst sich ohne neues Kompilieren umstellen; P4_DEFAULT_BOARD (p4/platformio.ini, [p4] board) gilt nur beim ersten
// Start. Neues Board = neuer Tabelleneintrag (normaler Build, kein Framework-Neubau – alle P4-Boards teilen sich
// p4/ mit demselben custom_sdkconfig). Ausnahme: Chip-Revision 3 (esp32-p4_r3) braucht eine eigene Umgebung.
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifndef BOARD_P4
#define BOARD_P4 0
#endif
#ifndef P4_DEFAULT_BOARD
#define P4_DEFAULT_BOARD "crowpanel7-v12"
#endif

// EK79007: MIPI-DSI (CrowPanel Advanced 7"/9"/10,1"); RGB: paralleles 16-Bit-RGB565 (CrowPanel Advanced 5");
// JD9365: MIPI-DSI (Waveshare ESP32-P4-WIFI6-Touch-LCD-4C, rund 720x720)
enum P4LcdDriver : uint8_t { P4_LCD_EK79007 = 1, P4_LCD_RGB = 2, P4_LCD_JD9365 = 3 };
enum P4TouchDriver : uint8_t { P4_TOUCH_GT911 = 1 };

// Paralleles RGB-Display: Steuer- und Datenleitungen (Daten 0..15 = B3..B7, G2..G7, R3..R7)
struct P4RgbDef {
  int8_t pclk, de, hsync, vsync;
  int8_t data[16];
  bool pclk_neg;        // Daten bei fallender Flanke uebernehmen
  bool pclk_idle_high;
};

struct P4BoardDef {
  const char *id;      // Schluessel in den Einstellungen, z. B. "crowpanel7-v12"
  const char *name;    // Anzeige, z. B. "ELECROW CrowPanel Advanced 7\" (V1.2)"
  // Display (MIPI-DSI)
  P4LcdDriver lcd;
  uint16_t h_res, v_res;
  uint8_t dsi_lanes;
  uint16_t dsi_mbps;   // je Lane
  float dpi_mhz;        // Pixeltakt; so waehlen, dass das Panel 60 Hz hat (darunter flackern mittlere Grautoene)
  uint16_t hpw, hbp, hfp, vpw, vbp, vfp;
  int8_t lcd_rst;
  int8_t ldo_mipi_chan;   // MIPI-PHY-Versorgung (-1 = keine)
  uint16_t ldo_mipi_mv;
  int8_t ldo_aux_chan;    // weitere LDO (-1 = keine)
  uint16_t ldo_aux_mv;
  // Hintergrundlicht
  int8_t bl_pwm;          // PWM-Pin (-1 = keiner)
  int8_t bl_power;        // Versorgung schalten (-1 = keine)
  bool bl_power_active_low;
  // Touch (I2C)
  P4TouchDriver touch;
  int8_t i2c_sda, i2c_scl, touch_int, touch_rst;
  // ESP32-C6 fuer WLAN/Bluetooth (esp-hosted ueber SDIO)
  int8_t c6_clk, c6_cmd, c6_d0, c6_d1, c6_d2, c6_d3, c6_rst;
  // SD-Karte (SDMMC, 1 Bit)
  int8_t sd_cmd, sd_clk, sd_d0;
  // --- ab hier nur bei Boards, die es brauchen (fehlt der Eintrag: nullptr / false)
  const P4RgbDef *rgb;    // nur bei P4_LCD_RGB; dann gelten dpi_mhz und die Porches fuer den RGB-Takt
  bool stc8;              // Hilfs-Controller STC8H1K (I2C 0x2F): Hintergrundlicht (PWM 0) und Verstaerker (Ausgang 2)
  bool no_vbat;           // GPIO der Akkumessung (P4_VBAT_GPIO) ist auf diesem Board anders belegt
  bool bl_invert;         // Licht-PWM invertiert (Low = hell)
  uint16_t bl_hz;         // PWM-Frequenz des Lichts (0 = 30 kHz)
};

extern const P4BoardDef P4_BOARDS[];
extern const size_t P4_BOARD_COUNT;

const P4BoardDef *p4_board_find(const char *id);   // nullptr = unbekannt
const P4BoardDef &p4_board();                       // aktives Board (Einstellung, sonst P4_DEFAULT_BOARD)
bool p4_board_select(const char *id);               // speichern; gilt nach dem Neustart
bool p4_amp(bool on);   // Verstaerker ueber den STC8 schalten; false = Board hat keinen STC8 (dann GPIO wie bisher)

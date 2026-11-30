// Tabelle der ESP32-P4-Boards – siehe board_p4.h. Neues Board: Eintrag unten anfuegen.
#include "board_p4.h"
#include "app_config.h"

#if BOARD_P4
#include <Preferences.h>
#include <string.h>
#include <string>

// ---------------------------------------------------------------- ELECROW CrowPanel Advanced 7"
// ESP32-P4 + ESP32-C6, 1024x600 IPS, MIPI-DSI 2 Lanes (EK79007), Touch GT911.
// Quelle: Elecrow-RD/CrowPanel-Advanced-7inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen
//   example/V1.x/ESPHome/Code/advance-p4-7-inch.yaml, Arduino_Code/Lesson07 (board_config.h, esp_panel_board_custom_conf.h)
// Unterschiede: V1.0 -> V1.1 SDIO D0..D3 zum C6 umgekehrt; V1.2 Funkmodul-Steckplatz 53/54 -> 27/28 (hier nicht genutzt).
// Timings, LDO und Licht nach den Arduino-Beispielen (Lesson07, alle Revisionen gleich): H 70/160/160, V 10/23/21,
// LDO3 2,5 V (MIPI-PHY), LDO4 3,3 V. Pixeltakt 55,5 MHz = genau 60 Hz; Elecrow nimmt 51 MHz = 55 Hz, dabei flackern
// mittlere Grautoene sichtbar (am Board getestet 2026-11-13). GPIO 29 nutzen die Arduino-Beispiele nicht (ESPHome
// setzt ihn auf High) -> hier nicht angefasst.
#define CROWPANEL7(ID, NAME, D0, D1, D2, D3)                                                              \
  {ID, NAME, P4_LCD_EK79007, 1024, 600, 2, 1000, 55.5f, 70, 160, 160, 10, 23, 21, /*lcd_rst*/ 41,         \
   /*LDO MIPI*/ 3, 2500, /*LDO aux*/ 4, 3300, /*bl_pwm*/ 31, /*bl_power*/ -1, false, P4_TOUCH_GT911,       \
   /*SDA*/ 45, /*SCL*/ 46, /*INT*/ 42, /*RST*/ 40, /*C6 CLK*/ 18, /*CMD*/ 19, D0, D1, D2, D3, /*C6 RST*/ 32, \
   /*SD CMD*/ 44, /*CLK*/ 43, /*D0*/ 39}

// ---------------------------------------------------------------- ELECROW CrowPanel Advanced 5" (Beta, ungetestet)
// ESP32-P4NRW32 + ESP32-C6, 800x480 IPS, paralleles 16-Bit-RGB565 (kein MIPI-DSI), Touch GT911.
// Quelle: Elecrow-RD/-CrowPanel-Advanced-5inch-ESP32-P4-HMI-AI-Display-800x480-IPS-Touch-Screen (ohne Lizenz – nur
//   die Werte uebernommen): Eagle_SCH&PCB/1.0/readme.md, example/V1.0 idf-code Lesson07 (bsp_illuminate) und
//   Arduino_Code_5inch Lesson07 (board_config.h, bsp_stc8h1kxx.h).
// RGB 18 MHz, H 4/8/8, V 4/16/16 (~42,6 Hz), Daten bei fallender Flanke, PCLK in Ruhe High. Licht und Verstaerker
// ueber den STC8H1K17 (I2C 0x2F): Register 0x20 = Licht 0..100 %, 0x1A = Verstaerker (0 = an). Touch-Reset GPIO 36,
// INT 42. C6 ueber SDIO GPIO 49..54 (D3..D0 = 49..52, CLK 53, CMD 54), Reset GPIO 20 (aktiv High wie beim 7").
// Keine LDO-Kanaele (Elecrows Beispiele schalten keine ein). GPIO 49 = SDIO -> keine Akkumessung ueber GPIO 49.
static const P4RgbDef RGB5 = {/*pclk*/ 3, /*de*/ 2, /*hsync*/ 40, /*vsync*/ 41,
                              {8, 7, 6, 5, 4, 14, 13, 12, 11, 10, 9, 19, 18, 17, 16, 15}, true, true};
#define CROWPANEL5(ID, NAME)                                                                                \
  {ID, NAME, P4_LCD_RGB, 800, 480, 0, 0, 18.0f, 4, 8, 8, 4, 16, 16, /*lcd_rst*/ -1,                         \
   /*LDO*/ -1, 0, -1, 0, /*bl_pwm*/ -1, /*bl_power*/ -1, false, P4_TOUCH_GT911,                             \
   /*SDA*/ 45, /*SCL*/ 46, /*INT*/ 42, /*RST*/ 36, /*C6 CLK*/ 53, /*CMD*/ 54, /*D0*/ 52, 51, 50, 49,          \
   /*C6 RST*/ 20, /*SD CMD*/ 44, /*CLK*/ 43, /*D0*/ 39, &RGB5, /*stc8*/ true, /*no_vbat*/ true}

// ---------------------------------------------------------------- Waveshare ESP32-P4-WIFI6-Touch-LCD-4C (Beta, ungetestet)
// ESP32-P4 (Chip-Revision 3, eigenes Projekt p4-rund4/) + ESP32-C6, rundes 4"-IPS 720x720, MIPI-DSI 2 Lanes (JD9365),
// Touch GT911 (ohne INT/RST). Quelle: Waveshare-BSP waveshare/esp32_p4_wifi6_touch_lcd_xc 3.0.1 (Apache-2.0):
// 1500 Mbps je Lane, DPI 80 MHz, H 20/20/40 (Puls/hinten/vorn), V 4/12/24, LDO3 2,5 V (MIPI-PHY), LCD-Reset GPIO 27,
// Licht LEDC GPIO 26 (5 kHz, invertiert), I2C SDA 7 / SCL 8, SD CMD 44 / CLK 43 / D0 39 (Versorgung LDO4).
// C6 per SDIO an den Standard-Pins von esp_hosted fuer den P4 (CLK 18, CMD 19, D0..D3 14..17, Reset 54) – die
// Waveshare-Beispiele setzen keine eigenen. GPIO 49 (Akkumessung der CrowPanels) hier unbekannt -> nicht anfassen.
#define WAVESHARE4C(ID, NAME)                                                                                \
  {ID, NAME, P4_LCD_JD9365, 720, 720, 2, 1500, 80.0f, 20, 20, 40, 4, 12, 24, /*lcd_rst*/ 27,                  \
   /*LDO MIPI*/ 3, 2500, /*LDO aux (SD)*/ 4, 3300, /*bl_pwm*/ 26, /*bl_power*/ -1, false, P4_TOUCH_GT911,     \
   /*SDA*/ 7, /*SCL*/ 8, /*INT*/ -1, /*RST*/ -1, /*C6 CLK*/ 18, /*CMD*/ 19, /*D0*/ 14, 15, 16, 17,            \
   /*C6 RST*/ 54, /*SD CMD*/ 44, /*CLK*/ 43, /*D0*/ 39, /*rgb*/ nullptr, /*stc8*/ false, /*no_vbat*/ true,     \
   /*bl_invert*/ true, /*bl_hz*/ 5000}

const P4BoardDef P4_BOARDS[] = {
    CROWPANEL7("crowpanel7-v10", "ELECROW CrowPanel Advanced 7\" (V1.0)", 14, 15, 16, 17),
    CROWPANEL7("crowpanel7-v11", "ELECROW CrowPanel Advanced 7\" (V1.1)", 17, 16, 15, 14),
    CROWPANEL7("crowpanel7-v12", "ELECROW CrowPanel Advanced 7\" (V1.2)", 17, 16, 15, 14),
    // 9" und 10,1" (V1.2): laut Elecrow gleiche Platine wie der 7" V1.2 (EK79007, gleiche Pins und Timings)
    CROWPANEL7("crowpanel9-v12", "ELECROW CrowPanel Advanced 9\" (V1.2)", 17, 16, 15, 14),
    CROWPANEL7("crowpanel10-v12", "ELECROW CrowPanel Advanced 10.1\" (V1.2)", 17, 16, 15, 14),
    CROWPANEL5("crowpanel5-v10", "ELECROW CrowPanel Advanced 5\" (V1.0)"),
    WAVESHARE4C("waveshare-4c", "Waveshare ESP32-P4-WIFI6-Touch-LCD-4C (rund 4\")"),
    // Weitere P4-Boards hier anfuegen (gleiche Chip-Revision -> kein Framework-Neubau noetig)
};
const size_t P4_BOARD_COUNT = sizeof(P4_BOARDS) / sizeof(P4_BOARDS[0]);

const P4BoardDef *p4_board_find(const char *id) {
  for (size_t i = 0; i < P4_BOARD_COUNT; i++)
    if (!strcmp(P4_BOARDS[i].id, id)) return &P4_BOARDS[i];
  return nullptr;
}

const P4BoardDef &p4_board() {
  static const P4BoardDef *s_cur = nullptr;
  if (s_cur) return *s_cur;
  Preferences p;
  p.begin("panel", true);
  std::string id = p.getString("p4_board", P4_DEFAULT_BOARD).c_str();
  p.end();
  s_cur = p4_board_find(id.c_str());
  // Bildschirmgroesse steht fest in der Firmware (LCD_H_RES) – ein gespeichertes Board anderer Groesse gilt nicht
  if (s_cur && (s_cur->h_res != LCD_H_RES || s_cur->v_res != LCD_V_RES)) s_cur = nullptr;
  if (!s_cur) s_cur = p4_board_find(P4_DEFAULT_BOARD);
  if (!s_cur) s_cur = &P4_BOARDS[0];
  return *s_cur;
}

bool p4_board_select(const char *id) {
  if (!p4_board_find(id)) return false;
  Preferences p;
  p.begin("panel", false);
  p.putString("p4_board", id);
  p.end();
  return true;
}
#endif

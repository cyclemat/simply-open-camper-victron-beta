// Zentrale Hardware- und Projektkonstanten
#pragma once

// Victron-Edition (Waveshare 7" als grosses Victron-Display, Umgebung waveshare-7b-victron): nur Victron, Cerbo GX,
// Gas (Truma LevelControl, Mopeka), Akkus/Power Stations und Shellys (ueber MQTT). Zigbee2MQTT und alles, was erst
// mit dem grossen Panel kommt, ist abgeschaltet und auf dem Bildschirm nicht sichtbar.
#ifndef SOC_VICTRON_EDITION
#define SOC_VICTRON_EDITION 0
#endif

#include "soc_version.h"
#define FW_VERSION SOC_VERSION   // gemeinsame Versionsnummer (soc_version.h)
#define FW_NAME    "Simple Open Camper"

// ---------- Display und Bedienung je Board ----------
// Merkmale, die jedes Board einzeln setzt (weitere Geraete, z. B. andere runde Displays, kombinieren sie neu):
//   UI_ROUND      runde Oberflaeche (ui_main.cpp): eine Kachel je Bildschirm, links/rechts = Geraet, hoch/runter =
//                 Datenseiten, Info-Seite; Editor zeigt einen Kreis. Groesse kommt aus LCD_H_RES/LCD_V_RES.
//   UI_KNOB       Drehknopf mit Taster (board_knob_take/board_knob_button): drehen = Geraet, druecken = schalten
//   UI_LEDRING    Anzahl LEDs im Ring (WS2812, board_ring_show): Drehen anzeigen, Warnung, mit dem Display dimmen
//   UI_WEB_SETUP  kein Einstellungsmenue am Display, eingerichtet wird nur im Browser: ohne Camp-WLAN gleich das
//                 Panel-WLAN (4.3.2.1, Captive Portal, Kanal 6), nach 3 min ohne Camp-WLAN wieder zuschalten
//   UI_HEADLESS   gar kein Display (Waveshare ESP32-P4-WIFI6): zusaetzlich zu UI_WEB_SETUP WLAN nie ganz aus,
//                 Zuruecksetzen per Mehrfach-Reset oder langem Druck auf BOOT
//   UI_GRID       nur mit UI_ROUND: statt einer runden Kachel n Kacheln je Bildschirm im Raster (2 x 2 wie das
//                 Zusatzdisplay), fuer kleine rechteckige Displays
#ifndef BOARD_FN28
#define BOARD_FN28 0
#endif
#if BOARD_FN28   // Freenove FNK0104B (ESP32-S3, 2,8" 320x240 ILI9341 per SPI, Touch FT6336U) – volles Panel, BETA
#define LCD_H_RES 320
#define LCD_V_RES 240
#define UI_ROUND 1       // Ablauf der runden Oberflaeche (Info-Seite, Datenseiten, Bedienseiten, Einrichten im Browser) …
#define UI_GRID 4        // … aber 2 x 2 rechteckige Kacheln je Bildschirm
#define UI_WEB_SETUP 1
#elif BOARD_CROWPANEL146   // ELECROW CrowPanel 1.46" Rotary (DHR55146D): rund 360x360, Drehknopf
#define LCD_H_RES 360
#define LCD_V_RES 360
#define UI_ROUND 1
#define UI_KNOB 1
#define UI_WEB_SETUP 1
#define UI_LEDRING 8
#elif BOARD_WS43B || BOARD_WS7_800 || BOARD_EC7S3   // Waveshare 4.3B / 7" (800x480), CrowPanel Advance 7" S3 (Beta)
#define LCD_H_RES 800
#define LCD_V_RES 480
#elif defined(P4_LCD_W) && defined(P4_LCD_H)   // P4-Panel mit anderer Groesse, z. B. CrowPanel Advanced 5" (800x480)
#define LCD_H_RES P4_LCD_W
#define LCD_V_RES P4_LCD_H
#if defined(P4_UI_ROUND) && P4_UI_ROUND   // Waveshare ESP32-P4-WIFI6-Touch-LCD-4C: rund 720x720, ohne Drehknopf
#define UI_ROUND 1
#define UI_WEB_SETUP 1
#endif
#elif defined(P4_HEADLESS) && P4_HEADLESS   // Waveshare ESP32-P4-WIFI6 ohne Display (Beta)
// Oberflaeche laeuft unsichtbar weiter (Kachel-Modell fuer Weboberflaeche, App und Zusatzdisplays) – Groesse wie das
// 7"-Panel, damit Layouts austauschbar bleiben. Eingerichtet wird nur im Browser; WLAN laesst sich nicht abschalten.
#define LCD_H_RES 1024
#define LCD_V_RES 600
#define UI_WEB_SETUP 1
#define UI_HEADLESS 1
#else                    // Waveshare ESP32-S3-Touch-LCD-7B, CrowPanel Advanced 7"/9"/10,1" (P4)
#define LCD_H_RES 1024
#define LCD_V_RES 600
#endif
#ifndef UI_HEADLESS
#define UI_HEADLESS 0    // 1 = Geraet ohne Display: WLAN nie ganz aus (NET_OFF gesperrt), Mehrfach-Reset/BOOT-Taste
#endif
#ifndef UI_ROUND
#define UI_ROUND 0
#endif
// Hochkant-Firmware (z. B. crowpanel-p4-hoch, 600 x 1024): eigene Rahmen fuer Bildschirme, die quer gebaut sind
// (Einstellungen: ui/ui_settings_portrait.inc). In allen Quer-Firmwares 0 – dort bleibt der Code unveraendert.
#define UI_PORTRAIT (LCD_V_RES > LCD_H_RES && !UI_ROUND)
// Feste Fensterbreite: hochkant hoechstens Bildbreite minus Rand, quer genau der angegebene Wert
#if UI_PORTRAIT
#define UI_DLG_W(w) ((w) < LCD_H_RES - 24 ? (w) : LCD_H_RES - 24)
#else
#define UI_DLG_W(w) (w)
#endif
// Waveshare-Panels mit 800 x 480 (4.3B und 7" ohne B): gleiche Bildschirm-Anschluesse, Timings und IO-Erweiterung CH422G
#if BOARD_WS43B || BOARD_WS7_800
#define BOARD_WS800 1
#else
#define BOARD_WS800 0
#endif
// Runde Oberflaeche: alle Masse sind fuer 360 px gebaut. Groessere runde Displays (Waveshare 4C, 720 px) rechnen sie
// mit UI_RS hoch und nehmen doppelt grosse Schriften und Symbole (UI_2X, ui/theme.h).
#define UI_RS(v) ((v) * (LCD_V_RES < LCD_H_RES ? LCD_V_RES : LCD_H_RES) / 360)   // rechteckig: nach der kurzen Seite
#ifndef UI_GRID
#define UI_GRID 1
#endif
#ifndef UI_2X   // gleiche Regel in ui/theme.h
#if defined(P4_UI_ROUND) && P4_UI_ROUND
#define UI_2X 1
#else
#define UI_2X 0
#endif
#endif
#ifndef UI_KNOB
#define UI_KNOB 0
#endif
#ifndef UI_WEB_SETUP
#define UI_WEB_SETUP 0
#endif
#ifndef UI_LEDRING
#define UI_LEDRING 0
#endif
// 30 MHz ist das Maximum fuer dieses Panel; bei Flackern/Bilddrift auf 21 oder 18 MHz senken.
// Die Werte mit #ifndef lassen sich per -D ueberschreiben (Display-Tests: display-testing/platformio.ini)
// Bildwiederholrate = Pixeltakt / (1386 x 661 Bildpunkte inkl. Sync-Raender). 2026-11-17: 30 MHz (33 Hz) -> 25 Hz,
// weil der Bildschirm sonst zu viel aus dem PSRAM liest (Bildfehler bei vollen Seiten).
#if BOARD_WS800 || BOARD_EC7S3
// Waveshare 4.3B / 7" (800x480): Werte aus Waveshares Beispiel fuer 800x480 (08_lvgl_Porting): 16 MHz, Sync 4/8/8.
// CrowPanel Advance 7" S3: Elecrows Beispiel (V1.3-V1.5) ebenso 16 MHz und 4/8/8 (V1.0/V1.2: 21 MHz), dazu HSYNC/VSYNC
// in Ruhe low (LovyanGFX hsync_polarity 0 = esp_lcd hsync_idle_low 1).
// Bildwiederholrate = 16 MHz / (816 x 496) = ca. 40 Hz. Bei Bildfehlern Pixeltakt senken (-DLCD_PCLK_HZ=...).
#ifndef LCD_PCLK_HZ
#define LCD_PCLK_HZ (16 * 1000 * 1000)
#endif
#define LCD_HSYNC_PULSE 4
#define LCD_HSYNC_BACK  8
#define LCD_HSYNC_FRONT 8
#define LCD_VSYNC_PULSE 4
#define LCD_VSYNC_BACK  8
#define LCD_VSYNC_FRONT 8
#define LCD_PCLK_ACTIVE_NEG 1
#if BOARD_EC7S3
#define LCD_HSYNC_IDLE_LOW 1
#define LCD_VSYNC_IDLE_LOW 1
#endif
#else
#ifndef LCD_PCLK_HZ
#define LCD_PCLK_HZ (25 * (LCD_H_RES + LCD_HSYNC_PULSE + LCD_HSYNC_BACK + LCD_HSYNC_FRONT) * \
                     (LCD_V_RES + LCD_VSYNC_PULSE + LCD_VSYNC_BACK + LCD_VSYNC_FRONT))   // 25 Hz = 22,9 MHz
#endif
#define LCD_HSYNC_PULSE 162
#define LCD_HSYNC_BACK  152
#define LCD_HSYNC_FRONT 48
#define LCD_VSYNC_PULSE 45
#define LCD_VSYNC_BACK  13
#define LCD_VSYNC_FRONT 3
#define LCD_PCLK_ACTIVE_NEG 1
#endif
#ifndef LCD_HSYNC_IDLE_LOW
#define LCD_HSYNC_IDLE_LOW 0
#define LCD_VSYNC_IDLE_LOW 0
#endif
// Bounce-Buffer (Pixel). 0 = aus. 10 Zeilen ist der Espressif-Standard.
#ifndef LCD_BOUNCE_LINES
// 2026-11-17 mit 15 getestet (+20 KB intern): Bildfehler blieben -> wieder 10. 600 muss durch die Zahl teilbar sein.
#define LCD_BOUNCE_LINES 10
#endif
#define LCD_BOUNCE_BUFFER_PX (LCD_H_RES * LCD_BOUNCE_LINES)
// malloc() unter dieser Groesse bleibt im internen RAM, darueber PSRAM (Framework-Vorgabe 1024, sdkconfig). S3-Panels:
// 16 -> auch die vielen kleinen Texte/Listen (Cerbo-, Zigbee-Werte, std::string) ins PSRAM; internes RAM bleibt fuer
// WLAN, Bluetooth und DMA (die fordern es ausdruecklich an). Waveshare hatte sonst ~8 KB intern frei (2026-11-17).
#include "sdkconfig.h"
#if BOARD_P4
// P4 (0.2.52): 1024 statt Framework-Wert 4096. Empfangene WLAN-Pakete (~1,5 KB je Stueck, per malloc vom Funkchip-
// Treiber kopiert) lagen sonst bis zum Auslesen intern – bei viel Verkehr brach der interne Speicher ein und der
// Funkchip (C6) antwortete nicht mehr.
#define APP_EXTMEM_MIN 1024
// Interner Speicher, den malloc() NICHT anfassen darf: bleibt fuer Treiber, die ausdruecklich internen/DMA-Speicher
// anfordern (Funkchip-Anbindung SDIO, Display, Task-Stacks). Die S3-Panels haben das ueber die sdkconfig
// (SPIRAM_MALLOC_RESERVE_INTERNAL), im P4-Framework steht es auf 0 -> beim Start nachholen (main.cpp).
#define APP_DMA_RESERVE 49152
#else
#define APP_EXTMEM_MIN 16
#endif
// Verschluesselung (mbedTLS) ins PSRAM: Das Framework erlaubt ihr nur internes RAM (CONFIG_MBEDTLS_INTERNAL_MEM_ALLOC),
// jede TLS-Verbindung (Tailscale, HTTPS, Hymer-Konto) braucht dort einige 10 KB – mit Tailscale blieben am P4 nur
// ~15 KB intern frei, Bluetooth und Funkchip fielen aus (2026-11-24). P4 (32 MB) und rundes Panel (8 MB, wenig internes
// RAM, ebenfalls Tailscale) -> ab dem Start ins PSRAM.
#if BOARD_P4 || BOARD_CROWPANEL146 || BOARD_FN28
#define APP_MBEDTLS_PSRAM 1
#else
#define APP_MBEDTLS_PSRAM 0
#endif
// LVGL-Zeichenpuffer in Zeilen (liegt bevorzugt im internen RAM)
#ifndef LVGL_BUF_LINES
#if BOARD_P4 || BOARD_CROWPANEL146 || BOARD_FN28
#define LVGL_BUF_LINES 20   // genug internes RAM
#else
// Waveshare (ESP32-S3): 10 Zeilen = 20 KB intern. Mit WLAN, Zigbee, Cerbo und Bluetooth waren bei 20 Zeilen nur noch
// ~8 KB intern und kein DMA-Block frei (2026-11-17) – WLAN-Empfang und Bildtransfer brauchen diesen Speicher.
#define LVGL_BUF_LINES 10
#endif
#endif

#if BOARD_EC7S3
// CrowPanel Advance 7" S3 (Elecrow-Beispiel, alle Platinen V1.0-V1.5 gleich)
#define PIN_LCD_HSYNC 40
#define PIN_LCD_VSYNC 41
#define PIN_LCD_DE    42
#define PIN_LCD_PCLK  39
#define LCD_DATA_PINS {21, 47, 48, 45, 38,  9, 10, 11, 12, 13, 14,  7, 17, 18, 3, 46}
#define PIN_I2C_SDA 15
#define PIN_I2C_SCL 16
#define I2C_FREQ_HZ 400000
#define PIN_TOUCH_INT 1      // beim Touch-Reset low = Adresse 0x5D
#else
#define PIN_LCD_HSYNC 46
#define PIN_LCD_VSYNC 3
#define PIN_LCD_DE    5
#define PIN_LCD_PCLK  7
// Reihenfolge: B0..B4, G0..G5, R0..R4 (RGB565, D0 = niederwertigstes Blau-Bit)
#define LCD_DATA_PINS {14, 38, 18, 17, 10,  39, 0, 45, 48, 47, 21,  1, 2, 42, 41, 40}

// ---------- I2C ----------
#define PIN_I2C_SDA 8
#define PIN_I2C_SCL 9
#define I2C_FREQ_HZ 400000

// ---------- Touch GT911 ----------
#define PIN_TOUCH_INT 4
#endif
#define GT911_ADDR_A 0x5D
#define GT911_ADDR_B 0x14
#define TOUCH_SWAP_XY  0
#define TOUCH_INVERT_X 0
#define TOUCH_INVERT_Y 0

#if BOARD_WS800
// ---------- IO-Erweiterung CH422G (Waveshare 4.3B und 7" mit 800x480) ----------
// Jedes Register hat eine eigene I2C-Adresse. Die Richtung gilt fuer IO0..IO7 gemeinsam (MODE Bit 0 = Ausgaenge);
// zum Lesen der Eingaenge DI0/DI1 kurz auf "Eingang" schalten und danach die Ausgaenge wiederherstellen.
#define EXIO_CH422G    1
#define CH422_MODE     0x24  // Bit 0 IO_OE: IO0..7 sind Ausgaenge; Bit 2 OD_EN (0 = OC-Pins Gegentakt)
#define CH422_OC       0x23  // OC0..OC3: Bit 1 = Ausgang ein (DO0 = OC0, DO1 = OC1, Optokoppler, bis 450 mA)
#define CH422_IO_OUT   0x38
#define CH422_IO_IN    0x26  // Eingaenge lesen: Bit 0 = angesteuert (Optokoppler zieht nach Masse)
#define EXIO_DI0       0
#define EXIO_TP_RST    1
#define EXIO_DISP      2     // Hintergrundbeleuchtung nur an/aus (kein PWM)
#define EXIO_LCD_RST   3
#define EXIO_SD_CS     4
#if BOARD_WS43B
#define EXIO_DI1       5
#define BOARD_DIO      2     // je 2 galvanisch getrennte Ein- und Ausgaenge an der Schraubklemme
// CAN (TWAI, Transceiver TJA1051) und RS485 (automatische Richtung) an der Schraubklemme
#define PIN_CAN_TX     15
#define PIN_CAN_RX     16
#define CAN_DEF_TX     15    // Vorbelegung in den CAN-Einstellungen (Waveshare-Beispiel: TX 15, RX 16)
#define CAN_DEF_RX     16
#define RS485_DEF_RX   43    // Vorbelegung RS485-Bus 1 (Modul bleibt ab Werk aus)
#define RS485_DEF_TX   44
#else
// Waveshare 7" (800x480, ESP32-S3-Touch-LCD-7): keine Ein-/Ausgaenge, RS485 an GPIO 15/16. CAN (eingebauter
// Transceiver) liegt auf GPIO 20 TX / 19 RX – denselben Pins wie USB, Umschaltung ueber EXIO5 (high = CAN, laut
// Waveshare-Beispiel 07_TWAIreceive). Ab Werk USB; CAN nur, wenn in den Einstellungen eingeschaltet (dann geht die Buchse „USB“ nicht; Flashen/Log weiter ueber die Buchse „UART“, GPIO 43/44).
#define EXIO_USB_SEL   5     // low = USB (Vorgabe), high = CAN
#define CAN_DEF_TX     20
#define CAN_DEF_RX     19
#define CAN_USB_SHARED 1
#define RS485_DEF_RX   16    // Vorbelegung RS485-Bus 1 (Modul bleibt ab Werk aus)
#define RS485_DEF_TX   15
#endif
#elif BOARD_EC7S3
// ---------- CrowPanel Advance 7" S3: Licht und Touch-Reset ueber einen Hilfs-Controller ----------
// Platine V1.2-V1.5: STC8H1K28 an I2C 0x30, ein Byte je Befehl. V1.3-V1.5: 0 = hellstes Licht .. 245 = aus,
// 250 = Touch einschalten (Reset loesen). V1.2: 0x10 = Licht an, 0x19 = Touch einschalten (Helligkeit unbekannt).
// Platine V1.0: IO-Erweiterung PCA9557 an 0x18 (IO1 = Licht, IO2 = Touch-Reset).
#define EC7_STC8_ADDR   0x30
#define EC7_STC8_BL_OFF 245
#define EC7_STC8_TOUCH  250
#define EC7_V12_BL_ON   0x10
#define EC7_V12_TOUCH   0x19
#define EC7_PCA_ADDR    0x18
#define EC7_PCA_BL      1
#define EC7_PCA_TP_RST  2
// gleiche Namen wie bei den Waveshare-Panels (board.cpp); Display-Reset und SD-CS gibt es hier nicht (0xFF = ohne)
#define EXIO_DISP       EC7_PCA_BL
#define EXIO_TP_RST     EC7_PCA_TP_RST
#define EXIO_LCD_RST    0xFF
#define EXIO_SD_CS      0xFF
#else
// ---------- IO-Erweiterung CH32V003 ----------
#define EXIO_ADDR      0x24
#define EXIO_REG_DIR   0x02  // 1 = Ausgang
#define EXIO_REG_OUT   0x03
#define EXIO_REG_IN    0x04
#define EXIO_REG_PWM   0x05  // Hintergrundbeleuchtung, invertiert
#define EXIO_REG_ADC   0x06  // 10 Bit, Akkuspannung ueber 3:1-Teiler
#define EXIO_TP_RST    1
#define EXIO_DISP      2     // Hintergrundbeleuchtung an/aus
#define EXIO_LCD_RST   3
#define EXIO_SD_CS     4
#define EXIO_USB_SEL   5     // low = USB, high = CAN
#define EXIO_LCD_VDD   6
#if !BOARD_P4 && !BOARD_CROWPANEL146 && !BOARD_FN28
// Waveshare 7B: CAN (eingebauter Transceiver) auf GPIO 20 TX / 19 RX, geteilt mit USB (EXIO5 = 1 -> CAN, laut
// Waveshare-Beispiel 04_CAN). Ab Werk USB.
#define CAN_DEF_TX     20
#define CAN_DEF_RX     19
#define CAN_USB_SHARED 1
#endif
#endif
// CAN: Vorbelegung der Pins (-1 = kein eingebauter Anschluss bekannt: Pins eines externen Transceivers wie SN65HVD230
// selbst eintragen). CAN_USB_SHARED: eingebauter CAN teilt sich die Pins mit USB (EXIO_USB_SEL schaltet um).
#ifndef CAN_DEF_TX
#define CAN_DEF_TX -1
#define CAN_DEF_RX -1
#endif
#ifndef CAN_USB_SHARED
#define CAN_USB_SHARED 0
#endif
#ifndef BOARD_DIO
#define BOARD_DIO 0
#endif
#if BOARD_CROWPANEL146
// Rundes CrowPanel: RS485-Anschluss 1 = I2C-Buchse J36 (Pin 1 SCL = GPIO 39 -> TX, Pin 2 SDA = GPIO 38 -> RX; eigener
// Bus, der Touch haengt an GPIO 6/7), Anschluss 2 = UART-Buchse J34 (GPIO 44 RX / 43 TX) – dort steckt sonst das
// Zigbee-Modul (UART2). Beide Buchsen: Pegelwandler mit Pull-up auf 5 V, Versorgung 5 V (Elecrow-Schaltplan).
#define RS485_DEF_RX    38
#define RS485_DEF_TX    39
#define RS485_DEF2_RX   44
#define RS485_DEF2_TX   43
#define RS485_PORTS     "c146"   // Editor: Hinweis zu den Buchsen
#endif
#ifndef RS485_DEF_RX
#define RS485_DEF_RX -1
#define RS485_DEF_TX -1
#endif
#ifndef RS485_DEF2_RX   // Vorbelegung Anschluss 2
#define RS485_DEF2_RX -1
#define RS485_DEF2_TX -1
#endif
#ifndef RS485_PORTS
#define RS485_PORTS ""
#endif
// Heizung am LIN-Bus (Truma CP Plus / Alde, lin_heat.cpp): Vorbelegung von Schnittstelle und Pins in der Weboberflaeche.
// Das Modul bleibt ab Werk aus; ohne Eintrag hier gelten lin_uart/lin_rx/lin_tx aus [truma] in platformio.ini.
#if BOARD_P4 && P4_UI_ROUND
#define LIN_DEF_UART 2     // Waveshare P4 4C rund: keine freie Buchse bekannt, Pins selbst eintragen
#define LIN_DEF_RX   -1
#define LIN_DEF_TX   -1
#elif BOARD_P4
#define LIN_DEF_UART 2
#define LIN_DEF_RX   48    // CrowPanel: UART-Buchse hinten (UART1-Buchse: GPIO 48 RX / 47 TX)
#define LIN_DEF_TX   47
#elif BOARD_CROWPANEL146
#define LIN_DEF_UART 1
#define LIN_DEF_RX   38    // I2C-Buchse J36 (SDA), wie RS485-Anschluss 1
#define LIN_DEF_TX   39    // (SCL)
#elif BOARD_WS800 || BOARD_EC7S3
#define LIN_DEF_UART 2     // keine freie Buchse bekannt: Pins selbst eintragen
#define LIN_DEF_RX   -1
#define LIN_DEF_TX   -1
#endif
// ---------- microSD (SPI; CS ueber EXIO_SD_CS) ----------
#if BOARD_EC7S3
// CrowPanel Advance 7" S3: CS fest verdrahtet; die Pins sind nur mit der SD-Karte verbunden, wenn der
// Funktionsschalter S0/S1 auf "SD" steht (sonst Funkmodul bzw. Ton)
#define PIN_SD_MOSI 6
#define PIN_SD_SCK  5
#define PIN_SD_MISO 4
#else
#define PIN_SD_MOSI 11
#define PIN_SD_SCK  12
#define PIN_SD_MISO 13
#endif
#define SD_SPI_HOST SPI2_HOST
#define SD_FREQ_KHZ 20000

#define BL_PWM_MIN 1         // laut Waveshare/ESPHome sichere Grenzen fuer die 7B
#define BL_PWM_MAX 247

// ---------- Oberflaeche ----------
#define UI_TOPBAR_H 56
#define UI_CONTENT_H (LCD_V_RES - UI_TOPBAR_H)
#define MAX_PAGES 8
#define MAX_TILES_PER_PAGE 40
#define BG_BYTES (LCD_H_RES * LCD_V_RES * 2)       // dekodiertes Bild im PSRAM (RGB565)
#define BG_JPG_MAX (2 * 1024 * 1024)                // groesste JPEG-Datei fuer einen Hintergrund

// ---------- Netzwerk ----------
#define DEFAULT_HOSTNAME "simply-open-camper"
#if SOC_VICTRON_EDITION
#define DEFAULT_MQTT_BASE "soc"
#define TXT_DEV_MISSING "nicht verfügbar"
#define TXT_DEV_GONE "Dieses Gerät ist gerade nicht verfügbar."
#define TXT_SAT_OFFLINE "offline"
#define TXT_SAT_SILENT "meldet sich nicht"
#define TXT_HEAT "–"
#else
#define DEFAULT_MQTT_BASE "zigbee2mqtt"
#define TXT_DEV_MISSING "nicht in Zigbee2MQTT"
#define TXT_DEV_GONE "Dieses Gerät ist in Zigbee2MQTT nicht (mehr) vorhanden."
#define TXT_SAT_OFFLINE "Satellit offline"
#define TXT_SAT_SILENT "Satellit meldet sich nicht"
#define TXT_HEAT "Heizung"
#endif
#define DEFAULT_TZ "CET-1CEST,M3.5.0,M10.5.0/3"

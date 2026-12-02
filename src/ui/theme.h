// Farben, Schriften und kleine Bausteine der Panel-Oberflaeche
#pragma once
#include <lvgl.h>
// UI_2X wie in app_config.h (rundes 720-px-Display); hier direkt aus dem Build-Schalter, weil theme.h auch in Quellen
// ohne app_config.h steckt (Satelliten-Display)
#ifndef UI_2X
#if defined(P4_UI_ROUND) && P4_UI_ROUND
#define UI_2X 1
#else
#define UI_2X 0
#endif
#endif
#include "../fonts/fonts.h"
#include "../fonts/icons.h"
#include "../user_icons.h"
#include "../i18n/i18n.h"

// Uebersetzung: jeder Label-Text laeuft durch tr() (Texte ohne Uebersetzung bleiben unveraendert).
// Fuer Namen, die nie uebersetzt werden duerfen (Geraetenamen), (lv_label_set_text)(obj, txt) schreiben –
// die Klammer um den Namen umgeht das Makro.
#define lv_label_set_text(obj, txt) lv_label_set_text((obj), tr(txt))

#define C_BG        lv_color_hex(0x0F1215)
#define C_BAR       lv_color_hex(0x0B0D10)
#define C_LINE      lv_color_hex(0x232A31)
#define C_TILE      lv_color_hex(0x181D22)
#define C_TILE_LINE lv_color_hex(0x272E36)
#define C_CARD      lv_color_hex(0x161A1F)
#define C_FIELD     lv_color_hex(0x20262D)
#define C_TEXT      lv_color_hex(0xE9EDF1)
#define C_TEXT2     lv_color_hex(0x8D97A2)
#define C_TEXT3     lv_color_hex(0x5E6873)
#define C_AMBER     lv_color_hex(0xF3A43B)
#define C_AMBER_D   lv_color_hex(0xDD7B1F)
#define C_BLUE      lv_color_hex(0x3C8DFF)
#define C_BLUE_D    lv_color_hex(0x2266D6)
#define C_RED       lv_color_hex(0xFF6A5C)
#define C_GREEN     lv_color_hex(0x5BD38A)
#define C_INK       lv_color_hex(0x1E1206)   // dunkle Schrift auf hellen Kacheln

#if UI_2X   // rundes 720-px-Display: alles doppelt so gross (gleiche Aufteilung wie bei 360 px)
#define F_SMALL  (&font_r2_32)
#define F_BODY   (&font_r2_40)
#define F_TITLE  (&font_r2_52)
#define F_BIG    (&font_r2_80)
#else
#define F_SMALL  (&font_ui_16)
#define F_BODY   (&font_ui_20)
#define F_TITLE  (&font_ui_26)
#define F_BIG    (&font_ui_40)
#endif
#if WITH_USER_ICONS
// Laufzeit-Schrift mit eigenen Symbolen (PNG aus Flash/SD), faellt fuer alle eingebauten Zeichen auf font_icons_* zurueck
// (Namen nach der normalen Groesse; bei UI_2X sind es 44/64/88 px)
#define F_ICON_S (&user_icon_font_24)
#define F_ICON_M (&user_icon_font_32)
#define F_ICON_L (&user_icon_font_44)
#elif UI_2X
#define F_ICON_S (&font_icons_44)
#define F_ICON_M (&font_icons_64)
#define F_ICON_L (&font_icons_88)
#else
#define F_ICON_S (&font_icons_24)
#define F_ICON_M (&font_icons_32)
#define F_ICON_L (&font_icons_44)
#endif

void theme_init();

// Bausteine
lv_obj_t *ui_label(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color);
lv_obj_t *ui_icon(lv_obj_t *parent, const char *icon, const lv_font_t *font, lv_color_t color);
// Schaltflaeche mit optionalem Icon; primary = Akzentfarbe
lv_obj_t *ui_button(lv_obj_t *parent, const char *icon, const char *text, bool primary, lv_event_cb_t cb, void *ud);
lv_obj_t *ui_icon_button(lv_obj_t *parent, const char *icon, lv_event_cb_t cb, void *ud, int size = 52);
// Einstellungszeile: Titel links, Wert rechts, optional Pfeil. Liefert das Wert-Label.
lv_obj_t *ui_row(lv_obj_t *parent, const char *title, const char *value, lv_event_cb_t cb, void *ud,
                 bool chevron = true, lv_obj_t **row_out = nullptr);
void ui_style_slider(lv_obj_t *s, lv_color_t color);
void ui_toast(const char *text);
void ui_plain(lv_obj_t *o);   // Standardstile entfernen, nicht scrollbar

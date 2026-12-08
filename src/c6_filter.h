// C6-Vorfilter (nur ESP32-P4, Beta): Mit der eigenen Funkchip-Firmware "soc-c6-hosted" (github.com/cyclemat/soc-c6-hosted)
// filtert der ESP32-C6 die Bluetooth-Werbepakete schon vor der SDIO-Leitung nach einer Liste von bis zu 64 Adressen.
// Das entlastet SDIO und P4 und hebt die 12er-Grenze der Whitelist im Controller auf. WLAN-Funkzeit spart es NICHT
// (C6 teilt sich die Antenne) – dafuer gibt es "Bluetooth am Panel aus" + externes Bluetooth-Modul (Satellit am Kabel).
//
// Ausfallsicher: Das Panel fragt den C6 beim Bluetooth-Start per Vendor-Befehl (HCI 0xFCE5), ob die Filter-Firmware
// laeuft. Antwortet er nicht mit "SOC", ist es die Original-Firmware -> alles bleibt wie bisher. Dieselbe Panel-Firmware
// laeuft also mit alter und neuer C6-Firmware. Die C6-Firmware startet im Modus "alles durch" und laesst bei leerer
// Liste ebenfalls alles durch – ein Fehler kann nie versehentlich alles blocken.
//
// Vendor-Befehle (OGF 0x3F): 0xE0 Modus (0 alles durch / 1 filtern), 0xE1 Liste leeren, 0xE2 Adressen anhaengen (je 6
// Byte wie ble_addr_t.val), 0xE4 freier Speicher im C6, 0xE5 Kennung ("SOC" + Version). 0xE3 (Bluetooth im C6 aus)
// nutzt das Panel nicht – "Bluetooth am Panel aus" startet den C6-Controller gar nicht erst (geht auch mit Original-FW).
//
// Alle Funktionen nur aus dem Bluetooth-Task (truma.cpp) aufrufen, nie aus Scan-Rueckrufen: sie warten auf die Antwort
// des Controllers (bis 2 s).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string>
#if __has_include("app_config.h")   // Victron Edition hat keine app_config.h
#include "app_config.h"
#endif

#if defined(BOARD_P4) && BOARD_P4
#define WITH_C6_FILTER 1
#else
#define WITH_C6_FILTER 0
#endif

#define C6F_MAX 64   // Plaetze der Liste im C6 (SOC_FILT_MAX in slave_bt.c)

#if WITH_C6_FILTER
void c6f_probe();                                        // einmal nach dem Bluetooth-Start (wiederholt bis Antwort)
bool c6f_present();                                      // Filter-Firmware erkannt
bool c6f_active();                                       // C6 filtert gerade
size_t c6f_count();                                      // Adressen in der Liste
// Filter setzen: on = filtern mit macs (n * 6 Byte), sonst alles durch. Sendet nur bei Aenderung (und alle 10 min zur
// Sicherheit erneut). true = Befehle gesendet.
bool c6f_sync(bool on, const uint8_t *macs, size_t n);
void c6f_set_user_off(bool off);                         // serieller Befehl "c6filter aus/an" (nicht gespeichert)
bool c6f_user_off();
bool c6f_heap(uint32_t &free_b, uint32_t &largest);      // freier Speicher im C6 (nur Filter-Firmware)
std::string c6f_status();                                // Zustandszeile fuer Debug/Info
void c6f_info_json(std::string &out);                    // JSON-Objekt fuer /api/info "c6" -> "filt"
#endif

# Fertige Firmware – Simple Open Camper Victron Edition (CYD 2,8" und Waveshare 7") – CYD Version 0.2.35, Waveshare 7" Version 0.2.11

Am einfachsten über den [⚡ Web-Flasher](https://cyclemat.github.io/simply-open-camper-victron-beta/). Die vorige Fassung
liegt in [`vorher/`](vorher/) (CYD 0.2.34, Waveshare 7" 0.2.10).

| Datei | Wofuer |
|---|---|
| [victron-display-cyd.bin](victron-display-cyd.bin) | **CYD 2,8", erstes Aufspielen per USB** (Deutsch): komplett (Bootloader, Partitionen, Firmware, Updater) – `esptool.py write_flash 0x0 victron-display-cyd.bin` – **loescht die Einstellungen** |
| [victron-display-cyd-en.bin](victron-display-cyd-en.bin) | dasselbe auf **Englisch** / **first install via USB** (English, erases settings) |
| [ota/victron-display-cyd.bin](ota/victron-display-cyd.bin) | CYD: **Update ueber die Weboberflaeche** des Displays (Deutsch) – Einstellungen bleiben |
| [ota/victron-display-cyd-en.bin](ota/victron-display-cyd-en.bin) | CYD: **update via the web interface** (English) – settings stay |
| [victron-display-cyd-st7789.bin](victron-display-cyd-st7789.bin) | **CYD mit ST7789-Display** (Beta, Deutsch): nur nehmen, wenn das Bild mit der normalen Firmware nicht stimmt – komplett, **loescht die Einstellungen** |
| [victron-display-cyd-en-st7789.bin](victron-display-cyd-en-st7789.bin) | dasselbe auf **Englisch** / **CYD with ST7789 display** (beta), first install |
| [ota/victron-display-cyd-st7789.bin](ota/victron-display-cyd-st7789.bin) | CYD ST7789: Update ueber die Weboberflaeche (Deutsch) |
| [ota/victron-display-cyd-en-st7789.bin](ota/victron-display-cyd-en-st7789.bin) | CYD ST7789: update via the web interface (English) |
| [ota/updater-esp32.bin](ota/updater-esp32.bin) | nur der kleine Updater (Adresse 0x2F0000), normalerweise nicht noetig |
| [victron-display-ws7.bin](victron-display-ws7.bin) | **Waveshare 7"** (ESP32-S3), erstes Aufspielen per USB: komplett – `esptool.py --chip esp32s3 write_flash 0x0 victron-display-ws7.bin` (nur Deutsch) – **loescht die Einstellungen** |
| [ota/victron-display-ws7.bin](ota/victron-display-ws7.bin) | **Waveshare 7"**: Update im Browser-Editor des Displays (Einstellungen → Info → Firmware aktualisieren) |

Neu in 0.2.35 (CYD, Beta): Die Libelle im Vollbild liegt wie das Fahrzeug daneben (Deichsel bzw. Fahrerhaus
links, Heck rechts), auch gedreht. Stand von Simple Open Camper 0.2.35.

Neu in 0.2.34 (CYD, Beta, ungetestet): Wasserwaage mit MPU-6050 am Stecker CN1 (GPIO 27 = SDA, GPIO 22 = SCL)
oder Ruuvi Tag – Kachel, Vollbild mit Draufsicht und Libelle (drehbar), Einrichtung in der Weboberfläche.
Neu in 0.2.33 (CYD, alles Beta): Alternativ-Firmware fuer CYDs mit ST7789-Display, CYD2USB (USB-C) wird erkannt,
Renogy-Powerstations und Smart Shunt 500, Stand von Simple Open Camper 0.2.33.
Neu in 0.2.24 (CYD, alles Beta): Phoenix-Wechselrichter am Cerbo GX/Venus OS über den GX Ein/Aus/ECO schalten,
Reifendruck per Bluetooth (ab Werk aus), Shelly Plus RGBW PM (Light- und RGB/RGBW-Modus), BrightEMS-Power-Stations
(Fossibot, AFERIY, Sydpower); Shelly: Senden ohne Bestätigung als Ersatz.
Neu in 0.2.9 (CYD) und Waveshare 7" 0.2.11: Phoenix Inverter Smart – Ein/Aus/ECO-Befehle korrigiert (schaltete
nicht), ECO mit Last wird als „ECO – Wechselrichter an“ angezeigt (Beta).
Neu in 0.2.8 (CYD, Auszug): Phoenix Inverter Smart per Bluetooth lesen und Ein/Aus/ECO schalten (Beta), Shelly
Plus/Pro/Gen3/Gen4 per Bluetooth schalten inkl. Messwerte des Plus Uni (Beta).
Neu im Waveshare 7" 0.2.10 (Stand Simple Open Camper 0.2.10): dasselbe – Phoenix Ein/Aus/ECO und Shelly per Bluetooth
(am Display unter Einstellungen → „Shelly (BT)“, ab Werk aus), jeweils Beta.
Neu in 0.2.7: neuer Name, Orion XS/Smart bedienen (Ein/Aus, Ladestrom – Beta), Waveshare 7" mit Live-Ansicht.
Alles: [CHANGELOG.md](../CHANGELOG.md).

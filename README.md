<p align="center">
  <img src="assets/banner_small.jpg" alt="Simple Open Camper (S.O.C.)" width="100%">
</p>

<h1 align="center"><img src="assets/van-right.svg" height="32" alt=""> Simple Open Camper – Victron Edition <img src="assets/van-left.svg" height="32" alt=""></h1>

> [!IMPORTANT]
> **Dieses Repository ist umgezogen.** Die Victron Edition ist jetzt Teil des Hauptprojekts
> **[Simple Open Camper](https://github.com/cyclemat/simple-open-camper)**. Hier gibt es keine Firmware, keinen
> Flasher und keinen Quellcode mehr.
>
> **This repository has moved.** The Victron Edition is now part of the main project
> **[Simple Open Camper](https://github.com/cyclemat/simple-open-camper)**. There is no firmware, flasher or source
> code here any more.

## 🇩🇪 Alles in einem Projekt

Wir haben die Victron Edition in das große Projekt gepackt. So müssen wir nicht mehr zwei Repositories pflegen, die
Softwarepflege läuft besser, und das Victron-Display bekommt jede neue Version gleichzeitig mit den Panels – mit
derselben Versionsnummer. Außerdem arbeiten wir an einer neuen Funktion zum Bauen der Firmware, die auf dem
gemeinsamen Projekt aufsetzt.

Am Display selbst ändert sich nichts.

| | |
|---|---|
| ⚡ **Firmware aufspielen** | [Online-Flasher von Simple Open Camper](https://cyclemat.github.io/simple-open-camper/flasher/) → Bereich „Satelliten und Zubehör“ → **Victron-Display CYD 2,8"** (Deutsch oder Englisch, auch für ST7789-Displays) |
| 🔄 **Vorhandenes Display aktualisieren** | im Online-Flasher **„Nur Firmware (Update)“** – die Einstellungen bleiben. Oder in der Weboberfläche des Displays unter **Firmware → Hochladen** die Datei `victron-display-cyd.bin` aus [`release/ota/`](https://github.com/cyclemat/simple-open-camper/tree/main/release/ota) |
| 📖 **Anleitung** | [Wiki: Victron Edition](https://github.com/cyclemat/simple-open-camper/wiki/Victron-Display) |
| 🐞 **Fehler und Wünsche** | [Issues im Hauptprojekt](https://github.com/cyclemat/simple-open-camper/issues) – bitte neue Meldungen dort anlegen |
| 📝 **Änderungen** | [Changelog](https://github.com/cyclemat/simple-open-camper/blob/main/CHANGELOG.md) |
| 💻 **Quellcode** | [simple-open-camper](https://github.com/cyclemat/simple-open-camper) – Umgebung `esp32-cyd-victron` im Ordner `satellite/` |

**Waveshare 7":** Die eigene Victron-Firmware für das Waveshare 7" gibt es nicht mehr. Dort die normale Panel-Firmware
„Waveshare 7" (7B)“ aus dem Online-Flasher nehmen – sie kann alles der Victron Edition und mehr.

Die bisherigen Meldungen (Issues) in diesem Repository bleiben lesbar.

## 🇬🇧 Everything in one project

We have moved the Victron Edition into the main project. That way we no longer have to maintain two repositories,
software maintenance works better, and the Victron display gets every new version together with the panels – with the
same version number. We are also working on a new way to build the firmware that builds on the shared project.

Nothing changes on the display itself.

| | |
|---|---|
| ⚡ **Install the firmware** | [Simple Open Camper online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) → section "Satelliten und Zubehör" → **Victron-Display CYD 2,8"** (German or English, also for ST7789 displays) |
| 🔄 **Update an existing display** | in the online flasher **"Nur Firmware (Update)"** (firmware only) – settings are kept. Or upload `victron-display-cyd-en.bin` from [`release/ota/`](https://github.com/cyclemat/simple-open-camper/tree/main/release/ota) in the display's web interface under **Firmware → Upload** |
| 📖 **Manual** | [Wiki: Victron Edition](https://github.com/cyclemat/simple-open-camper/wiki/EN-Victron-Display) |
| 🐞 **Bugs and wishes** | [issues in the main project](https://github.com/cyclemat/simple-open-camper/issues) – please open new reports there |
| 📝 **Changes** | [changelog](https://github.com/cyclemat/simple-open-camper/blob/main/CHANGELOG.md) |
| 💻 **Source code** | [simple-open-camper](https://github.com/cyclemat/simple-open-camper) – environment `esp32-cyd-victron` in the folder `satellite/` |

**Waveshare 7":** the separate Victron firmware for the Waveshare 7" is no longer available. Use the normal panel
firmware "Waveshare 7" (7B)" from the online flasher – it does everything the Victron Edition does and more.

The existing issues in this repository stay readable.

## 📄 Lizenz / License

[PolyForm Noncommercial 1.0.0](LICENSE)

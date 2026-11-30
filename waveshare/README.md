# Waveshare 7" – Quellcode / source code

**Deutsch** – Quellcode der Simple Open Camper Victron Edition für das Waveshare ESP32-S3-Touch-LCD-7B. Eigenes
PlatformIO-Projekt mit eigenem Paketordner (`.pio/packages`): Der **erste Build** lädt die Werkzeuge und baut das
Arduino-Framework einmalig neu (custom_sdkconfig) – das dauert. Danach geht es schnell, und ein Build des CYD im
Hauptordner stört das Waveshare nicht (und umgekehrt).

```
pio run -d waveshare               # bauen (aus dem Hauptordner)
pio run -d waveshare -t upload     # bauen und per USB aufspielen
```

In VS Code: diesen Ordner `waveshare/` als eigenen Ordner öffnen (PlatformIO erkennt ihn dann als Projekt).
Fertige Firmware ohne Bauen: [Web-Flasher](https://cyclemat.github.io/simply-open-camper-victron-beta/).

**English** – Source code of the Simple Open Camper Victron Edition for the Waveshare ESP32-S3-Touch-LCD-7B. A separate
PlatformIO project with its own package folder (`.pio/packages`): the **first build** downloads the tools and rebuilds
the Arduino framework once (custom_sdkconfig), which takes a while. After that builds are fast, and building the CYD in
the main folder does not disturb the Waveshare build (and vice versa). Build: `pio run -d waveshare`, upload:
`pio run -d waveshare -t upload`. In VS Code open the folder `waveshare/` on its own.

Dieser Ordner wird aus dem Hauptprojekt [Simple Open Camper](https://github.com/cyclemat/simply-open-camper) erzeugt
(`tools/export_victron_ws7.py`). / Generated from the main project.

# Changelog – Simple Open Camper Victron Edition

Neueste Version oben. *Beta* = eingebaut, aber noch nicht an echter Hardware getestet – Rückmeldungen willkommen.

## 0.2.57 – 2026-12-22

CYD 2,8" mit Firmware 0.2.57 (Stand Simple Open Camper 0.2.57). Das Waveshare 7" bleibt auf 0.2.11.
Der Touch läuft mit dieser Fassung am Test-CYD (CYD2USB, ST7789); der Fall „Debug-Log an“ ist dort noch nicht nachgestellt.

**Behoben**
- 👆 **Touch reagierte nach dem Einschalten des Debug-Logs nicht mehr** (Issue #12) *(Beta – Touch am Test-CYD geprüft, der Fall „Debug-Log an“ noch nicht)*:
  Touch und Speicherkarten-Slot teilten sich im Chip denselben SPI-Baustein. Jede Suche nach einer Speicherkarte
  (ohne Karte alle 30 s) hängte dem Touch den Dateneingang ab – das Bild lief weiter, Antippen ging erst nach einem
  Neustart mit ausgeschaltetem Log wieder. Der Touch läuft jetzt über Software-SPI an denselben Pins; an der
  Verdrahtung ändert sich nichts.
- 📡 **Bluetooth-Filter ließ keine Pakete durch** *(Beta, am Gerät noch nicht bestätigt)*: Seit 0.2.8 standen die
  Adressen der eingerichteten Geräte gespiegelt im Filter – mit Filter kam nichts an, der Wächter schaltete ihn nach
  einigen Minuten ab. Jetzt stimmen die Adressen; verbundene Geräte zählen nicht mehr als „verstummt“.
- 🔌 **Cerbo GX**: Jedes Display meldet sich mit einer eigenen MQTT-Kennung an (vorher auf allen Geräten gleich – zwei
  Displays am selben GX konnten sich gegenseitig hinauswerfen).

**Neu**
- 🧊 **Iceco-Kühlboxen per Bluetooth** *(Beta, an keiner Box getestet)*: Ist- und Solltemperatur, Spannung, Ein/Aus.

## 0.2.53 – 2026-12-20

CYD 2,8" mit Firmware 0.2.53 (Stand Simple Open Camper 0.2.53). Das Waveshare 7" bleibt auf 0.2.11.
Großer Sprung von 0.2.35: Die Firmware ist bei uns gebaut, aber **an keinem CYD getestet** – Rückmeldungen willkommen.
Die bisherige Fassung liegt unter `release/vorher/`.

**Behoben**
- 🐞 **Debug-Log legte das Display lahm** (Issue #12) *(Ursache vermutet, am Gerät nicht nachgestellt)*: Ohne
  Speicherkarte sammelte das Log bis zu 16 KB im ohnehin knappen Arbeitsspeicher – danach war das Gerät im WLAN
  nicht mehr erreichbar. Jetzt höchstens 2 KB. Eine Speicherkarte ist **nicht nötig**: Das Log lässt sich in der
  Weboberfläche ansehen und herunterladen.
- 🔵 **Shelly per Bluetooth** (Issue #15) *(Beta)*: Scheitert die Verbindung, obwohl der Shelly gerade gesendet hat,
  versucht es das Display sofort ein zweites Mal. Das Debug-Log nennt jetzt den genauen Fehler, die Dauer und das
  letzte Signal.
- 📡 **Victron-Geräte „kein Empfang“ nach einigen Minuten**: Der Wächter des Bluetooth-Filters schaltet jetzt auch ab,
  wenn ein kurz vorher gehörtes Gerät verstummt.
- 🧾 **Debug-Log** verliert beim Start keine Zeichen mehr und zeigt nach einem Absturz die Absturzstelle.

**Verbessert**
- 🔌 **Cerbo GX / Venus OS**: Reicht der Speicher für die Verbindung nicht, meldet das Display das klar und versucht
  es nach einer Minute erneut, statt stumm zu bleiben.
- ⛽ **Gasflaschen-Sensor Rotarex DIMES** *(Beta, an keinem Sensor getestet)* wird in der Suche der Gas-/Tanksensoren
  erkannt.

## 0.2.35 – 2026-12-10

CYD 2,8" mit Firmware 0.2.35 (Stand Simple Open Camper 0.2.35). Das Waveshare 7" bleibt auf 0.2.11.

**Verbessert**
- 📐 **Wasserwaage:** Die Libelle im Vollbild liegt jetzt wie das Fahrzeug daneben – Deichsel bzw. Fahrerhaus links,
  Heck rechts (bisher oben/unten), auch gedreht.

## 0.2.34 – 2026-12-09

CYD 2,8" mit Firmware 0.2.34 (Stand Simple Open Camper 0.2.34). Das Waveshare 7" bleibt auf 0.2.11.

**Neu**
- 📐 **Wasserwaage** *(Beta, ungetestet)*: Sensor **MPU-6050 am Stecker CN1** (3,3 V, GND, GPIO 27 = SDA, GPIO 22 = SCL)
  oder **Ruuvi Tag** per Bluetooth. Kachel mit dem, was zu tun ist (Wohnwagen: Seite und Stützrad in cm, Reisemobil:
  Keilhöhe je Rad), antippen = Vollbild mit Draufsicht und Libelle, drehbar um 0°/90°/180°/270° für ein quer
  eingebautes Display. Einrichten in der Weboberfläche: Fahrzeugmaße, Nullpunkt, Assistent für die Einbaulage.
  Ab Werk aus. Ausnahme von „keine neuen Funktionen fürs CYD“ (Wunsch des Projekts).

## 0.2.33 – 2026-12-08

CYD 2,8" mit Firmware 0.2.33 (gleicher Stand wie Simple Open Camper). Das Waveshare 7" bleibt auf 0.2.11.

**Neu**
- 📟 **Alternativ-Firmware für CYDs mit ST7789-Display** *(Beta)* – manche CYDs haben statt des ILI9341 einen ST7789
  (Bild blass, falsche Farben). Im Web-Flasher Gerät **„CYD ST7789“** wählen bzw. die Dateien mit `-st7789` nehmen.
  Der CYD2USB mit USB-C wird von der normalen Firmware selbst erkannt. Danke an ulrichhorn76 (Issue #18).

**Verbessert**
- 📟 **CYD mit USB-C („CYD2USB“)** – das Display wird beim Start erkannt; vorher war das Bild farblos, gespiegelt und
  gedreht. Am CYD2USB geprüft.
- 🔋 **Renogy** *(Beta, am Victron-Display nicht getestet)*: Renogy-Powerstations (Renogy 500 am BT-1/BT-2, PEX) mit
  Ladestand und Leistungen, Smart Shunt 500, Erkennung wie die Renogy-App (Laderegler und DC-DC-Lader mit eigenem
  Bluetooth).
- 🔋 Stand des Hauptprojekts 0.2.33: Verbesserungen und Fehlerbehebungen bei Akkus (BMS), Mopeka und Shelly per
  Bluetooth – Einzelheiten im [Changelog von Simple Open Camper](https://github.com/cyclemat/simple-open-camper/blob/main/CHANGELOG.md).
  Am Victron-Display noch nicht getestet *(Beta)*.

**Behoben**
- 🔋 Akku- und Renogy-Werte galten bei jedem Abruf kurz als veraltet („kein Empfang“) – behoben wie in Simple Open
  Camper 0.2.33.
- 🛠️ **Selbst bauen brach ab** („mbedtls/aes.h: No such file or directory“): die Plattform „stable“ ist inzwischen
  Arduino 4.0. platformio.ini nimmt jetzt fest die getestete Version 55.03.312 (Issue #18).

## 0.2.24 – 2026-12-02

CYD 2,8" mit Firmware 0.2.24 (gleicher Stand wie Simple Open Camper). Das Waveshare 7" bleibt auf 0.2.11.

**Neu**
- 🔌 **Phoenix-Wechselrichter über den GX schalten** *(Beta, ungetestet)* – hängt der Phoenix per VE.Direct an einem
  Cerbo GX bzw. Venus OS (z. B. Raspberry Pi), lässt er sich jetzt auch über den GX (MQTT) **Ein / Aus / ECO**
  schalten: Wechselrichter-Kachel des GX 2 s drücken. GX, VRM und Display zeigen denselben Stand, auch wenn im VRM
  umgeschaltet wird; Bluetooth ist dafür nicht nötig. Am GX muss MQTT im LAN eingeschaltet sein (Rückmeldung eines
  Testers, Issue #12).
- ⚡ **BrightEMS-Power-Stations** *(Beta, ungetestet)* – alles, was mit der App BrightEMS läuft: Fossibot
  F2400/F3600 (Pro), AFERIY P210/P310, Sydpower N052/N066, ABOK. Ladestand, Leistung rein/raus, Restzeit, AC- und
  DC-Ausgang schalten. Protokollwissen aus [ESP-FBot](https://github.com/Ylianst/ESP-FBot) (Apache-2.0), eigene Umsetzung.
- 🛞 **Reifendruck per Bluetooth** *(Beta, ungetestet)* – Sensoren von SuperSense und baugleiche (Werbepakete, keine
  Verbindung): Druck, Temperatur, Batterie je Rad als Kachel. Weboberfläche → Karte „Reifendruck“: suchen (dabei das Rad
  drehen), hinzufügen, Rad zuordnen. Ab Werk aus.
- 💡 **Shelly Plus RGBW PM** *(Beta, ungetestet)* – im Modus „Light“ vier Dimmer-Kacheln, im Modus „RGB“/„RGBW“ eine
  Licht-Kachel in der Farbe des Lichts (Ein/Aus; Helligkeit wie eingestellt). Issue #15.

**Behoben**
- Shelly per Bluetooth: Nimmt ein Shelly die Anfrage nicht an („Senden fehlgeschlagen“), versucht es das Display jetzt
  auch ohne Bestätigung; der Status nennt die Fehlernummer (für Rückmeldungen).

## 0.2.9 – 2026-11-29

**Neu**
- 🖥️ **Waveshare 7": Quellcode im Repository** – Ordner `waveshare/`, eigenes PlatformIO-Projekt mit eigenem
  Paketordner (CYD und Waveshare bauen sich gegenseitig das Framework nicht neu). Bauen: `pio run -d waveshare`.
- 🖥️ **Waveshare 7" Firmware 0.2.11** (Stand Simple Open Camper 0.2.11) mit der Phoenix-Korrektur unten.
- 📟 **README: GX Display Emulation (Waveshare 7")** *(Beta)* – Beschreibung mit vier Screenshots: eine ganze Seite wie
  das Display eines Victron GX (Kurzinfo, Übersicht, Füllstände, Meldungen, Einstellungen), Werte per MQTT vom Cerbo GX.
  Die passende Waveshare-Firmware folgt mit dem nächsten Update.

**Behoben**
- Phoenix Inverter Smart *(Beta)*: Ein / Aus / ECO schaltete nicht (Rückmeldung eines Testers). Befehle und Startfolge
  jetzt wie beim Phoenix üblich (Befehlsbyte 0x03 statt 0x00, längere Startfolge). Als „bestätigt“ gilt nur noch der
  gewünschte Modus – vorher reichte der alte Stand, den der Wechselrichter laufend mitschickt. Klappt das Umschalten
  nicht, zeigt die Kachel den echten Modus und „Gerät hat den Schalter nicht bestätigt“.
- Phoenix im ECO-Modus mit Last zeigte „Wechselrichter an“ wie im normalen Betrieb – jetzt „ECO – Wechselrichter an“.
- Fehlersuche: Bei eingeschaltetem Debug-Log schreibt das Panel die ersten Antworten des Phoenix je Verbindung mit
  (Weboberfläche → Fehlersuche).

## 0.2.8 – 2026-11-29

**Neu**
- 🔌 **Phoenix Inverter Smart per Bluetooth** *(Beta, ungetestet)* – Victron-Datensatz 0x03 („Instant Readout“):
  Kachel „Wechselrichter“ mit AC-Leistung (VA) und Zustand (Aus, Sparbetrieb/ECO, Wechselrichter an, Fehler), dazu
  Batteriespannung, AC-Spannung und -Strom. Hinzufügen wie die anderen Victron-Geräte mit dem Schlüssel aus VictronConnect.
  **Ein / Aus / ECO** schalten: Kachel 2 s drücken → drei Knöpfe. Wie beim Orion per kurzer Bluetooth-Verbindung mit der
  PIN aus VictronConnect (ab Werk 000000, Knopf „PIN“ in der Weboberfläche).
- 🔌 **Shelly per Bluetooth schalten** *(Beta, ungetestet)* – Shelly Plus/Pro/Gen3/Gen4 (z. B. Plus 1, Plus 2PM,
  Plus Uni) ohne WLAN direkt per Bluetooth (Shelly-API „BLE RPC“, Passwort möglich). Weboberfläche → „Shelly per
  Bluetooth“: einschalten, suchen, hinzufügen; ab Werk aus. Je Relais eine Kachel (Bernstein = an), kurz gedrückt halten
  schaltet um; Leistung/Energie, wenn der Shelly misst. **Shelly Plus Uni:** zusätzlich eine Kachel mit Spannung,
  Temperatur-/Feuchtefühlern (DS18B20/DHT22), Eingängen und Impulszähler. Stand alle 30 s, Befehle sofort; bis 8 Shellys.
  Build-Schalter `-DWITH_SHELLY_BLE=0`.
- 🖥️ **Waveshare 7" (Firmware 0.2.10, gleicher Stand wie Simple Open Camper 0.2.10)** – Phoenix Inverter Smart mit
  Ein / Aus / ECO (Kachel antippen) und **Shelly per Bluetooth** *(Beta, ungetestet)*: am Display unter Einstellungen →
  „Shelly (BT)“ einschalten, suchen, hinzufügen (ab Werk aus); Messwerte des Plus Uni in der Unterzeile der Kachel.

**Behoben**
- Englisch: Die Wechselrichter-Kachel hieß „Inverting“ statt „Inverter“ (Gerätename und Zustand waren dasselbe Wort).
  Der Zustand heißt jetzt „Wechselrichter an“ / „Inverting“.

## 0.2.7 – 2026-11-23

**Neu**
- 🏷️ **Neuer Name: „Simple Open Camper – Victron Edition“** (vorher „Victron-Display (Beta)“) – für das CYD 2,8" und
  das Waveshare 7". Das Repository und die Adresse des Web-Flashers bleiben gleich.
- 🔌 **Orion XS / Orion Smart bedienen** *(Beta, ungetestet)* – Kachel 2 s drücken (Waveshare 7": antippen): **Ein/Aus**
  und **Ladestrom (max.)** mit − / +. Per Bluetooth direkt (kurze Verbindung mit der PIN aus VictronConnect, ab Werk
  000000 – Knopf „PIN“ bei Victron per Bluetooth) oder über den Cerbo GX (Ein/Aus des DC-DC-Laders). Die
  Notfall-Rückladung geht weiter nur in VictronConnect.
- 📱 Waveshare 7": **Live-Ansicht** im Browser (`http://<display>/live`) – Kacheln am Handy oder PC bedienen.
- 🐞 Waveshare 7": Debug-Log auch am Bildschirm schaltbar (Einstellungen → Info).
- 🐞 **Debug-Log (Fehlersuche)** – Karte „Fehlersuche (Debug-Log)“ in der Weboberfläche, ab Werk aus: alle Meldungen
  mit Uhrzeit, alle 60 s Speicher und WLAN, Grund des letzten Neustarts. Mit microSD-Karte im CYD als Dateien
  (Ordner `logs`), sonst die letzten 8 KB im Arbeitsspeicher; ansehen, herunterladen, löschen im Browser.

## 0.2.5 – 2026-11-20

**Neu**
- 🏕️ **Hobby** *(Beta, nur Waveshare 7")* – Wohnwagen/Reisemobile von Hobby: über die HobbyConnect-Box per Bluetooth
  oder per Kabel am LSG (CI-BUS, RS232-Wandler, UART und Pins wählbar), beide ab Werk aus. Lichter schaltbar,
  Bordbatterie als Batteriewächter-Kachel, Wasser, Temperaturen, Heizung, Kühlschrank, Klima.

**Verbessert**
- **Sensoren und Heizung/Kühlbox nicht mehr unter „Akkus“:** eigene Karten „Sensoren per Bluetooth“ und „Dieselheizung
  und Kühlbox per Bluetooth“, jeweils mit eigener Suche (Waveshare 7": Menüpunkt „Sensoren“, Heizung/Kühlbox unter
  „Gas“). Waveshare 7": bis zu 12 Bluetooth-Geräte statt 6.
- Gefundene Ruuvi-, SwitchBot-, Simarine-, BTHome-Sensoren, Heizungen und Kühlboxen tragen in der Suchliste jetzt den
  richtigen Namen (vorher teils „Power Quarry“).
- Waveshare 7": linke Leiste der Einstellungen scrollt (feste Zeilenhöhe).
- Waveshare 7": Browser-Editor mit **Seitenleiste** wie am Display (Netzwerk, Shelly, Anzeige, Gas, Victron, Akkus,
  Power Stations, Sensoren, Fahrzeug, Sicherung, Info); Hobby auch im Browser einstellbar.
- Waveshare 7": Browser-Editor **am Handy** bedienbar – unten Geräte · Panel · Einstellungen, Kacheln als Liste.
- README: Verdrahtung des RS232-TTL-Wandlers für den Hobby-CI-BUS ergänzt.

## 0.2.4 – 2026-11-19

**Neu**
- 🔋 **Zellspannungen** jetzt auch bei JK-BMS, ANT, Eco-Worthy, Renogy-Akku und Vatrer.
- 🔋 Akku-Übersicht (Kachel 2 s drücken): zusätzlich Kapazität, Gesundheit, Zellen min–max mit Δ und jede Zelle
  einzeln; wischen zum Blättern.
- 🔥 **Dieselheizung** *(Beta)* – Vevor/Hcalory (AA55/AA66, auch verschlüsselt), HeaterCC/AirHeater (ABBA):
  Zustand, Stufe/Soll, Innen-/Brennkammertemperatur, Spannung, Fehler; ein/aus, Stufe ±, Temperatur ±.
- 🧊 **Kühlbox** *(Beta)* – Alpicool, IceCube/Plug-in Festivals, Bodega, Brass Monkey: Ist/Soll je Zone, Spannung;
  ein/aus, Soll ±.
- 📡 **BTHome** *(Beta)* – Shelly BLU, Xiaomi mit pvvx-Firmware u. v. a.: Temperatur/Feuchte bzw. Zustand
  (Tür, Bewegung, Nässe, Taster), auch verschlüsselt.
- ⚖️ **Senso4s** *(Beta)* – Gasflaschen-Waage Basic/Plus per Bluetooth, eingerichtet wie Mopeka: Füllstand in % und kg.

## 0.2.3 – 2026-11-19

**Neu**
- 💧 **Simarine STRx-Tanksensoren** *(Beta)* – STR1/STR2/STR3 per Bluetooth-Broadcast. Offen lesbar oder verschlüsselt
  mit dem Schlüssel des Sensors aus der Simarine-App (kein App-Key nötig). Füllstand, Inhalt in Litern, Tankart.

**Verbessert**
- Feld „PIN / Passwort“ nimmt bis zu 32 Zeichen an (Simarine-Schlüssel).

## 0.2.1 – 2026-11-19

**Neu**
- 🌡️ **Ruuvi** *(Beta)* – Ruuvi Tag und Ruuvi Air: Temperatur, Luftfeuchte, Luftdruck, CO₂, Feinstaub, Batterie.
- 🌡️ **SwitchBot** *(Beta)* – Meter, Meter Plus, Outdoor Meter: Temperatur, Luftfeuchte, Batterie. Kein Hub nötig.
- 🔋 **CS-BATTERIES** *(Beta)* – Anmeldung der CS-App automatisch; eigenes Passwort im Feld „PIN / Passwort“.
- 🔋 **JBD-Akkus**: Zellspannungen, weitere Bluetooth-Variante (FFE0).

**Verbessert**
- Feld „PIN / Passwort“ nimmt auch Buchstaben an.

## 0.2.0 – 2026-11-19

**Neu**
- 🛢️ **Mopeka** – Gas- und Tanksensoren per Bluetooth.
- 💧 **SuperSense-Tankmodul** *(Beta)*.
- 🖥️ **Waveshare 7"** – dieselbe Firmware mit Einstellungen am Bildschirm, Shelly und eingebautem MQTT-Broker.
- 🔋 Akkus mit Bluetooth-BMS und ⚡ Power Stations, Kopplungs-PIN.
- 🌍 Englische Fassung, Web-Flasher mit Sprach- und Geräteauswahl.

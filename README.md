> [!TIP]
> **🚐 Das komplette Projekt / the full project:** Die Victron Edition ist ein Teil von **Simple Open Camper** – mit
> Touch-Panels (7" ESP32-P4 und Waveshare, rundes 1,46"-Panel), Satelliten, Zigbee, Regeln, Home Assistant, Tailscale
> und der Android-App „S.O.C. Live“. The Victron Edition is part of Simple Open Camper – panels, satellites, Zigbee,
> rules, Home Assistant, Tailscale and the Android app:
> **[github.com/cyclemat/simple-open-camper](https://github.com/cyclemat/simple-open-camper)**

<p align="center">
  <img src="assets/banner_small.jpg" alt="Simple Open Camper (S.O.C.)" width="100%">
</p>

<h1 align="center"><img src="assets/van-right.svg" height="32" alt=""> Simple Open Camper – Victron Edition <img src="assets/van-left.svg" height="32" alt=""></h1>

<h3 align="center">Victron, Gas und Akkus im Camper – auf dem 2,8"-Touch-Display (CYD) oder dem 7"-Waveshare. Cerbo GX per WLAN, Victron-Geräte, Gas und Akkus direkt per Bluetooth. Lokal, ohne Cloud.</h3>

<p align="center">
  <img src="https://img.shields.io/badge/Hardware-CYD%202%2C8%22%20%7C%20Waveshare%207%22-0089D0" alt="Hardware">
  <img src="https://img.shields.io/badge/Victron-Cerbo%20GX%20%7C%20Instant%20Readout-005CA9" alt="Victron">
  <img src="https://img.shields.io/badge/Gas-Truma%20LevelControl-E30613" alt="Truma LevelControl">
  <img src="https://img.shields.io/badge/Gas-Mopeka-2E7D32" alt="Mopeka">
  <img src="https://img.shields.io/badge/Cloud-keine-brightgreen" alt="Ohne Cloud">
  <img src="https://img.shields.io/badge/Lizenz-PolyForm%20Noncommercial-blue" alt="Lizenz PolyForm Noncommercial">
  <img src="https://img.shields.io/badge/Version-0.2.34-F3A43B" alt="Version">
</p>

> Die schlanke Ausgabe von Simple Open Camper (S.O.C.) für alle, die **Victron, Gas und Akkus** sehen und bedienen
> wollen – auf dem kleinen 2,8"-Display für rund 15 € oder auf dem 7"-Waveshare mit Einstellungen direkt am Bildschirm.

<p align="center">
  <img src="assets/victron_preview.png" alt="Vorschau: zwei Seiten mit je vier Kacheln (Batterie, Solar, MultiPlus, Gas, Booster, Landstrom, Ladegerät)" width="100%">
</p>

<p align="center"><b><a href="https://cyclemat.github.io/simply-open-camper-victron-beta/">⚡ Direkt im Browser aufspielen – Web-Flasher</a></b><br>
<sub>Deutsch oder Englisch · Chrome oder Edge am PC/Mac, Display per USB anschließen, Sprache wählen, „Installieren“ klicken.</sub><br>
<sub>🇬🇧 German or English · <a href="https://cyclemat.github.io/simply-open-camper-victron-beta/">web flasher</a>: connect via USB, pick the language, click “Install”.</sub></p>

---

## ℹ️ Stand

Die Victron Edition gibt es für **zwei Geräte** – gleiche Funktionen, verschiedene Größe:

| | 📟 **CYD 2,8"** | 🖥️ **Waveshare 7"** |
|---|---|---|
| Board | ESP32-2432S028R („Cheap Yellow Display“), 320×240, resistiver Touch | Waveshare ESP32-S3 Touch-LCD 7", 1024×600, Multitouch |
| Einrichten | Weboberfläche im Browser | direkt am Bildschirm, Feinschliff im Browser-Editor |
| Sprache | Deutsch oder Englisch | Deutsch |
| Extras | Ampel-LED, Lichtsensor | Shelly über MQTT, eingebauter MQTT-Broker, Hobby-Wohnwagen, Live-Ansicht im Browser |
| Bezugsquelle | [bei Amazon](https://link.amazon/B00jjmvuF) | [bei Amazon](https://www.amazon.de/dp/B0FDQXKFJ5) |

Beide laufen. Funktionen mit *(Beta)* sind eingebaut, aber **noch nicht an echter Hardware getestet** –
Rückmeldungen und Fotos sind sehr willkommen (siehe [Fehler und Wünsche](#-fehler-und-wünsche)).

> ⚠️ **CYD: Der Speicher ist voll.** Das CYD (ESP32 ohne PSRAM) ist mit den jetzigen Funktionen am Limit – der
> Programmspeicher ist zu 88 % belegt, im Betrieb bleiben nur rund 20 KB Arbeitsspeicher frei. **Neue Funktionen kommen
> deshalb nicht mehr aufs CYD** (ein Versuch mit einer GX-Übersicht als eigene Seite ließ es neu starten) – einzige
> Ausnahme ist die Wasserwaage *(Beta)*. Es bekommt weiter Fehlerbehebungen. Wer mehr will: das **Waveshare 7"** oder im großen Projekt
> [Simple Open Camper](https://github.com/cyclemat/simple-open-camper) das **Freenove 2,8" Touch** (ESP32-S3 mit 8 MB PSRAM,
> gleiche Größe wie das CYD, *Beta*).
>
> *EN:* **The CYD is out of memory.** With its current features the CYD (ESP32 without PSRAM) is at its limit, so it
> will **not get new features** any more (the only exception is the spirit level, *beta*) – only bug fixes. For more, use the **Waveshare 7"** or the **Freenove 2.8" Touch**
> (ESP32-S3 with 8 MB PSRAM, same size) in the main project.

## ✨ Was es kann

| | |
|---|---|
| 🔋 **Cerbo GX** (optional) | Batterie, Solar (Summe und jeder Laderegler einzeln), Netz/Landstrom, Ladegerät, Wechselrichter, DC-DC-Lader (Orion XS/Smart), Lichtmaschinenregler, DC-System – per MQTT im WLAN, der GX wird automatisch gefunden |
| 🔥 **Truma LevelControl** | Füllstand der Gasflaschen (%, kg, Akku des Sensors) per Bluetooth, bis zu 4 Sensoren |
| 💧 **SuperSense** *(Beta)* | Tankmodul „SSBT…“ (bis 4 Tanksensoren, auch SuperSense PRO mit Bluetooth) per Bluetooth – **ungetestet**, Rückmeldungen willkommen |
| 💧 **Simarine STRx** *(STR1 getestet, STR2/STR3 Beta)* | Tanksensoren STR1/STR2/STR3 per Bluetooth-Broadcast – offen oder mit dem Schlüssel aus der Simarine-App, **kein App-Key nötig** – **STR1 erfolgreich getestet**, STR2/STR3 ungetestet |
| 🔥 **Dieselheizung** *(Beta)* | Vevor/Hcalory (AirHeaterBLE), HeaterCC/AirHeater – an/aus, Stufe/Temperatur, Fehler; bedienbar in der Weboberfläche – **ungetestet** |
| 🧊 **Kühlbox** *(Beta)* | Alpicool, IceCube/Plug-in Festivals, Bodega u. a. – Ist/Soll je Zone; bedienbar in der Weboberfläche – **ungetestet** |
| 📡 **BTHome** *(Beta)* | Shelly BLU (Tür, Bewegung, Taster, H&T), Xiaomi mit pvvx-Firmware u. v. a. – Zustand bzw. Temperatur/Feuchte, auch verschlüsselt – **ungetestet** |
| 🌡️ **Ruuvi** *(Beta)* | Ruuvi Tag / Ruuvi Air per Bluetooth: Temperatur, Luftfeuchte, Luftdruck (Air: CO₂, Feinstaub) – **ungetestet** |
| 📐 **Wasserwaage** *(Beta)* | CYD: wie schief Wohnwagen oder Reisemobil stehen und was zu tun ist (Seite/Stützrad in cm bzw. Keilhöhe je Rad), Vollbild mit Draufsicht und Libelle, drehbar – Sensor **MPU-6050 am Stecker CN1** oder **Ruuvi Tag** – **ungetestet** |
| 🌡️ **SwitchBot** *(Beta)* | Thermo-Hygrometer Meter, Meter Plus, Outdoor Meter per Bluetooth: Temperatur, Luftfeuchte, Batterie – **ungetestet** |
| ⚖️ **Senso4s** *(Beta)* | Gasflaschen-Waage Basic/Plus per Bluetooth – Füllstand in % und kg – **ungetestet** |
| 🛢️ **Mopeka** | Gasflaschen und Tanks per Bluetooth (Pro Check, Pro Plus, Pro Check Universal/H2O, Pro-200, TD40/TD200, Lippert BottleCheck, Check Standard/XL), bis zu 4 Sensoren |
| 📶 **Victron Bluetooth** | SmartSolar, SmartShunt/BMV, Orion/DC-DC, Blue Smart/Phoenix Smart Ladegeräte, Phoenix Inverter Smart *(Beta)* – „Instant Readout“, auch ganz ohne Cerbo |
| 🔋 **Akkus per Bluetooth** | Super B, Power Quarry/Shentec, Daly/Bulltron, JBD/Xiaoxiang, CS-BATTERIES (Beta), JK-BMS, LiTime/Redodo/PowerQueen, Renogy, Eco-Worthy, ANT, Vatrer: Ladezustand, Spannung, Strom, Temperatur, Zellen – nur lesen |
| ☀️ **Renogy per Bluetooth** | Laderegler (Rover/Wanderer/Adventurer mit BT-1/BT-2), DC-DC-Lader, Wechselrichter, Smart Shunt 300 – Solarleistung, Ladephase, Ertrag, Batterie – nur lesen |
| 🔌 **Power Stations** (ungetestet) | Bluetti, Allpowers, Anker SOLIX, EcoFlow: Ladezustand, Leistung rein/raus – AC- und DC-Ausgang schaltbar |
| 🎛️ **MultiPlus steuern** | Netzstrom-Begrenzung (− / +) und Schalter (Ein, Aus, Nur Laden, Nur Wechselrichter); eigenständige Ladegeräte: Begrenzung und Ein/Aus |
| 🔌 **Orion bedienen** *(Beta)* | Orion XS / Orion Smart **ein- und ausschalten** und den **Ladestrom (max.)** einstellen – direkt per Bluetooth (PIN aus VictronConnect) oder über den Cerbo GX (Ein/Aus) – **ungetestet** |
| 🔌 **Phoenix Inverter bedienen** *(Beta)* | Phoenix Inverter Smart **Ein / Aus / ECO** – direkt per Bluetooth (PIN aus VictronConnect) – **ungetestet** |
| 💡 **Shelly per Bluetooth** *(Beta)* | Shelly Plus/Pro/Gen3/Gen4 **schalten** ohne WLAN (bis 8 Geräte); **Plus Uni** mit Spannung, Temperatur, Feuchte und Eingängen – ab Werk aus – **ungetestet** |
| 🧩 **Nur echte Werte** | Kacheln entstehen automatisch – nur für Geräte, die wirklich Werte liefern. Keine leeren Kacheln |
| 🚦 **Ampel-LED** | Die RGB-LED auf der Rückseite zeigt Batterie oder Gas: bis 10 % rot, bis 50 % orange, darüber grün |
| 👆 **Bedienung** | 4 oder 2 Kacheln pro Seite, Wischen zum Blättern, Antippen zum Bedienen, Dimmen nach Wunsch |
| 🌐 **Weboberfläche** | WLAN, Cerbo, Bluetooth-Geräte, Reihenfolge und Namen der Kacheln, Helligkeit, Firmware-Update |
| 🔒 **Sicher eingerichtet** | Einrichtungsseite öffnet sich von selbst (wie bei WLED), eigenes Zugangspasswort ist Pflicht |

## 🚐 Das große Projekt: Simple Open Camper

Die Victron Edition ist der kleine Bruder. Das **komplette Simple Open Camper** ist ein Touch-Bedienteil für den
ganzen Camper und **jetzt öffentlich**: **[github.com/cyclemat/simple-open-camper](https://github.com/cyclemat/simple-open-camper)**
– mit eigenem [⚡ Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/).

| | |
|---|---|
| 🖥️ **7"-Panels** | Waveshare ESP32-S3 7" und Elecrow CrowPanel ESP32-P4 7", dazu ein rundes 1,46"-Display mit Drehknopf |
| 🎨 **Eigene Oberfläche** | Kacheln, Seiten und Hintergründe im Browser per Drag & Drop gestalten |
| 💡 **Zigbee** | Lampen, Steckdosen, Taster, Bewegungsmelder – über Zigbee2MQTT oder direkt mit eingebautem Funkmodul |
| 🧩 **Regeln** | „Wenn … und falls … dann …“ mit grafischen Bausteinen, z. B. Bewegungslicht oder Dimmen per Taster |
| 🔥 **Heizung und Gas** | Truma (LevelControl, iNet X, CP Plus), Alde, Mopeka |
| 🔋 **Energie** | alles aus diesem Display – Victron, Cerbo GX, Akkus, Power Stations – und mehr |
| 🛰️ **Satelliten** | kleine ESP32 im Fahrzeug für Tanksonden, Temperaturen, Relais, Wasserwaage; dazu Zusatzdisplays wie dieses |
| 📡 **Lokal** | alles im eigenen WLAN, ohne Cloud – auf Wunsch mit eingebautem MQTT-Broker |
| 🏠 **Home Assistant** | eigene Integration (HACS) und ESPHome-/Tasmota-Geräte per MQTT-Discovery |
| 📲 **App** | „S.O.C. Live“ für Android – das Panel aufs Handy, mit eingebautem Tailscale auch von unterwegs |

## 🏠 Home Assistant *(geplant)*

Die Victron Edition braucht kein Home Assistant. Im großen Simple Open Camper gibt es die
[Home-Assistant-Integration](https://github.com/cyclemat/simple-open-camper-HA-Integration) schon (Beta); für die
Victron Edition ist geplant:

- **Display → HA:** Das Display meldet seine **lokalen** Bluetooth-Geräte per MQTT-Discovery an Home Assistant –
  Gasflaschen (Truma LevelControl, Mopeka), Victron-Geräte per Bluetooth, Akkus und Power Stations, SuperSense.
- **HA → Display:** Werte und Schalter aus Home Assistant als Kacheln (über die HA-API mit Zugangstoken).

**Kein Daten-Kreislauf:** Gemeldet wird nur, was direkt am Display hängt. Was das Display schon per MQTT bekommt –
vor allem die Werte vom **Cerbo GX** (dafür hat HA eine eigene Victron-Integration) – wird **nicht** weitergemeldet.
Werte aus Home Assistant gehen nie zurück an HA, und Topics unter `homeassistant/` liest das Display nie als Eingang.

## 🛒 Hardware

**Klein: CYD 2,8".** Nur ein Board, keine Verkabelung: **ESP32-2432S028R** („Cheap Yellow Display“, CYD) – ESP32 mit 2,8"-Display
320×240 und resistivem Touch, Micro-USB. Strom über USB (5 V) aus dem Bordnetz, z. B. mit einem USB-Einbau-Lader.

👉 **Bezugsquelle:** [ESP32-2432S028R bei Amazon](https://link.amazon/B00jjmvuF)

| | |
|---|---|
| Chip | ESP32-WROOM-32, 4 MB Flash, kein PSRAM |
| Display | ILI9341 320×240 an HSPI (SCLK 14, MOSI 13, MISO 12, CS 15, DC 2), Hintergrundlicht GPIO 21 |
| Touch | XPT2046 (CLK 25, MOSI 32, MISO 39, CS 33, IRQ 36) – ein Finger (kein Multitouch) |
| RGB-LED | Rückseite, rot GPIO 4, grün GPIO 16, blau GPIO 17 (Low = an) – Ampel-Anzeige |
| Lichtsensor | LDR vorne neben dem Display, GPIO 34 – automatische Helligkeit |

### 🖥️ Groß: Waveshare 7"

Die Victron Edition gibt es auch **groß**: auf dem **Waveshare ESP32-S3 Touch-LCD 7"** (1024×600, kapazitiver
Multitouch, 8 MB PSRAM). Gleiche Geräte wie beim kleinen Display, aber mit **Einstellungen direkt am Bildschirm**:

- WLAN wählen, Victron-Geräte und Akkus suchen, Cerbo GX finden, Gasflaschen einrichten – alles per Fingertipp
- **Victron** (Bluetooth und Cerbo GX), **Gas** (Truma LevelControl, Mopeka), **Akkus und Power Stations**,
  **SuperSense-Tankmodul** (Beta)
- **Shelly**-Schalter und -Dimmer über MQTT – auf Wunsch mit **eingebautem MQTT-Broker**, kein eigener Server nötig
- **Hobby-Wohnwagen/-Reisemobile** *(Beta)*: Lichter schalten, Bordbatterie, Wasser, Temperaturen, Heizung,
  Kühlschrank, Klima – über die **HobbyConnect-Box per Bluetooth** oder per **Kabel am LSG** (CI-BUS, RS232-TTL-Wandler,
  z. B. MAX3232 an der UART-Stiftleiste GPIO 15/16). Beides ab Werk aus: **Einstellungen → Fahrzeug**.
  Verdrahtung: Wandler **VCC an 3,3 V** (nicht 5 V), GND an GND, TXD des Wandlers an GPIO-RX, RXD an GPIO-TX;
  RS232-Seite an den Hobby-Kabelsatz „Bluetooth-Modul“. Kommt nichts an: RX/TX tauschen.
  **Niemals RS232 (±12 V) direkt an den ESP32!**
- **Orion XS / Orion Smart bedienen** *(Beta)*: Kachel antippen → Ein/Aus und Ladestrom (max.), wie beim MultiPlus
- **Live-Ansicht im Browser** (`http://<display>/live`): die Kacheln am Handy oder PC bedienen, mit Zugangspasswort
- Kacheln erscheinen von selbst, sobald ein Gerät Werte liefert; Feinschliff (Seiten, Größen, Hintergründe) im
  Browser-Editor des Displays
- vorerst **nur Deutsch** und **nur als fertige Firmware** (Web-Flasher: Gerät „Waveshare 7"“ wählen)

👉 **Bezugsquelle:** [Waveshare ESP32-S3 Touch-LCD 7" bei Amazon](https://www.amazon.de/dp/B0FDQXKFJ5)

## 📟 GX Display Emulation (Waveshare 7") *(Beta)*

Auf dem Waveshare 7" kann eine **ganze Seite wie das Display eines Victron GX** aussehen und funktionieren –
angelehnt an Victrons Oberfläche **GUI v2**. Unten sitzt eine Leiste mit fünf Bereichen:

| Bereich | Was du siehst |
|---|---|
| **Kurzinfo** | Ladestand als großer Ring mit Spannung, Strom, Leistung und Restzeit; links Solar und Landstrom (Balken = Anteil am Eingangslimit), rechts AC- und DC-Verbraucher; darunter vier Füllstände |
| **Übersicht** | AC-Eingang, Wechselrichter/Lader, AC-Verbraucher, Solar, Batterie und DC-Verbraucher – laufende Punkte auf den Leitungen zeigen, wohin die Energie fließt. Antippen öffnet das Detailfenster (Eingangslimit, Ein/Aus) |
| **Füllstände** | Tanks mit Füllung von unten in der Farbe des Inhalts, dazu Temperatursensoren – vom GX und von den Sensoren am Display (Gas, Bluetooth). Im Browser-Editor einzeln abwählbar |
| **Meldungen** | Alarme, Warnungen und Infos des GX mit Gerät und Uhrzeit, einzeln oder alle quittieren; eine rote Zahl an der Leiste zeigt offene Meldungen |
| **Einstellungen** | die Einstellungen des GX wie in GUI v2: Allgemein, Konnektivität, VRM, Integrationen, System-Setup – mit Schaltern, Auswahllisten und Zahlenfeldern |

<p align="center">
  <img src="assets/victron/gx-kurzinfo.png" alt="GX Display Emulation auf dem Waveshare 7&quot;: Kurzinfo mit Ladestand-Ring, Solar, Netz, AC- und DC-Verbrauchern" width="49%">
  <img src="assets/victron/gx-uebersicht.png" alt="GX Display Emulation: Übersicht mit Netz, Wechselrichter/Lader, AC-Verbrauchern, Solar, Batterie und DC-Verbrauchern, Energiefluss als Punkte" width="49%">
</p>
<p align="center">
  <img src="assets/victron/gx-meldungen.png" alt="GX Display Emulation: Meldungen des GX, Reiter Aktiv und Verlauf" width="49%">
  <img src="assets/victron/gx-einstellungen.png" alt="GX Display Emulation: Einstellungen des GX, Seite Anzeige und Erscheinungsbild mit Werten vom GX" width="49%">
</p>

### Was heißt hier „Emulation“?

Das Waveshare zeigt **kein Bild vom GX**. Der GX schickt keine Bildschirminhalte übers Netz: GUI v2 läuft auf dem GX
selbst (GX Touch bzw. HDMI) und bei der Remote Console als Programm im Browser. Das Display baut die Ansicht
deshalb **selbst nach**:

- Die Werte kommen **direkt vom Cerbo GX per MQTT** – im lokalen Netz, ohne Cloud, über dieselbe Verbindung wie die
  Victron-Kacheln.
- Gezeichnet wird alles **im Design der Victron Edition** (Kacheln, Farben, Schrift). Aufbau und Bedienung
  orientieren sich an GUI v2, es ist aber keine Kopie des Victron-Bildschirms.
- Das **Einstellungsmenü** wird aus der quelloffenen Victron-Oberfläche GUI v2 erzeugt: Seiten, Texte (Deutsch und
  Englisch) und GX-Pfade stammen von dort (Lizenz „Victron Energy OS license v1“, Hinweis in
  `src/gxmenu/LICENSE-victron.txt` – *This code is based on Victron Energy code*). Kein offizielles Produkt von
  Victron Energy.
- Änderungen gehen **sofort an den GX**. Alles außer den Anzeige-Einstellungen des GX fragt vorher nach.
- Ein Einstellungspunkt erscheint nur, wenn dein GX ihn liefert – was dein System nicht hat, bleibt unsichtbar.
- Das Display fragt nur die Werte der gerade offenen Einstellungsseite ab (schont Speicher und Netz).

Ohne Cerbo GX funktionieren Kurzinfo, Übersicht und Füllstände trotzdem – mit den Werten der Bluetooth-Geräte
(Instant Readout, Akkus, Gas). Meldungen und Einstellungen brauchen den GX.

**Noch nicht dabei:** Seiten einzelner Geräte (z. B. die MultiPlus-Einstellungen), Knöpfe wie „GX neu starten“ und
Texteingaben.

### Einrichten

1. Den Cerbo GX mit dem Display verbinden (siehe [Cerbo GX verbinden](#cerbo-gx-verbinden-optional)); am GX muss
   MQTT eingeschaltet sein.
2. Den Browser-Editor des Displays öffnen und eine Seite wählen oder mit **+** eine neue anlegen.
3. Rechts unter **Inhalt der Seite** den Schalter **„Ganze Seite: Victron-Übersicht“** einschalten und speichern.
   Die Kacheln dieser Seite bleiben gespeichert und kommen zurück, wenn du den Schalter wieder ausschaltest.
4. Optional: unter **Füllstände** einzelne Tanks und Sensoren abwählen, und unter **Einstellungen → Anzeige**
   „Nur das Einstellungs-Symbol zeigen“ wählen – dann verschwinden Seitenreiter und Uhr oben, die Seiten wechselst du
   durch Wischen.

## 🔑 Die zwei Passwörter

| | Wofür | Ab Werk | Ändern |
|---|---|---|---|
| **Zugangspasswort** | Anmelden an der Weboberfläche (Einstellungen ändern) | `panelsat` – **muss beim ersten Öffnen geändert werden** | Weboberfläche → „Zugangspasswort ändern“ |
| **WLAN-Passwort** | Verbinden mit dem Einrichtungs-WLAN „SOC-Victron-…“ | `panelsat`, eingeschaltet | Weboberfläche → Einrichtungs-WLAN: eigenes Passwort oder ganz ausschalten (offenes WLAN) |

Die beiden sind **unabhängig**: Wer das Zugangspasswort ändert, ändert das WLAN-Passwort nicht. Auch bei offenem
Einrichtungs-WLAN kann ohne Zugangspasswort niemand etwas einstellen.

## 🚀 Erste Einrichtung

1. **Firmware aufspielen** (siehe unten).
2. Am Handy oder Laptop mit dem WLAN **SOC-Victron-XXXXXX** verbinden – WLAN-Passwort ab Werk **`panelsat`**.
3. Die **Einstellungsseite öffnet sich von selbst** (wie bei einem Gast-WLAN). Falls nicht: im Browser
   **http://4.3.2.1/** öffnen. Meldet das Handy „kein Internet“, trotzdem verbunden bleiben.
4. **Eigenes Zugangspasswort vergeben:** Standardpasswort `panelsat` eingeben, neues Zugangspasswort
   (mindestens 8 Zeichen) zweimal eingeben. Damit meldest du dich künftig an der Weboberfläche an.
5. Optional unter **Einrichtungs-WLAN**: eigenes WLAN-Passwort setzen oder den Passwortschutz ausschalten.
6. **WLAN eintragen:** „Netze suchen“, Netz antippen, Passwort eingeben, Speichern. Das kann das eigene WLAN des
   Cerbo GX sein („venus-…“) oder das WLAN im Fahrzeug/zuhause, in dem der Cerbo hängt.
7. Danach erreichst du die Weboberfläche im WLAN unter **http://soc-victron-xxxxxx.local/** oder über die IP-Adresse:
   am Display von oben nach unten wischen (oder die Kachel „Einrichten“ antippen) – dann stehen Name, WLAN und
   Adresse groß auf dem Bildschirm.

Ohne WLAN-Verbindung öffnet das Display nach 30 Sekunden wieder sein Einrichtungs-WLAN.

### Cerbo GX verbinden (optional)

1. Am Cerbo GX: *Einstellungen → Dienste → MQTT im LAN (Klartext)* einschalten.
2. In der Weboberfläche bei **Cerbo GX**: „Cerbo GX verwenden“ anhaken und speichern.
3. „Automatisch suchen“ findet den GX unter 172.24.24.1 (eigenes WLAN des Cerbo), am Router (Gateway) oder als
   `venus.local` / `einstein.local`. Alternativ die Adresse von Hand eintragen.
4. Alles, was der GX liefert, erscheint automatisch als Kachel.

Ab Werk ist der Cerbo **aus** – wer nur Bluetooth-Geräte hat, braucht ihn nicht.

### Victron-Geräte per Bluetooth

1. In der Weboberfläche bei **Victron per Bluetooth**: „Geräte suchen“ (3 Minuten).
2. Gefundenes Gerät „Hinzufügen“ und den **Schlüssel** eintragen. Den findest du in VictronConnect:
   *Gerät → Einstellungen (Zahnrad) → ⋮ → Produktinfo → Instant Readout → Details anzeigen → Verschlüsselungsschlüssel*.
3. Sobald das erste Paket ankommt, erscheint die Kachel.

Bluetooth startet erst, wenn ein Gerät eingerichtet ist oder gesucht wird.

### Truma LevelControl (Gasflaschen)

1. **Truma-App schließen** – der Sensor spricht immer nur mit einem Gerät.
2. In der Weboberfläche bei **Truma LevelControl**: „Sensoren suchen“, dann am Sensor kurz die Taste drücken
   (LED blinkt).
3. Gefundenen Sensor „Hinzufügen“ und benennen, z. B. „Flasche links“.
4. Gemessen wird automatisch alle 10 Minuten (einstellbar 2–240) oder per „Jetzt messen“.
   Die Kachel erscheint mit der ersten Messung.

### Mopeka (Gasflaschen und Tanks)

1. In der Weboberfläche bei **Mopeka**: „Sensoren suchen“, dann am Sensor die Sync-Taste drücken.
2. Gefundenen Sensor „Hinzufügen“ und benennen, dann **Flasche/Tank** wählen (Vorgabe oder „Eigene Maße“:
   Füllhöhe leer/voll in mm und Inhalt).
3. Die Sensoren senden ihre Werte von selbst – keine Kopplung, die Mopeka-App bleibt nutzbar.
   Die Kachel erscheint mit dem ersten Messwert.

**Senso4s** *(Beta, ungetestet)*: Die Gasflaschen-Waage Basic/Plus wird genauso bei **Mopeka** gesucht und erscheint
als „Senso4s Basic“ bzw. „Senso4s Plus“. Flasche und Nullabgleich vorher in der Senso4s-App einrichten, hier die
Flaschengröße wählen (für kg). Sie meldet sich alle 15 Minuten; Hinweise wie „Nullabgleich nötig“ oder „Batterien
leer“ stehen im Status.

### SuperSense (Beta, ungetestet)

- **Tankmodul** („SSBT…“): erscheint bei **Sensoren suchen** als „SuperSense Tankmodul (Beta)“. Hinzufügen – je
  angeschlossenem Tanksensor eine Kachel mit Füllstand (ohne Kalibrierung: Rohwert 2475 = voll) und Temperatur.
  Die SuperSense-App dabei schließen.

Das Protokoll ist nachgebaut, nicht vom Hersteller dokumentiert. Bitte meldet, ob die Werte stimmen (Issue).

### Simarine STRx-Tanksensoren (STR1 getestet, STR2/STR3 Beta)

Die Simarine-Tanksensoren **STR1** (analog), **STR2** (NMEA 2000) und **STR3** (RV-C) können ihren Füllstand per
Bluetooth senden („Broadcast“). Das Display hört nur mit – keine Kopplung, **kein App-Key nötig**.

1. In der App **Simarine Connect** den Tank einrichten (Höhe, Inhalt, Tankart, Kalibrierung).
2. Je Sensor **Device Management → Broadcast Settings → Broadcast Mode** einschalten – **ab Werk ist er aus**.
3. Modus wählen:
   - **Open** – Füllstand, Inhalt und Tankart für jeden lesbar. Nichts weiter einzutragen; am einfachsten zum Ausprobieren.
   - **Low / Medium / High Security** – Füllstand verschlüsselt. Jeder Sensor hat **seinen eigenen Schlüssel**: in der
     App **Show Encryption Key** antippen und die **32 Zeichen** beim Hinzufügen bzw. später im Feld **PIN / Passwort**
     eintragen. Der Schlüssel ist nicht die 4-stellige Geräte-PIN der App. Bei Medium/High sendet der Sensor Inhalt und
     Tankart nicht mit – dann zeigt das Display nur Prozent.
4. **Simarine-App schließen bzw. vom Sensor trennen** – solange ein Handy verbunden ist, sendet der Sensor nicht.
5. In der Weboberfläche bei **Sensoren per Bluetooth** „Sensoren suchen“. Der Sensor erscheint als „Simarine STRx“. Hinzufügen –
   Kachel mit Füllstand, im Detail Inhalt in Litern, Tankart und ob der Funk offen oder verschlüsselt ist.

Fehlt der Wert, steht der Grund im Status: Broadcast aus, Schlüssel fehlt, Schlüssel passt nicht. Wird der Schlüssel in
der Simarine-App neu erzeugt, den neuen eintragen. Nicht als einzige Messung für sicherheitskritische Füllstände nutzen.

### Ruuvi und SwitchBot (Beta, ungetestet)

Ruuvi Tag und Ruuvi Air senden ihre Werte offen per Bluetooth – keine Kopplung, kein Passwort, die Ruuvi-App darf
offen bleiben. Bei **Sensoren suchen** erscheint der Sensor als „Ruuvi“, hinzufügen, fertig: Kachel mit Temperatur und
Luftfeuchte (Ruuvi Air zusätzlich CO₂), im Detail auch Luftdruck, Feinstaub und Batterie.

**Dieselheizung und Kühlbox** *(Beta, ungetestet)*: werden bei „Heizung/Kühlbox suchen“ (eigene Karte) als „Dieselheizung“ bzw. „Kühlbox“
gefunden. Hersteller-App vorher schließen; Kühlbox beim ersten Mal ggf. Settings-Taste an der Box drücken. In der
Akku-Karte gibt es dann Knöpfe für **Ein/Aus** und **− / +** (Heizung: Stufe bzw. Temperatur, Kühlbox: Soll). Bei einem
Heizungsfehler (E…) ist nur noch Ausschalten möglich.

**BTHome** (Shelly BLU, Xiaomi mit pvvx-Firmware …) erscheint bei „Sensoren suchen“ als „BTHome“. Kachel mit
Temperatur/Feuchte bzw. dem Zustand („Tür offen“, „Bewegung“). Verschlüsselte Geräte: Schlüssel (32 Zeichen) ins
Feld **PIN / Passwort**.

Genauso die **SwitchBot**-Thermo-Hygrometer (Meter, Meter Plus, Outdoor Meter): erscheinen als „SwitchBot Meter“,
Kachel mit Temperatur und Luftfeuchte, im Detail der Batteriestand. Ein SwitchBot-Hub ist nicht nötig.

### Wasserwaage (Beta, ungetestet)

Zeigt, wie schief Wohnwagen oder Reisemobil stehen und was zu tun ist: beim **Wohnwagen** welche Seite und das Stützrad
wie viele Zentimeter, beim **Reisemobil** die Keilhöhe je Rad (rot, wenn die Keile nicht reichen). Die Kachel
„Wasserwaage“ antippen öffnet das **Vollbild** mit Draufsicht und Libelle; antippen schließt es wieder.

**Sensor** – einer von beiden:
- **MPU-6050** (Platine GY-521, ein paar Euro) direkt am Stecker **CN1** des CYD:

  | CN1 | MPU-6050 |
  |---|---|
  | 3,3 V | VCC |
  | GND | GND |
  | GPIO 27 | SDA |
  | GPIO 22 | SCL |

  Das CYD liegt dann am besten fest im Fahrzeug (z. B. an der Wand) – der Sensor sitzt ja mit dran.
- **Ruuvi Tag** per Bluetooth: erst bei **Sensoren per Bluetooth** hinzufügen, dann bei der Wasserwaage auswählen.

**Einrichten** (Weboberfläche → Wasserwaage): einschalten, Sensor und Fahrzeug wählen, Spurweite und Achse bis Stützrad
bzw. Radstand und Keilhöhe eintragen. Auf einem ebenen Platz den **Nullpunkt** setzen, dann mit dem **Assistenten** die
Einbaulage bestimmen (Front anheben, optional rechte Seite). **Wo** der Sensor sitzt, ist egal, nur **wie herum**.
Ist das Display quer oder kopfüber eingebaut, dreht **Anzeige drehen** (0°/90°/180°/270°) Draufsicht und Libelle mit.

*EN:* **Spirit level (beta, untested):** MPU-6050 on connector CN1 (3.3 V, GND, GPIO 27 = SDA, GPIO 22 = SCL) or a
Ruuvi Tag. Set it up in the web interface (Spirit level): sensor, vehicle, dimensions, zero point, mounting assistant,
rotation of the view. Tap the tile on the display for the full-screen view.

### Akkus und Power Stations per Bluetooth

1. **App des Herstellers schließen** (z. B. „Be in Charge“, „Power Quarry“, „BullTron“, „Xiaoxiang“, „JK BMS“, „LiTime“) – der Akku spricht nur mit einem Gerät.
2. In der Weboberfläche bei **Akkus und Power Stations per Bluetooth**: „Akkus suchen“ (1 Minute).
3. Gefundenen Akku „Hinzufügen“ und benennen, z. B. „Bordbatterie“.
4. Das Display verbindet sich und bleibt verbunden. Super B bleibt verbunden und meldet seine Werte selbst. Alle anderen werden
   alle 20 Sekunden kurz verbunden und abgefragt (Power Quarry: Ladezustand einmal pro Minute). Die Kachel erscheint mit den ersten Werten.

**Zellspannungen:** Bei vielen Akkus sieht man jetzt auch jede einzelne Zelle – JBD/Xiaoxiang, CS-BATTERIES, JK-BMS,
Daly/Bulltron, ANT, Eco-Worthy, Renogy, Vatrer und Power Quarry/Shentec. Kachel **2 s drücken**: Übersicht mit
Kapazität, Gesundheit, Zellen min–max mit Differenz (Δ) und darunter jede Zelle einzeln (wischen zum Blättern). In
der Weboberfläche stehen die Zellen in der Akku-Karte.

Das Display liest nur – es schaltet am Akku nichts und ändert keine Einstellungen. Klappt die Verbindung nicht,
steht unter „Protokoll“ in der Akku-Karte, woran es hängt.

**PIN oder Passwort:** Verlangt ein Akku beim Koppeln eine PIN (z. B. Super B) oder ist in seiner App ein Passwort
gesetzt, beim Hinzufügen „Ja“ wählen bzw. später im Feld **PIN / Passwort** eintragen. **CS-BATTERIES** *(Beta,
ungetestet)*: Die Anmeldung der CS-App übernimmt das Display selbst – nur ein eigenes Passwort muss eingetragen werden.

**Power Stations** (Bluetti, Allpowers, Anker SOLIX, EcoFlow – ungetestet) richtest du genauso ein. In der Karte
erscheinen dann Knöpfe für den **AC- und DC-Ausgang**. **EcoFlow** braucht einmalig die Benutzer-ID deines Kontos:
in der Karte E-Mail und Passwort eintragen, das Display holt sie über das Internet (Passwort wird nicht gespeichert),
danach läuft alles lokal per Bluetooth ohne Internet.

### Ampel-LED auf der Rückseite

Die farbige LED auf der Rückseite des Boards zeigt einen Füllstand auf einen Blick:

| Füllstand | LED |
|---|---|
| bis 10 % | 🔴 rot |
| 11–50 % | 🟠 orange |
| über 50 % | 🟢 grün |
| kein Messwert | aus |

In der Weboberfläche unter **Ampel-LED** wählst du, was sie zeigt: **Automatisch** (Ladezustand der Batterie,
ohne Batteriemonitor das Gas), **Batterie** (SmartShunt/BMV per Bluetooth, Cerbo GX oder Akku per Bluetooth), **Gas** (Truma
LevelControl oder Mopeka, die leerste Flasche) oder **Aus**.

### MultiPlus / Ladegerät bedienen

Kachel **Netz**, **Ladegerät** oder **Wechselrichter** **2 Sekunden gedrückt halten** → Fenster mit

- **Netzstrom-Begrenzung**: − / + in ganzen Ampere (wird kurz nach dem letzten Tippen an den GX geschickt),
- **Schalter**: Ein, Aus, Nur Laden, Nur Wechselrichter (beim eigenständigen Ladegerät: Ein/Aus).

Erscheint nur, wenn der GX den Wert liefert **und** als einstellbar meldet (z. B. nicht, wenn ein Digital
Multi Control die Begrenzung festlegt). Dasselbe gibt es in der Weboberfläche beim Cerbo.

### Orion XS / Orion Smart bedienen *(Beta, ungetestet)*

Kachel des Orion **2 Sekunden gedrückt halten** (Waveshare 7": antippen) → Fenster mit

- **Ladestrom (max.)**: − / + in ganzen Ampere (1–50 A), wird dauerhaft im Orion gespeichert – wie in VictronConnect,
- **Schalter**: Ein / Aus.

**Per Bluetooth** (Orion als Victron-Gerät eingerichtet): Das Display verbindet sich dafür kurz mit dem Orion, schaltet
und trennt wieder; die Werte kommen weiter über „Instant Readout“. Dafür braucht es die **PIN aus VictronConnect** –
ab Werk `000000`, bei neueren Geräten steht sie auf dem Aufkleber. Eintragen: Weboberfläche bei **Victron per
Bluetooth** → Knopf **PIN** (Waveshare 7": Knopf „PIN“ im Kachelfenster). Die VictronConnect-App vorher trennen – der
Orion spricht nur mit einem Gerät.

> **Schlüssel ≠ PIN** – zwei verschiedene Dinge:
> - **Schlüssel** (Instant Readout, 32 Zeichen): nur zum **Lesen** der Werte aus den Funkpaketen, ganz ohne Verbindung.
>   Den braucht jedes Victron-Gerät.
> - **PIN** (6 Ziffern, Bluetooth-Kopplung): nur zum **Schalten**, denn Victron nimmt Befehle nur über eine echte
>   Verbindung an. Ab Werk `000000` – die nimmt das Display von selbst. Nur eintragen, wenn in VictronConnect eine
>   eigene PIN vergeben wurde (**Produktinfo → Bluetooth → PIN**).

**Über den Cerbo GX** (Orion per VE.Direct am GX): Ein/Aus, sobald der GX für den DC-DC-Lader einen Schalter meldet.

Die **Notfall-Rückladung** (Starterbatterie aus der Bordbatterie) des Orion XS lässt sich nur in VictronConnect starten –
Victron hat dafür keinen Befehl veröffentlicht.

## 👆 Bedienung am Display

| Geste | Wirkung |
|---|---|
| Wischen links/rechts | nächste/vorige Seite (Punkte unten zeigen die Seite) |
| Kachel 2 s gedrückt halten | MultiPlus/Ladegerät/Orion bedienen (wo möglich), Akku: Übersicht aller Werte |
| Von oben nach unten wischen | Name, WLAN und Adresse der Weboberfläche groß anzeigen (antippen schließt) |
| Berühren nach dem Dimmen | weckt nur auf |
| Beim Einschalten **2 s** drücken, dann loslassen | **Touch kalibrieren** (vier Pfeilspitzen antippen) |
| Beim Einschalten **10 s** drücken | **Zugangs- und WLAN-Passwort** auf `panelsat` zurücksetzen |

Welche Kacheln in welcher Reihenfolge und unter welchem Namen erscheinen, wie viele pro Seite, Helligkeit und
Dimmzeit stellst du in der Weboberfläche unter **Display** ein. Dort gibt es auch „Touch kalibrieren“.

**Helligkeit automatisch:** Der Lichtsensor vorne neben dem Display schaltet zwischen der normalen Helligkeit und
der „Helligkeit bei Dunkelheit“ um (ab Werk an). Nachts wird auch die Ampel-LED gedimmt. Unter **Display** steht der
aktuelle Messwert (größer = dunkler): Raum abdunkeln, Wert ablesen und etwas darunter als „Dunkel ab Messwert“
eintragen. Der Sensor ist auf diesen Boards eher grob – er unterscheidet hell und dunkel, mehr nicht.

## 🆘 Notfall: Einrichtungs-WLAN erzwingen

Auch ohne Touch und ohne Passwort kommst du immer wieder ran – über **schnelles Aus- und Einschalten**
(jeweils kürzer als 10 Sekunden laufen lassen, auch per Reset-Taste):

| | |
|---|---|
| **3×** hintereinander | Einrichtungs-WLAN geht sofort auf und bleibt bis zum nächsten Neustart an (WLAN-Daten bleiben) |
| **5×** hintereinander | WLAN-Verbindung gelöscht, Zugangs- und WLAN-Passwort auf Werkseinstellung (`panelsat`) – Geräte und Kacheln bleiben |

## 🔧 Firmware aufspielen

**Am einfachsten:** im Browser mit dem **[⚡ Web-Flasher](https://cyclemat.github.io/simply-open-camper-victron-beta/)**
(Chrome oder Edge am PC/Mac) – Display per USB anschließen, **Gerät** (CYD 2,8" oder Waveshare 7") und **Sprache**
wählen, „Installieren“ klicken, fertig. Löscht die Einstellungen, also nur für neue Displays; eingerichtete Displays über ihre Weboberfläche aktualisieren.

**Fertige Dateien** liegen im Ordner [`release/`](release/) dieses Repositorys – immer die neueste Fassung, die vorige
in `release/vorher/`:

- `release/victron-display-cyd.bin` – für das **erste Aufspielen per USB**, komplett (Bootloader, Partitionen,
  Firmware und der kleine Updater) an Adresse **0x0**, z. B. mit
  `esptool.py --chip esp32 write_flash 0x0 victron-display-cyd.bin` oder einem ESP-Web-Flasher.
  **Achtung:** löscht dabei die Einstellungen (WLAN, Geräte, Kacheln). Ein schon eingerichtetes Display per USB
  aktualisieren, ohne die Einstellungen zu verlieren: `esptool.py --chip esp32 write_flash 0x10000 ota/victron-display-cyd.bin`,
- `release/ota/victron-display-cyd.bin` – für spätere **Updates über die Weboberfläche** (**Firmware → Hochladen**).
- Englische Fassung: dieselben Dateien mit `-en` (`release/victron-display-cyd-en.bin`, `release/ota/victron-display-cyd-en.bin`).
- **CYD mit ST7789-Display** *(Beta)*: Manche CYDs haben statt des ILI9341 einen ST7789. Stimmt das Bild mit der normalen
  Firmware nicht (blass, falsche Farben, auf dem Kopf), die Alternativ-Firmware nehmen: im Web-Flasher Gerät
  **„CYD ST7789“** bzw. die Dateien mit `-st7789` (`release/victron-display-cyd-st7789.bin`,
  `release/ota/victron-display-cyd-st7789.bin`, englisch `…-cyd-en-st7789.bin`). Der CYD2USB mit USB-C braucht sie
  nicht – den erkennt die normale Firmware selbst. Danke an ulrichhorn76 (Issue #18).

**Selbst bauen** mit [PlatformIO](https://platformio.org/) (VS Code):

```
pio run -t upload                      # Deutsch
pio run -e cyd-victron-en -t upload    # Englisch
```

Englisch: Display-Texte stehen in `src/i18n/en.h`, die Weboberfläche entsteht beim Bauen aus `src/vicdisp/vd_page.h`
und dem Wörterbuch `tools/i18n/vicdisp_en.json` (`tools/i18n_page.py`).

Der erste Build lädt Framework und Werkzeuge in `.pio/packages` (eigener Paketordner) und dauert entsprechend.
Eigenes Startbild: `splash_cyd.jpg` (320×240, JPEG „baseline“) in den Projektordner legen.

**Waveshare 7" selbst bauen:** Der Quellcode liegt im Ordner [`waveshare/`](waveshare/), einem eigenen
PlatformIO-Projekt mit eigenem Paketordner (`waveshare/.pio/packages`). Der erste Build lädt die Werkzeuge und baut
das Arduino-Framework einmal neu, das dauert. Danach stören sich CYD und Waveshare nicht mehr: Ein Wechsel löst keinen
Framework-Neubau aus.

```
pio run -d waveshare -t upload         # Waveshare 7" (nur Deutsch)
```

## ❓ Häufige Fragen

- **Seite öffnet sich nicht von selbst?** Am Handy das WLAN „SOC-Victron-…“ einmal *vergessen* und neu
  verbinden, dann http://4.3.2.1/ im Browser öffnen. Mobile Daten kurz ausschalten hilft manchen Handys.
- **Touch trifft daneben?** Touch kalibrieren (beim Einschalten 2 s drücken oder in der Weboberfläche).
- **Kachel fehlt?** Es erscheinen nur Geräte mit echten Werten. Victron-Bluetooth: Schlüssel prüfen (Status in der
  Weboberfläche). Cerbo: MQTT im LAN am GX an? „Cerbo GX verwenden“ angehakt? LevelControl: Truma-App zu?
  „Jetzt messen“ drücken.
- **Cerbo trennt ab und zu?** Meist schwaches WLAN – näher an den GX oder dessen eigenes WLAN verwenden.

## 📝 Änderungen

Was sich von Version zu Version geändert hat: **[CHANGELOG.md](CHANGELOG.md)**

## 🔗 Fehler und Wünsche

Bitte hier als [Issue](../../issues) melden. Der Code wird automatisch aktualisiert – Pull Requests werden deshalb
nicht direkt übernommen, sondern von Hand eingearbeitet (siehe [CONTRIBUTING.md](CONTRIBUTING.md)).

**Log für die Fehlermeldung:** In der Weboberfläche bei **„Fehlersuche (Debug-Log)“** einschalten (ab Werk aus), den
Fehler nachstellen und das Log herunterladen – am besten an das Issue hängen. Mit microSD-Karte im CYD (Ordner `logs`)
bleibt das Log auch über einen Absturz oder Neustart hinweg erhalten; Waveshare 7": Editor → Einstellungen → Info.

---

<details>
<summary>🇬🇧 English (short)</summary>

**Simple Open Camper – Victron Edition**: lean firmware for the ESP32-2432S028R "Cheap Yellow Display" ([buy on Amazon](https://link.amazon/B00jjmvuF)) and the Waveshare 7" – shows all Victron values, gas levels and batteries as tiles –
from a Cerbo GX via WiFi (MQTT on LAN, auto-discovery, optional), from Victron devices via Bluetooth (Instant
Readout, incl. Phoenix Inverter Smart as beta – on/off/ECO via Bluetooth with the VictronConnect PIN); Shelly Plus/Pro/Gen3/Gen4 relays can be switched via Bluetooth
(beta, off by default), the Shelly Plus Uni also shows voltage, temperature/humidity and inputs and from Truma LevelControl and Mopeka gas/tank sensors via Bluetooth; SuperSense and Simarine STRx tank sensors (open or with the sensor's own key, no app key needed), Ruuvi and SwitchBot climate sensors as untested beta. Tap a
tile to set the MultiPlus input current limit and mode; Orion XS/Smart can be switched on/off and their maximum charging
current set (beta, via Bluetooth with the VictronConnect PIN, default 000000, or on/off via the Cerbo GX). Note: the
Instant Readout key only reads values; switching needs the Bluetooth pairing PIN (only enter it if you changed it in
VictronConnect). Setup: join WiFi `SOC-Victron-XXXXXX` (default password
`panelsat`), the setup page opens automatically (captive portal, http://4.3.2.1/), set your own access password
(web UI), then your WiFi. The setup WiFi password is separate (default `panelsat`, can be changed or switched off).
Emergency: power-cycle 3× quickly = setup WiFi on, 5× = reset WiFi and both passwords. Build with
PlatformIO: `pio run -t upload` (German) or `pio run -e cyd-victron-en -t upload` (English). Waveshare 7": source in
`waveshare/` (separate PlatformIO project with its own package folder, so CYD and Waveshare builds don't trigger a
framework rebuild of each other): `pio run -d waveshare -t upload`.

**Home Assistant (planned):** the display will report its **local** Bluetooth devices to HA via MQTT discovery
and show HA values as tiles. No data loop: values it already receives via MQTT (Cerbo GX) are not reported, values
from HA never go back to HA, topics below `homeassistant/` are never read as input.

**Big display:** the Victron Edition also runs on the **Waveshare ESP32-S3 Touch LCD 7"**
([Amazon](https://www.amazon.de/dp/B0FDQXKFJ5)) with settings right on the screen, Shelly support, a built-in
MQTT broker and Hobby caravans/motorhomes (HobbyConnect box via Bluetooth or CI-BUS cable, beta) – German only for now, ready-made firmware via the web flasher (choose “Waveshare 7"”).

**GX Display Emulation (Waveshare 7", beta):** a whole page can look and work like the display of a Victron GX
(inspired by GUI v2), with a bar at the bottom: **Brief** (state-of-charge ring, solar, shore power, AC/DC loads),
**Overview** (energy flow with moving dots), **Levels** (tanks and temperature sensors from the GX and the display's own
sensors), **Notifications** (acknowledge GX alarms) and **Settings** (the GX settings like in GUI v2). It is an
emulation, not a picture of the GX: the display reads and writes the values directly via MQTT and draws everything
itself. The settings menu is generated from Victron's open-source GUI v2 (texts, GX paths; Victron Energy OS license v1,
*this code is based on Victron Energy code*) – not an official Victron product. Writes outside the GX display settings
ask for confirmation. Turn it on in the browser editor: select a page → “Whole page: Victron overview”.

**The big brother is public:** [Simple Open Camper](https://github.com/cyclemat/simple-open-camper) – touch panels for
the whole camper (Zigbee, rules, Truma/Alde heating, Home Assistant, app, everything from this edition and more).

**Install from the browser:** [web flasher](https://cyclemat.github.io/simply-open-camper-victron-beta/) – choose **English**,
click “Install”. Ready-made files: `release/victron-display-cyd-en.bin` (first install via USB, address 0x0, erases
settings) and `release/ota/victron-display-cyd-en.bin` (update via the web interface).
**CYD with an ST7789 display** *(beta)*: some CYDs have an ST7789 instead of the ILI9341. If the picture is wrong with the
normal firmware (pale, wrong colours, upside down), use the alternative firmware: device **“CYD ST7789”** in the web
flasher, or the files `release/victron-display-cyd-en-st7789.bin` / `release/ota/victron-display-cyd-en-st7789.bin`.
The CYD2USB with USB-C does not need it – the normal firmware detects it. Thanks to ulrichhorn76 (issue #18).

If it helps you: **[☕ support CycleMat on PayPal](https://paypal.me/cyclemat)** – or with hardware from my **[🎁 Amazon wish list](https://www.amazon.de/hz/wishlist/ls/V9DTDQH5OGB7)**
</details>

## ❤ Support & Spenden

Das Projekt entsteht in der Freizeit. Wenn es dir hilft, freue ich mich über einen Kaffee:

**[☕ PayPal – CycleMat unterstützen](https://paypal.me/cyclemat)**

**Hardware hilft genauso:** Neue Panels, Sensoren und Victron-Geräte kann ich nur einbauen und testen, wenn ich sie hier habe. Wer das Projekt so unterstützen möchte: **[🎁 Meine Wunschliste bei Amazon](https://www.amazon.de/hz/wishlist/ls/V9DTDQH5OGB7)**

Kein Druck, keine Werbung, keine Bezahlschranke ❤

## 📄 Lizenz

[PolyForm Noncommercial 1.0.0](LICENSE) – nur nicht-kommerzielle Nutzung; kommerzielle Lizenzen (Verkauf der Firmware
oder von Geräten damit, gewerblicher Einbau) vergibt nur der Urheber. Teile in `src/third_party/` stehen unter eigenen
Lizenzen (siehe [dort](src/third_party/README.md)). Victron Energy, Cerbo GX, MultiPlus, SmartSolar usw. sind Marken der
Victron Energy B.V., Truma und LevelControl Marken der Truma Gerätetechnik GmbH & Co. KG, Mopeka Marke der Mopeka Products LLC, SuperSense Marke der comworks core GmbH; dieses Projekt ist kein
offizielles Produkt dieser Firmen und steht in keiner Verbindung zu ihnen.

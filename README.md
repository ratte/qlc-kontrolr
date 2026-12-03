# QLC-Kontrol

Touch-Bedienteil für [QLC+](https://www.qlcplus.org) auf dem **Panlee ZX3D95CE01S-TR-4848**
(WT32S3-86S: ESP32-S3 N16R8, 3,95" IPS 480 × 480, GC9503V, Touch FT6336U).
Die Oberfläche (LVGL 9) sendet jede Bedienung als **OSC über WLAN/UDP**.

![Screens](docs/design/screen1_buttons_1-6.png) ![](docs/design/screen2_buttons_7-12.png) ![](docs/design/screen3_farbe.png)

* **Screen 1 / 2:** je 6 Buttons mit Icon und Nummer 1–12, angewählter Zustand in Bernstein
* **Screen 3:** RGB-Regler (3 Farben) + Spektralauswahl
* OSC-Ziel (IP/Port), Adressen und Button-Verhalten fest in [`include/config.h`](include/config.h)

Design-Details: [`docs/design/`](docs/design/README.md)

## Schnellstart

1. VS Code + PlatformIO-Erweiterung installieren, Ordner öffnen.
2. `include/config_local.h` anlegen (wird nicht eingecheckt) und eigene Werte setzen:
   ```c
   #define WIFI_SSID      "MeinWLAN"
   #define WIFI_PASSWORD  "geheim"
   #define OSC_TARGET_IP  "192.168.1.100"
   #define OSC_TARGET_PORT 7700
   ```
   Alle anderen Werte aus `config.h` lassen sich dort ebenfalls überschreiben.
3. Board über den Downloader **ZXACC-ESPDB** per USB-C anschliessen, dann
   ```sh
   pio run -e zx3d95ce01s -t upload
   pio device monitor
   ```

## OSC-Nachrichten

| Bedienung | Adresse | Argument |
|---|---|---|
| Button 1–12 | `/qlc/button/<n>` | float `1.0` = an, `0.0` = aus |
| Rot / Grün / Blau | `/qlc/color/red` · `/green` · `/blue` | float `0.0 … 1.0` |
| optional alle drei | `OSC_COLOR_PATH_RGB` (Standard aus) | `,fff` |

`BUTTON_MODE` in `config.h`:

| Modus | Verhalten |
|---|---|
| `BUTTON_MODE_TOGGLE` (Standard) | Tippen schaltet an/aus, sendet 1.0 bzw. 0.0 |
| `BUTTON_MODE_RADIO` | pro Screen genau ein Button aktiv, der vorherige erhält 0.0 |
| `BUTTON_MODE_MOMENTARY` | 1.0 beim Drücken, 0.0 beim Loslassen |

### In QLC+ einrichten

1. *Eingänge/Ausgänge* → Universe wählen → **OSC** als Eingang aktivieren.
   Eingangsport = `7700 + Universe − 1` (Universe 1 → 7700), muss zu `OSC_TARGET_PORT` passen.
2. Im *Virtual Console* ein Widget anlegen → *Externer Eingang* → **Auto-Erkennung** →
   auf dem Display den Button / Regler bedienen.
3. Im Toggle-Modus Buttons in QLC+ auf **Flash** stellen (folgt 1.0/0.0 exakt);
   im Momentary-Modus funktionieren QLC+-Buttons im Modus *Toggle*.
4. Für die Farbe drei Slider (Level-Modus) an `/qlc/color/red|green|blue` lernen lassen und den
   RGB-Kanälen der Leuchten zuweisen.

## Projektaufbau

```
boards/                  Board-Definition (16 MB Flash, Octal-PSRAM)
include/config.h         WLAN, OSC-Ziel, Adressen, Button-Modus, Touch-Ausrichtung
include/lv_conf.h        LVGL-Konfiguration
src/main.cpp             Setup/Loop, LVGL-Anbindung
src/hal/                 GC9503V-Init + RGB-Panel, FT6336U-Touch, Pinbelegung
src/net/osc_udp.*        WLAN + OSC/UDP-Versand
src/osc/osc_message.*    OSC-Encoder (plattformunabhängig)
src/ui/                  Oberfläche (plattformunabhängig), icons/ = generierte Icons
src/sim/                 Headless-Simulator (PC) für Screenshots + UI-Test
assets/icons/            SVG-Quellen (Lucide, ISC)
tools/svg2lvgl.py        SVG -> LVGL-Bild-Konverter
docs/design/             Design-Doku + Screenshots
```

## Simulator

```sh
pio run -e sim -t exec
```
rendert die UI ohne Hardware, spielt Touch-Gesten ab, gibt die erzeugten OSC-Nachrichten aus und
schreibt Screenshots nach `docs/design/*.bmp`. Läuft auch in GitHub Actions.

## Icons austauschen

SVG nach `assets/icons/` legen, `python3 tools/svg2lvgl.py` ausführen (benötigt `rsvg-convert` oder
`cairosvg` sowie Pillow) und die Zuordnung `k_button_icons[]` in `src/ui/ui.cpp` anpassen.

## Hardware-Hinweise

* Display-Init (Sequenz, Timing, Pins) entspricht dem ESPHome-Modell `ZX3D95CE01S-TR-4848`.
  GPIO45/48 werden zuerst als Init-SPI, danach als RGB-Datenleitungen genutzt; GPIO41 (VSYNC) ist zugleich Panel-Reset.
* Kommen Berührungen gespiegelt oder gedreht an: `TOUCH_SWAP_XY`, `TOUCH_INVERT_X`, `TOUCH_INVERT_Y` in `config.h`.
* Helligkeit: `BACKLIGHT_LEVEL` (0–255, PWM auf GPIO5).

## Lizenz

GPL-3.0, siehe [LICENSE](LICENSE). Icons: Lucide (ISC).

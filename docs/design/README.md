# Design

Die Screenshots werden vom Headless-Simulator direkt aus dem Firmware-UI-Code gerendert
(`pio run -e sim -t exec`), zeigen also exakt das, was auf dem Display erscheint.

| Screen 1 – Buttons 1–6 | Screen 2 – Buttons 7–12 | Screen 3 – Farbe |
|---|---|---|
| ![](screen1_buttons_1-6.png) | ![](screen2_buttons_7-12.png) | ![](screen3_farbe.png) |

## Layout (480 × 480 px)

| Bereich | Höhe | Inhalt |
|---|---|---|
| Statuszeile | 40 px | Titel, WLAN-Status (eigene IP > OSC-Ziel), OSC-Aktivitätspunkt (grün = gesendet, rot = nicht gesendet) |
| Inhalt | 368 px | 3 × 2 Buttons à 144 × 166 px **oder** Farbseite |
| Tab-Leiste | 72 px | `1 - 6` · `7 - 12` · `Farbe` |

## Farben

| Rolle | Wert |
|---|---|
| Hintergrund | `#0E1015` |
| Panel (Status-/Tab-Leiste) | `#161A23` |
| Button normal | `#1C212D`, Rahmen `#2C3344` |
| Button gedrückt | `#272E3E` |
| Button **angewählt** | `#FFB020` (Bernstein), Rahmen `#FFD580`, Glow; Icon + Nummer dunkel `#16181E` |
| Text | `#E8ECF4` / gedimmt `#8A93A6` |

## Farbseite

* **Spektrum** 456 × 150 px: Farbton 0–359° horizontal, oben Weiss → Mitte volle Sättigung → unten dunkel.
  Antippen oder Ziehen setzt die drei Regler.
* **Regler R / G / B** 0–255, Vorschaufeld mit Hex-Wert.
* Gesendet werden nur geänderte Kanäle, höchstens alle `OSC_COLOR_INTERVAL_MS` (Standard 40 ms).

## Icons

[Lucide](https://lucide.dev) (ISC-Lizenz, siehe `assets/icons/LICENSE-lucide.txt`), als SVG in
`assets/icons/`. `python3 tools/svg2lvgl.py` wandelt sie in LVGL-A8-Bilder (80 px) um; A8-Icons werden zur
Laufzeit eingefärbt, so dass ein Bild für normal und angewählt reicht.

| Nr. | Icon | Nr. | Icon |
|---|---|---|---|
| 1 | lightbulb | 7 | sparkles |
| 2 | sun | 8 | disc-3 |
| 3 | moon | 9 | heart |
| 4 | zap | 10 | star |
| 5 | flame | 11 | cloud-fog |
| 6 | snowflake | 12 | party-popper |

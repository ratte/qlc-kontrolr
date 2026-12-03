/*
 * QLC-Kontrol – zentrale Konfiguration
 * ------------------------------------
 * Hier werden WLAN, OSC-Ziel (IP/Port) und OSC-Adressen fest eingestellt.
 *
 * Tipp: Eigene Werte (v.a. WLAN-Passwort) in  include/config_local.h  eintragen.
 * Diese Datei ist in .gitignore und überschreibt jeden Wert hier, z.B.:
 *
 *     #define WIFI_SSID      "MeinWLAN"
 *     #define WIFI_PASSWORD  "geheim"
 *     #define OSC_TARGET_IP  "192.168.1.50"
 */
#pragma once

#if __has_include("config_local.h")
#include "config_local.h"
#endif

/* ---------- WLAN ---------------------------------------------------------- */
#ifndef WIFI_SSID
#define WIFI_SSID "Onderwerch"
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "changeme"
#endif
#ifndef DEVICE_HOSTNAME
#define DEVICE_HOSTNAME "qlc-kontrol"
#endif

/* ---------- OSC-Ziel (z.B. QLC+ Rechner) --------------------------------- */
/* QLC+ OSC-Plugin: Eingangsport = 7700 + (Universe - 1)                       */
#ifndef OSC_TARGET_IP
#define OSC_TARGET_IP "192.168.1.100"
#endif
#ifndef OSC_TARGET_PORT
#define OSC_TARGET_PORT 7700
#endif
#ifndef OSC_LOCAL_PORT
#define OSC_LOCAL_PORT 8000
#endif

/* ---------- OSC-Adressen -------------------------------------------------- */
/* %d wird durch die Button-Nummer 1..12 ersetzt                               */
#ifndef OSC_BUTTON_PATH_FMT
#define OSC_BUTTON_PATH_FMT "/qlc/button/%d"
#endif
#ifndef OSC_COLOR_PATH_R
#define OSC_COLOR_PATH_R "/qlc/color/red"
#endif
#ifndef OSC_COLOR_PATH_G
#define OSC_COLOR_PATH_G "/qlc/color/green"
#endif
#ifndef OSC_COLOR_PATH_B
#define OSC_COLOR_PATH_B "/qlc/color/blue"
#endif
/* Zusätzlich alle drei Werte in einer Nachricht senden (",fff").
 * Leerer String "" = deaktiviert. QLC+ legt dafür Kanäle <pfad>_0.._2 an.   */
#ifndef OSC_COLOR_PATH_RGB
#define OSC_COLOR_PATH_RGB ""
#endif

/* Werte: OSC-Float 0.0 .. 1.0 (QLC+ rechnet das in 0..255 um)               */
#ifndef OSC_VALUE_ON
#define OSC_VALUE_ON 1.0f
#endif
#ifndef OSC_VALUE_OFF
#define OSC_VALUE_OFF 0.0f
#endif

/* Minimaler Abstand zwischen zwei Farb-Updates (ms), begrenzt die Datenrate */
#ifndef OSC_COLOR_INTERVAL_MS
#define OSC_COLOR_INTERVAL_MS 40
#endif

/* ---------- Button-Verhalten ---------------------------------------------- */
#define BUTTON_MODE_TOGGLE    0 /* Antippen schaltet an/aus, sendet 1.0 bzw. 0.0       */
#define BUTTON_MODE_RADIO     1 /* Pro Screen genau ein Button aktiv (Szenenwahl)       */
#define BUTTON_MODE_MOMENTARY 2 /* Aktiv solange gedrückt, sendet 1.0 / beim Loslassen 0.0 */
#ifndef BUTTON_MODE
#define BUTTON_MODE BUTTON_MODE_TOGGLE
#endif

/* ---------- Display / Touch ----------------------------------------------- */
#ifndef BACKLIGHT_LEVEL
#define BACKLIGHT_LEVEL 255 /* 0..255 */
#endif
/* Touch-Ausrichtung, falls Berührungen gespiegelt/gedreht ankommen           */
#ifndef TOUCH_SWAP_XY
#define TOUCH_SWAP_XY 0
#endif
#ifndef TOUCH_INVERT_X
#define TOUCH_INVERT_X 0
#endif
#ifndef TOUCH_INVERT_Y
#define TOUCH_INVERT_Y 0
#endif

#pragma once
#include <stdint.h>

#include "esp_lcd_panel_ops.h"

/* Initialisiert Panel (GC9503V per 3-Wire-SPI) und RGB-Schnittstelle.
 * Rückgabe: Panel-Handle oder nullptr bei Fehler. */
esp_lcd_panel_handle_t display_init(void);

/* Hintergrundbeleuchtung 0..255 */
void display_set_backlight(uint8_t level);

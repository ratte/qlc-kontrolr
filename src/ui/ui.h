#pragma once
/*
 * QLC-Kontrol UI (LVGL 9) – hardwareunabhängig.
 * Die Firmware (bzw. der Simulator) liefert die Sendefunktion.
 */
#include <stdbool.h>
#include <stddef.h>

#define UI_SCREEN_COUNT 3
#define UI_BUTTONS_PER_SCREEN 6

typedef struct {
    /* Sendet eine OSC-Nachricht mit count Float-Werten. true = gesendet. */
    bool (*send_floats)(const char *path, const float *values, size_t count);
} ui_callbacks_t;

void ui_init(const ui_callbacks_t *cb);

/* Statuszeile oben: online + Text (z.B. IP-Adresse) */
void ui_set_status(bool online, const char *text);

/* Screen 0..2 anzeigen (0 = Buttons 1-6, 1 = Buttons 7-12, 2 = Farbe) */
void ui_show_screen(unsigned idx);

/*
 * QLC-Kontrol – Firmware für ZX3D95CE01S-TR-4848
 * Touch-GUI (LVGL 9) mit 12 Buttons + RGB/Spektrum, sendet OSC per WLAN/UDP.
 */
#include <Arduino.h>
#include <lvgl.h>

#include "config.h"
#include "esp_heap_caps.h"
#include "hal/board_pins.h"
#include "hal/display_gc9503v.h"
#include "hal/touch_ft6336.h"
#include "net/osc_udp.h"
#include "ui/ui.h"

#define DRAW_BUF_LINES 40

static esp_lcd_panel_handle_t s_panel;

static uint32_t tick_cb(void) { return millis(); }

static void flush_cb(lv_display_t *disp, const lv_area_t *a, uint8_t *px) {
    /* Kopiert in den PSRAM-Framebuffer des RGB-Panels (synchron) */
    esp_lcd_panel_draw_bitmap(s_panel, a->x1, a->y1, a->x2 + 1, a->y2 + 1, px);
    lv_display_flush_ready(disp);
}

static void touch_cb(lv_indev_t *indev, lv_indev_data_t *data) {
    (void)indev;
    int16_t x, y;
    if (touch_read(&x, &y)) {
        data->point.x = x;
        data->point.y = y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static void *alloc_draw_buf(size_t bytes) {
    void *p = heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!p) p = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
    return p;
}

void setup() {
    Serial.begin(115200);
    delay(100);
    log_i("QLC-Kontrol startet, PSRAM: %u Bytes frei", (unsigned)ESP.getFreePsram());

    s_panel = display_init();
    if (!s_panel) {
        log_e("Display-Init fehlgeschlagen - Neustart in 5 s");
        delay(5000);
        ESP.restart();
    }
    touch_init();

    lv_init();
    lv_tick_set_cb(tick_cb);

    lv_display_t *disp = lv_display_create(LCD_H_RES, LCD_V_RES);
    const size_t buf_bytes = LCD_H_RES * DRAW_BUF_LINES * sizeof(uint16_t);
    void *buf1 = alloc_draw_buf(buf_bytes);
    void *buf2 = alloc_draw_buf(buf_bytes);
    lv_display_set_buffers(disp, buf1, buf2, buf_bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, flush_cb);

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_cb);

    ui_callbacks_t cb = {osc_send_floats};
    ui_init(&cb);
    lv_timer_handler(); /* erstes Bild rendern, dann Licht an */
    display_set_backlight(BACKLIGHT_LEVEL);

    net_begin();
}

void loop() {
    if (net_poll()) ui_set_status(net_is_online(), net_status_text());
    uint32_t wait = lv_timer_handler();
    delay(wait > 5 ? 5 : (wait == 0 ? 1 : wait));
}

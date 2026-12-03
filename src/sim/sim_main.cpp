/*
 * Headless-Simulator für die QLC-Kontrol UI.
 *
 * Rendert die UI ohne Hardware, spielt einige Touch-Gesten ab, protokolliert
 * die erzeugten OSC-Nachrichten und speichert Screenshots als BMP:
 *   docs/design/screen1_buttons_1-6.bmp, screen2_buttons_7-12.bmp, screen3_farbe.bmp
 *
 *   pio run -e sim -t exec
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../osc/osc_message.h"
#include "../ui/ui.h"
#include "lvgl.h"

#define W 480
#define H 480

static uint16_t s_fb[W * H];
static uint32_t s_ms;
static int s_osc_count;

static int32_t s_touch_x, s_touch_y;
static bool s_touch_down;

static uint32_t tick_cb(void) { return s_ms; }

static void flush_cb(lv_display_t *disp, const lv_area_t *a, uint8_t *px) {
    const uint16_t *src = (const uint16_t *)px;
    int32_t w = lv_area_get_width(a);
    for (int32_t y = a->y1; y <= a->y2; ++y)
        memcpy(&s_fb[y * W + a->x1], &src[(y - a->y1) * w], (size_t)w * 2);
    lv_display_flush_ready(disp);
}

static void touch_cb(lv_indev_t *indev, lv_indev_data_t *data) {
    (void)indev;
    data->point.x = s_touch_x;
    data->point.y = s_touch_y;
    data->state = s_touch_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

static bool sim_send(const char *path, const float *v, size_t n) {
    uint8_t buf[128];
    size_t len = osc_build_floats(buf, sizeof(buf), path, v, n);
    printf("  OSC %-22s", path);
    for (size_t i = 0; i < n; ++i) printf(" %.3f", v[i]);
    printf("   (%zu Bytes)\n", len);
    ++s_osc_count;
    return len > 0;
}

static void run_ms(uint32_t ms) {
    for (uint32_t t = 0; t < ms; t += 5) {
        s_ms += 5;
        lv_timer_handler();
    }
}

static void tap(int32_t x, int32_t y) {
    printf("tap (%d,%d)\n", (int)x, (int)y);
    s_touch_x = x;
    s_touch_y = y;
    s_touch_down = true;
    run_ms(80);
    s_touch_down = false;
    run_ms(120);
}

static void drag(int32_t x0, int32_t y0, int32_t x1, int32_t y1) {
    printf("drag (%d,%d) -> (%d,%d)\n", (int)x0, (int)y0, (int)x1, (int)y1);
    s_touch_down = true;
    for (int i = 0; i <= 20; ++i) {
        s_touch_x = x0 + (x1 - x0) * i / 20;
        s_touch_y = y0 + (y1 - y0) * i / 20;
        run_ms(20);
    }
    s_touch_down = false;
    run_ms(150);
}

static void save_bmp(const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) {
        printf("!! kann %s nicht schreiben\n", path);
        return;
    }
    const uint32_t row = W * 3, size = 54 + row * H;
    uint8_t hdr[54] = {'B', 'M'};
    memcpy(hdr + 2, &size, 4);
    hdr[10] = 54;
    hdr[14] = 40;
    int32_t w = W, h = -H; /* top-down */
    memcpy(hdr + 18, &w, 4);
    memcpy(hdr + 22, &h, 4);
    hdr[26] = 1;
    hdr[28] = 24;
    fwrite(hdr, 1, 54, f);
    static uint8_t line[W * 3];
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            uint16_t p = s_fb[y * W + x];
            uint8_t r = (uint8_t)(((p >> 11) & 0x1F) * 255 / 31);
            uint8_t g = (uint8_t)(((p >> 5) & 0x3F) * 255 / 63);
            uint8_t b = (uint8_t)((p & 0x1F) * 255 / 31);
            line[x * 3 + 0] = b;
            line[x * 3 + 1] = g;
            line[x * 3 + 2] = r;
        }
        fwrite(line, 1, sizeof(line), f);
    }
    fclose(f);
    printf("-> %s\n", path);
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "docs/design";
    char path[256];

    lv_init();
    lv_tick_set_cb(tick_cb);

    lv_display_t *disp = lv_display_create(W, H);
    static uint16_t draw_buf[W * 60];
    lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, flush_cb);

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touch_cb);

    ui_callbacks_t cb = {sim_send};
    ui_init(&cb);
    ui_set_status(true, "192.168.1.42 > 192.168.1.100:7700");
    run_ms(300);

    /* Screen 1: Button 2 und 4 anwählen, Button 4 wieder abwählen, Button 5 an */
    tap(240, 40 + 12 + 83);       /* Button 2 */
    tap(84, 40 + 12 + 166 + 12 + 83); /* Button 4 */
    tap(84, 40 + 12 + 166 + 12 + 83); /* Button 4 wieder */
    tap(240, 40 + 12 + 166 + 12 + 83); /* Button 5 */
    run_ms(300);
    snprintf(path, sizeof(path), "%s/screen1_buttons_1-6.bmp", out);
    save_bmp(path);

    /* Screen 2 über Tab-Leiste */
    tap(240, 480 - 36);
    tap(396, 40 + 12 + 83);       /* Button 9 */
    run_ms(300);
    snprintf(path, sizeof(path), "%s/screen2_buttons_7-12.bmp", out);
    save_bmp(path);

    /* Screen 3: Farbe */
    tap(400, 480 - 36);
    drag(40, 52 + 40, 330, 52 + 60);  /* über das Spektrum ziehen */
    drag(60, 40 + 176 + 60 + 26, 200, 40 + 176 + 60 + 26); /* Grün-Regler */
    run_ms(300);
    snprintf(path, sizeof(path), "%s/screen3_farbe.bmp", out);
    save_bmp(path);

    printf("%d OSC-Nachrichten erzeugt\n", s_osc_count);
    return s_osc_count > 0 ? 0 : 1;
}

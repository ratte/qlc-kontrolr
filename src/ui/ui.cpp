/*
 * QLC-Kontrol UI
 *
 *  Screen 1: Buttons 1-6     Screen 2: Buttons 7-12     Screen 3: Farbe (RGB + Spektrum)
 *
 * Layout 480x480:  Statuszeile 40 px | Inhalt 368 px | Tab-Leiste 72 px
 */
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "icons/icons.h"
#include "lvgl.h"

/* ---------- Farben / Masse ------------------------------------------------ */
#define COL_BG        lv_color_hex(0x0E1015)
#define COL_PANEL     lv_color_hex(0x161A23)
#define COL_BTN       lv_color_hex(0x1C212D)
#define COL_BTN_PRESS lv_color_hex(0x272E3E)
#define COL_BORDER    lv_color_hex(0x2C3344)
#define COL_TEXT      lv_color_hex(0xE8ECF4)
#define COL_TEXT_DIM  lv_color_hex(0x8A93A6)
#define COL_ICON      lv_color_hex(0xC3CBDA)
#define COL_ACCENT    lv_color_hex(0xFFB020)
#define COL_ACCENT_HI lv_color_hex(0xFFD580)
#define COL_ON_ACCENT lv_color_hex(0x16181E)
#define COL_OK        lv_color_hex(0x3DDC84)
#define COL_ERR       lv_color_hex(0xFF5A5A)

#define SCR_W     480
#define STATUS_H  40
#define TABBAR_H  72
#define PAGE_H    (480 - STATUS_H - TABBAR_H) /* 368 */
#define PAD       12
#define BTN_W     ((SCR_W - 4 * PAD) / 3)      /* 144 */
#define BTN_H     ((PAGE_H - 3 * PAD) / 2)     /* 166 */

#define SPEC_W    (SCR_W - 2 * PAD)            /* 456 */
#define SPEC_H    150
#define ROW_Y0    (PAD + SPEC_H + 14)          /* 176 */
#define ROW_H     52
#define ROW_GAP   8
#define SWATCH_W  110

#define BTN_COUNT ((UI_SCREEN_COUNT - 1) * UI_BUTTONS_PER_SCREEN) /* 12 */

/* ---------- Zustand ------------------------------------------------------- */
typedef struct {
    lv_obj_t *obj;
    lv_obj_t *icon;
    lv_obj_t *label;
    int number; /* 1..12 */
} ui_button_t;

static ui_callbacks_t s_cb;
static lv_obj_t *s_tabview;
static lv_obj_t *s_status_label;
static lv_obj_t *s_activity_dot;
static lv_timer_t *s_activity_timer;
static ui_button_t s_buttons[BTN_COUNT];

static lv_obj_t *s_sliders[3];
static lv_obj_t *s_value_labels[3];
static lv_obj_t *s_swatch;
static lv_obj_t *s_swatch_label;
static lv_obj_t *s_spec_cursor;
static uint16_t *s_spec_buf;
static int s_last_sent[3];

static const lv_image_dsc_t *const k_button_icons[BTN_COUNT] = {
    &icon_lightbulb, &icon_sun,     &icon_moon,      &icon_zap,
    &icon_flame,     &icon_snowflake, &icon_sparkles, &icon_disc_3,
    &icon_heart,     &icon_star,    &icon_cloud_fog, &icon_party_popper,
};

static const char *const k_color_paths[3] = {OSC_COLOR_PATH_R, OSC_COLOR_PATH_G, OSC_COLOR_PATH_B};
static const char *const k_color_names[3] = {"R", "G", "B"};
static const uint32_t k_color_hex[3] = {0xFF4D4D, 0x3DDC84, 0x4D8DFF};

/* ---------- OSC-Hilfen ---------------------------------------------------- */
static void activity_flash(bool ok) {
    lv_obj_set_style_bg_color(s_activity_dot, ok ? COL_OK : COL_ERR, 0);
    lv_timer_reset(s_activity_timer);
    lv_timer_resume(s_activity_timer);
}

static void activity_timer_cb(lv_timer_t *t) {
    lv_obj_set_style_bg_color(s_activity_dot, COL_BORDER, 0);
    lv_timer_pause(t);
}

static void send_floats(const char *path, const float *v, size_t n) {
    if (!path || !path[0]) return;
    bool ok = s_cb.send_floats ? s_cb.send_floats(path, v, n) : false;
    activity_flash(ok);
}

static void send_button(int number, bool on) {
    char path[64];
    snprintf(path, sizeof(path), OSC_BUTTON_PATH_FMT, number);
    float v = on ? OSC_VALUE_ON : OSC_VALUE_OFF;
    send_floats(path, &v, 1);
}

/* ---------- Buttons ------------------------------------------------------- */
static void button_update_visual(ui_button_t *b) {
    bool on = lv_obj_has_state(b->obj, LV_STATE_CHECKED);
    lv_color_t fg = on ? COL_ON_ACCENT : COL_TEXT;
    lv_obj_set_style_image_recolor(b->icon, on ? COL_ON_ACCENT : COL_ICON, 0);
    lv_obj_set_style_text_color(b->label, fg, 0);
}

[[maybe_unused]] static void button_set(ui_button_t *b, bool on, bool send) {
    if (on) lv_obj_add_state(b->obj, LV_STATE_CHECKED);
    else lv_obj_remove_state(b->obj, LV_STATE_CHECKED);
    button_update_visual(b);
    if (send) send_button(b->number, on);
}

static void button_event_cb(lv_event_t *e) {
    ui_button_t *b = (ui_button_t *)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);

#if BUTTON_MODE == BUTTON_MODE_TOGGLE
    if (code == LV_EVENT_VALUE_CHANGED) {
        button_update_visual(b);
        send_button(b->number, lv_obj_has_state(b->obj, LV_STATE_CHECKED));
    }
#elif BUTTON_MODE == BUTTON_MODE_RADIO
    if (code == LV_EVENT_CLICKED) {
        int first = ((b->number - 1) / UI_BUTTONS_PER_SCREEN) * UI_BUTTONS_PER_SCREEN;
        for (int i = first; i < first + UI_BUTTONS_PER_SCREEN; ++i) {
            ui_button_t *o = &s_buttons[i];
            if (o != b && lv_obj_has_state(o->obj, LV_STATE_CHECKED)) button_set(o, false, true);
        }
        button_set(b, true, true); /* erneutes Antippen sendet erneut 1.0 */
    }
#elif BUTTON_MODE == BUTTON_MODE_MOMENTARY
    if (code == LV_EVENT_PRESSED) {
        button_set(b, true, true);
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        if (lv_obj_has_state(b->obj, LV_STATE_CHECKED)) button_set(b, false, true);
    }
#else
#error "Unbekannter BUTTON_MODE in config.h"
#endif
}

static void build_button(lv_obj_t *page, ui_button_t *b, int number, int col, int row) {
    b->number = number;
    lv_obj_t *btn = lv_button_create(page);
    lv_obj_remove_style_all(btn);
    b->obj = btn;
    lv_obj_set_size(btn, BTN_W, BTN_H);
    lv_obj_set_pos(btn, PAD + col * (BTN_W + PAD), PAD + row * (BTN_H + PAD));
    lv_obj_remove_flag(btn, LV_OBJ_FLAG_SCROLL_ON_FOCUS);

    lv_obj_set_style_radius(btn, 18, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(btn, COL_BTN, 0);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_set_style_border_color(btn, COL_BORDER, 0);
    lv_obj_set_style_bg_color(btn, COL_BTN_PRESS, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(btn, COL_ACCENT, LV_STATE_CHECKED);
    lv_obj_set_style_border_color(btn, COL_ACCENT_HI, LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(btn, COL_ACCENT_HI, LV_STATE_CHECKED | LV_STATE_PRESSED);
    lv_obj_set_style_shadow_width(btn, 24, LV_STATE_CHECKED);
    lv_obj_set_style_shadow_color(btn, COL_ACCENT, LV_STATE_CHECKED);
    lv_obj_set_style_shadow_opa(btn, LV_OPA_40, LV_STATE_CHECKED);

    b->icon = lv_image_create(btn);
    lv_image_set_src(b->icon, k_button_icons[number - 1]);
    lv_obj_remove_flag(b->icon, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_image_recolor_opa(b->icon, LV_OPA_COVER, 0);
    lv_obj_align(b->icon, LV_ALIGN_TOP_MID, 0, 20);

    b->label = lv_label_create(btn);
    lv_label_set_text_fmt(b->label, "%d", number);
    lv_obj_set_style_text_font(b->label, &lv_font_montserrat_40, 0);
    lv_obj_align(b->label, LV_ALIGN_BOTTOM_MID, 0, -12);

#if BUTTON_MODE == BUTTON_MODE_TOGGLE
    lv_obj_add_flag(btn, LV_OBJ_FLAG_CHECKABLE);
#endif
    lv_obj_add_event_cb(btn, button_event_cb, LV_EVENT_ALL, b);
    button_update_visual(b);
}

/* ---------- Farbe --------------------------------------------------------- */
static lv_color_t spectrum_color(int x, int y) {
    if (x < 0) x = 0;
    if (x >= SPEC_W) x = SPEC_W - 1;
    if (y < 0) y = 0;
    if (y >= SPEC_H) y = SPEC_H - 1;
    const int half = SPEC_H / 2;
    uint16_t h = (uint16_t)(x * 359 / (SPEC_W - 1));
    uint8_t s, v;
    if (y < half) { /* oben: weiss -> volle Farbe */
        s = (uint8_t)(y * 100 / half);
        v = 100;
    } else {        /* unten: volle Farbe -> dunkel */
        s = 100;
        v = (uint8_t)(100 - (y - half) * 100 / (SPEC_H - half));
    }
    return lv_color_hsv_to_rgb(h, s, v);
}

static void color_get(int rgb[3]) {
    for (int i = 0; i < 3; ++i) rgb[i] = lv_slider_get_value(s_sliders[i]);
}

static void color_update_preview(void) {
    int c[3];
    color_get(c);
    for (int i = 0; i < 3; ++i) lv_label_set_text_fmt(s_value_labels[i], "%d", c[i]);
    lv_color_t col = lv_color_make((uint8_t)c[0], (uint8_t)c[1], (uint8_t)c[2]);
    lv_obj_set_style_bg_color(s_swatch, col, 0);
    lv_label_set_text_fmt(s_swatch_label, "#%02X%02X%02X", c[0], c[1], c[2]);
    int luma = (c[0] * 299 + c[1] * 587 + c[2] * 114) / 1000;
    lv_obj_set_style_text_color(s_swatch_label, luma > 140 ? COL_ON_ACCENT : COL_TEXT, 0);
}

/* Sendet nur geänderte Kanäle, höchstens alle OSC_COLOR_INTERVAL_MS. */
static void color_send_timer_cb(lv_timer_t *t) {
    (void)t;
    int c[3];
    color_get(c);
    bool changed = false;
    for (int i = 0; i < 3; ++i) {
        if (c[i] != s_last_sent[i]) {
            float v = c[i] / 255.0f;
            send_floats(k_color_paths[i], &v, 1);
            s_last_sent[i] = c[i];
            changed = true;
        }
    }
    if (changed && OSC_COLOR_PATH_RGB[0]) {
        float v[3] = {c[0] / 255.0f, c[1] / 255.0f, c[2] / 255.0f};
        send_floats(OSC_COLOR_PATH_RGB, v, 3);
    }
}

static void slider_event_cb(lv_event_t *e) {
    (void)e;
    color_update_preview();
}

static void spectrum_event_cb(lv_event_t *e) {
    lv_obj_t *canvas = (lv_obj_t *)lv_event_get_target(e);
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    lv_area_t a;
    lv_obj_get_coords(canvas, &a);
    int x = p.x - a.x1, y = p.y - a.y1;
    if (x < 0) x = 0;
    if (x >= SPEC_W) x = SPEC_W - 1;
    if (y < 0) y = 0;
    if (y >= SPEC_H) y = SPEC_H - 1;

    lv_color_t c = spectrum_color(x, y);
    lv_slider_set_value(s_sliders[0], c.red, LV_ANIM_OFF);
    lv_slider_set_value(s_sliders[1], c.green, LV_ANIM_OFF);
    lv_slider_set_value(s_sliders[2], c.blue, LV_ANIM_OFF);
    lv_obj_set_pos(s_spec_cursor, x - 12, y - 12);
    lv_obj_remove_flag(s_spec_cursor, LV_OBJ_FLAG_HIDDEN);
    color_update_preview();
}

static void build_color_page(lv_obj_t *page) {
    /* Spektrum: Farbton horizontal, oben weiss, unten dunkel */
    lv_obj_t *frame = lv_obj_create(page);
    lv_obj_remove_style_all(frame);
    lv_obj_set_size(frame, SPEC_W, SPEC_H);
    lv_obj_set_pos(frame, PAD, PAD);
    lv_obj_set_style_radius(frame, 14, 0);
    lv_obj_set_style_clip_corner(frame, true, 0);
    lv_obj_remove_flag(frame, LV_OBJ_FLAG_SCROLLABLE);

    s_spec_buf = (uint16_t *)malloc((size_t)SPEC_W * SPEC_H * sizeof(uint16_t));
    lv_obj_t *canvas = lv_canvas_create(frame);
    if (s_spec_buf) {
        for (int y = 0; y < SPEC_H; ++y)
            for (int x = 0; x < SPEC_W; ++x)
                s_spec_buf[y * SPEC_W + x] = lv_color_to_u16(spectrum_color(x, y));
        lv_canvas_set_buffer(canvas, s_spec_buf, SPEC_W, SPEC_H, LV_COLOR_FORMAT_RGB565);
    }
    lv_obj_set_pos(canvas, 0, 0);
    lv_obj_add_flag(canvas, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(canvas, spectrum_event_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(canvas, spectrum_event_cb, LV_EVENT_PRESSING, NULL);

    s_spec_cursor = lv_obj_create(frame);
    lv_obj_remove_style_all(s_spec_cursor);
    lv_obj_set_size(s_spec_cursor, 24, 24);
    lv_obj_set_style_radius(s_spec_cursor, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(s_spec_cursor, 3, 0);
    lv_obj_set_style_border_color(s_spec_cursor, lv_color_white(), 0);
    lv_obj_set_style_outline_width(s_spec_cursor, 1, 0);
    lv_obj_set_style_outline_color(s_spec_cursor, lv_color_black(), 0);
    lv_obj_remove_flag(s_spec_cursor, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(s_spec_cursor, LV_OBJ_FLAG_HIDDEN);

    /* RGB-Regler */
    const int slider_x = PAD + 36;
    const int slider_w = SCR_W - 2 * PAD - SWATCH_W - PAD - 36 - 64;
    for (int i = 0; i < 3; ++i) {
        int y = ROW_Y0 + i * (ROW_H + ROW_GAP);
        lv_color_t col = lv_color_hex(k_color_hex[i]);

        lv_obj_t *name = lv_label_create(page);
        lv_label_set_text(name, k_color_names[i]);
        lv_obj_set_style_text_font(name, &lv_font_montserrat_28, 0);
        lv_obj_set_style_text_color(name, col, 0);
        lv_obj_set_pos(name, PAD + 2, y + (ROW_H - 28) / 2 - 2);

        lv_obj_t *s = lv_slider_create(page);
        s_sliders[i] = s;
        lv_slider_set_range(s, 0, 255);
        lv_obj_set_size(s, slider_w, 16);
        lv_obj_set_pos(s, slider_x, y + (ROW_H - 16) / 2);
        lv_obj_set_ext_click_area(s, 18);
        lv_obj_set_style_bg_color(s, COL_BORDER, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(s, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_bg_color(s, col, LV_PART_INDICATOR);
        lv_obj_set_style_bg_color(s, lv_color_white(), LV_PART_KNOB);
        lv_obj_set_style_pad_all(s, 7, LV_PART_KNOB);
        lv_obj_set_style_shadow_width(s, 0, LV_PART_KNOB);
        lv_obj_add_event_cb(s, slider_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

        lv_obj_t *val = lv_label_create(page);
        s_value_labels[i] = val;
        lv_obj_set_width(val, 56);
        lv_obj_set_style_text_align(val, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_style_text_color(val, COL_TEXT, 0);
        lv_obj_set_pos(val, slider_x + slider_w + 8, y + (ROW_H - 22) / 2);
    }

    /* Vorschau */
    s_swatch = lv_obj_create(page);
    lv_obj_remove_style_all(s_swatch);
    lv_obj_set_size(s_swatch, SWATCH_W, 3 * ROW_H + 2 * ROW_GAP);
    lv_obj_set_pos(s_swatch, SCR_W - PAD - SWATCH_W, ROW_Y0);
    lv_obj_set_style_radius(s_swatch, 14, 0);
    lv_obj_set_style_bg_opa(s_swatch, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(s_swatch, 2, 0);
    lv_obj_set_style_border_color(s_swatch, COL_BORDER, 0);
    lv_obj_remove_flag(s_swatch, LV_OBJ_FLAG_CLICKABLE);
    s_swatch_label = lv_label_create(s_swatch);
    lv_obj_set_style_text_font(s_swatch_label, &lv_font_montserrat_16, 0);
    lv_obj_align(s_swatch_label, LV_ALIGN_BOTTOM_MID, 0, -10);

    color_update_preview();
    color_get(s_last_sent); /* beim Start nichts senden */
    lv_timer_create(color_send_timer_cb, OSC_COLOR_INTERVAL_MS, NULL);
}

/* ---------- Grundgerüst --------------------------------------------------- */
static lv_obj_t *make_page(lv_obj_t *page) {
    lv_obj_set_style_pad_all(page, 0, 0);
    lv_obj_set_style_bg_color(page, COL_BG, 0);
    lv_obj_set_style_bg_opa(page, LV_OPA_COVER, 0);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);
    return page;
}

static void build_status_bar(lv_obj_t *scr) {
    lv_obj_t *bar = lv_obj_create(scr);
    lv_obj_remove_style_all(bar);
    lv_obj_set_size(bar, SCR_W, STATUS_H);
    lv_obj_set_pos(bar, 0, 0);
    lv_obj_set_style_bg_color(bar, COL_PANEL, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(bar);
    lv_label_set_text(title, "QLC-Kontrol");
    lv_obj_set_style_text_color(title, COL_ACCENT, 0);
    lv_obj_align(title, LV_ALIGN_LEFT_MID, PAD, 0);

    s_activity_dot = lv_obj_create(bar);
    lv_obj_remove_style_all(s_activity_dot);
    lv_obj_set_size(s_activity_dot, 12, 12);
    lv_obj_set_style_radius(s_activity_dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(s_activity_dot, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s_activity_dot, COL_BORDER, 0);
    lv_obj_align(s_activity_dot, LV_ALIGN_RIGHT_MID, -PAD, 0);
    s_activity_timer = lv_timer_create(activity_timer_cb, 150, NULL);
    lv_timer_pause(s_activity_timer);

    s_status_label = lv_label_create(bar);
    lv_obj_set_style_text_font(s_status_label, &lv_font_montserrat_16, 0);
    lv_obj_align(s_status_label, LV_ALIGN_RIGHT_MID, -PAD - 12 - 10, 0);
}

static void style_tab_bar(lv_obj_t *tv) {
    lv_obj_t *bar = lv_tabview_get_tab_bar(tv);
    lv_obj_set_style_bg_color(bar, COL_PANEL, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    uint32_t n = lv_obj_get_child_count(bar);
    for (uint32_t i = 0; i < n; ++i) {
        lv_obj_t *b = lv_obj_get_child(bar, (int32_t)i);
        lv_obj_set_style_text_font(b, &lv_font_montserrat_20, 0);
        lv_obj_set_style_text_color(b, COL_TEXT_DIM, 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_TRANSP, 0);
        lv_obj_set_style_text_color(b, COL_ACCENT, LV_STATE_CHECKED);
        lv_obj_set_style_bg_color(b, COL_BTN, LV_STATE_CHECKED);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_STATE_CHECKED);
        /* Rahmen immer gleich breit, nur sichtbar wenn aktiv -> Text springt nicht */
        lv_obj_set_style_border_side(b, LV_BORDER_SIDE_TOP, 0);
        lv_obj_set_style_border_width(b, 4, 0);
        lv_obj_set_style_border_opa(b, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_side(b, LV_BORDER_SIDE_TOP, LV_STATE_CHECKED);
        lv_obj_set_style_border_width(b, 4, LV_STATE_CHECKED);
        lv_obj_set_style_border_color(b, COL_ACCENT, LV_STATE_CHECKED);
        lv_obj_set_style_border_opa(b, LV_OPA_COVER, LV_STATE_CHECKED);
    }
}

void ui_init(const ui_callbacks_t *cb) {
    if (cb) s_cb = *cb;

    lv_display_t *disp = lv_display_get_default();
    lv_theme_t *th = lv_theme_default_init(disp, COL_ACCENT, lv_color_hex(0x4D8DFF), true,
                                           &lv_font_montserrat_20);
    lv_display_set_theme(disp, th);

    lv_obj_t *scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, COL_BG, 0);
    lv_obj_set_style_text_color(scr, COL_TEXT, 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    build_status_bar(scr);

    s_tabview = lv_tabview_create(scr);
    lv_obj_set_size(s_tabview, SCR_W, 480 - STATUS_H);
    lv_obj_set_pos(s_tabview, 0, STATUS_H);
    lv_obj_set_style_bg_color(s_tabview, COL_BG, 0);
    lv_tabview_set_tab_bar_position(s_tabview, LV_DIR_BOTTOM);
    lv_tabview_set_tab_bar_size(s_tabview, TABBAR_H);

    lv_obj_t *p1 = make_page(lv_tabview_add_tab(s_tabview, "1 - 6"));
    lv_obj_t *p2 = make_page(lv_tabview_add_tab(s_tabview, "7 - 12"));
    lv_obj_t *p3 = make_page(lv_tabview_add_tab(s_tabview, LV_SYMBOL_TINT "  Farbe"));
    /* Kein Wischen zwischen Tabs: sonst kollidiert es mit Reglern/Spektrum */
    lv_obj_remove_flag(lv_tabview_get_content(s_tabview), LV_OBJ_FLAG_SCROLLABLE);
    style_tab_bar(s_tabview);

    for (int i = 0; i < BTN_COUNT; ++i) {
        lv_obj_t *page = (i < UI_BUTTONS_PER_SCREEN) ? p1 : p2;
        int local = i % UI_BUTTONS_PER_SCREEN;
        build_button(page, &s_buttons[i], i + 1, local % 3, local / 3);
    }
    build_color_page(p3);

    ui_set_status(false, "verbinde ...");
}

void ui_set_status(bool online, const char *text) {
    if (!s_status_label) return;
    lv_label_set_text_fmt(s_status_label, LV_SYMBOL_WIFI "  %s", text ? text : "");
    lv_obj_set_style_text_color(s_status_label, online ? COL_TEXT_DIM : COL_ERR, 0);
}

void ui_show_screen(unsigned idx) {
    if (s_tabview && idx < UI_SCREEN_COUNT) lv_tabview_set_active(s_tabview, idx, LV_ANIM_OFF);
}

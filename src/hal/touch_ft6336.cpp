/*
 * FT6336U kapazitiver Touch-Controller (I2C 0x38), Polling-Betrieb.
 * Reset erfolgt hardwareseitig per RC-Glied.
 */
#include "touch_ft6336.h"

#include <Arduino.h>
#include <Wire.h>

#include "board_pins.h"
#include "config.h"

#define FT_REG_TD_STATUS 0x02 /* Anzahl Berührungen (Bits 3..0), danach P1_XH.. */

static bool s_ok;

bool touch_init(void) {
    Wire.begin(TOUCH_PIN_SDA, TOUCH_PIN_SCL, 400000);
    pinMode(TOUCH_PIN_INT, INPUT_PULLUP);
    delay(50);
    Wire.beginTransmission(TOUCH_I2C_ADDR);
    s_ok = (Wire.endTransmission() == 0);
    if (!s_ok) log_e("FT6336U nicht gefunden (I2C 0x%02X)", TOUCH_I2C_ADDR);
    return s_ok;
}

bool touch_read(int16_t *x, int16_t *y) {
    if (!s_ok) return false;

    Wire.beginTransmission(TOUCH_I2C_ADDR);
    Wire.write(FT_REG_TD_STATUS);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((uint8_t)TOUCH_I2C_ADDR, (uint8_t)5) != 5) return false;

    uint8_t b[5];
    for (int i = 0; i < 5; ++i) b[i] = (uint8_t)Wire.read();

    uint8_t points = b[0] & 0x0F;
    if (points == 0 || points > 2) return false;

    int16_t tx = (int16_t)(((b[1] & 0x0F) << 8) | b[2]);
    int16_t ty = (int16_t)(((b[3] & 0x0F) << 8) | b[4]);

#if TOUCH_SWAP_XY
    int16_t t = tx;
    tx = ty;
    ty = t;
#endif
#if TOUCH_INVERT_X
    tx = (int16_t)(LCD_H_RES - 1 - tx);
#endif
#if TOUCH_INVERT_Y
    ty = (int16_t)(LCD_V_RES - 1 - ty);
#endif
    if (tx < 0) tx = 0;
    if (ty < 0) ty = 0;
    if (tx >= LCD_H_RES) tx = LCD_H_RES - 1;
    if (ty >= LCD_V_RES) ty = LCD_V_RES - 1;

    *x = tx;
    *y = ty;
    return true;
}

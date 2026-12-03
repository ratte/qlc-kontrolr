#pragma once
/*
 * Pinbelegung ZX3D95CE01S-TR-4848 (WT32S3-86S)
 * Quelle: Panlee/Wireless-Tag Datenblatt Tab.2/Tab.3 und ESPHome mipi_rgb Modell
 * "ZX3D95CE01S-TR-4848".
 */

/* LCD: GC9503V, 480x480, RGB565 parallel + 3-Wire-SPI (9 Bit) für die Init */
#define LCD_H_RES 480
#define LCD_V_RES 480

#define LCD_PIN_PCLK  39
#define LCD_PIN_DE    40
#define LCD_PIN_VSYNC 41 /* zugleich Panel-Reset (RGB_VS) */
#define LCD_PIN_HSYNC 42
#define LCD_PIN_BL    5  /* Hintergrundbeleuchtung, high = an */

/* Init-SPI teilt sich GPIO45/48 mit RGB-Daten B0/B1 – nur vor dem RGB-Start nutzen */
#define LCD_PIN_SPI_CS   38
#define LCD_PIN_SPI_SCK  45
#define LCD_PIN_SPI_MOSI 48

/* RGB-Daten D0..D15 = B0..B4, G0..G5, R0..R4 */
#define LCD_DATA_PINS {45, 48, 47, 0, 21, 14, 13, 12, 11, 16, 17, 18, 8, 3, 46, 10}

/* Timing (ESPHome GC9503V Modell) */
#define LCD_PCLK_HZ        (15 * 1000 * 1000)
#define LCD_HSYNC_PULSE    10
#define LCD_HSYNC_BACK     50
#define LCD_HSYNC_FRONT    8
#define LCD_VSYNC_PULSE    10
#define LCD_VSYNC_BACK     20
#define LCD_VSYNC_FRONT    8
#define LCD_PCLK_ACTIVE_NEG 1

/* Touch FT6336U (I2C, mit SHT20 auf demselben Bus) */
#define TOUCH_PIN_SDA 15
#define TOUCH_PIN_SCL 6
#define TOUCH_PIN_INT 4
#define TOUCH_I2C_ADDR 0x38

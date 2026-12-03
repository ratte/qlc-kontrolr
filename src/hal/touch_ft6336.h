#pragma once
#include <stdint.h>

bool touch_init(void);

/* true, wenn berührt; x/y in Display-Koordinaten (Ausrichtung gemäss config.h) */
bool touch_read(int16_t *x, int16_t *y);

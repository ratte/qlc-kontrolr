#pragma once
/*
 * Minimaler OSC 1.0 Encoder (nur Float-Argumente) – plattformunabhängig.
 */
#include <stddef.h>
#include <stdint.h>

/* Baut eine OSC-Nachricht "<address> ,f[f..]" in buf.
 * Rückgabe: Länge in Bytes, 0 bei zu kleinem Puffer oder ungültiger Adresse. */
size_t osc_build_floats(uint8_t *buf, size_t cap, const char *address,
                        const float *values, size_t count);

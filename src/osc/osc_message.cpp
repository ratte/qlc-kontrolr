#include "osc_message.h"

#include <string.h>

static size_t pad4(size_t n) { return (n + 3u) & ~size_t(3); }

/* Schreibt einen OSC-String (nullterminiert, auf 4 Byte aufgefüllt). */
static size_t put_string(uint8_t *buf, size_t pos, size_t cap, const char *s) {
    size_t len = strlen(s);
    size_t total = pad4(len + 1);
    if (pos + total > cap) return 0;
    memcpy(buf + pos, s, len);
    memset(buf + pos + len, 0, total - len);
    return total;
}

size_t osc_build_floats(uint8_t *buf, size_t cap, const char *address,
                        const float *values, size_t count) {
    if (!buf || !address || address[0] != '/' || count > 16) return 0;

    size_t pos = 0;
    size_t n = put_string(buf, pos, cap, address);
    if (!n) return 0;
    pos += n;

    char tags[18];
    tags[0] = ',';
    for (size_t i = 0; i < count; ++i) tags[1 + i] = 'f';
    tags[1 + count] = '\0';
    n = put_string(buf, pos, cap, tags);
    if (!n) return 0;
    pos += n;

    if (pos + 4 * count > cap) return 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t bits;
        memcpy(&bits, &values[i], sizeof(bits));
        buf[pos++] = uint8_t(bits >> 24); /* OSC = Big-Endian */
        buf[pos++] = uint8_t(bits >> 16);
        buf[pos++] = uint8_t(bits >> 8);
        buf[pos++] = uint8_t(bits);
    }
    return pos;
}

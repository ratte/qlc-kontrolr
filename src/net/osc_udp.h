#pragma once
#include <stddef.h>

/* WLAN starten und UDP-Socket öffnen (nicht blockierend) */
void net_begin(void);

/* Regelmässig aufrufen; liefert true, wenn sich der Verbindungsstatus geändert hat */
bool net_poll(void);

bool net_is_online(void);

/* Statustext für die UI, z.B. "192.168.1.42 > 192.168.1.100:7700" */
const char *net_status_text(void);

/* OSC-Nachricht mit Float-Argumenten an OSC_TARGET_IP:OSC_TARGET_PORT senden */
bool osc_send_floats(const char *path, const float *values, size_t count);

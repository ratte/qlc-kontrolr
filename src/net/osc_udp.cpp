#include "osc_udp.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <stdio.h>

#include "../osc/osc_message.h"
#include "config.h"

static WiFiUDP s_udp;
static IPAddress s_target;
static bool s_online;
static bool s_udp_open;
static char s_status[64] = "verbinde ...";

void net_begin(void) {
    if (!s_target.fromString(OSC_TARGET_IP)) log_e("Ungültige OSC_TARGET_IP: %s", OSC_TARGET_IP);
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(DEVICE_HOSTNAME);
    WiFi.setSleep(false); /* geringere Latenz */
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    log_i("WLAN: verbinde mit \"%s\"", WIFI_SSID);
}

bool net_poll(void) {
    bool online = WiFi.status() == WL_CONNECTED;
    if (online == s_online) return false;
    s_online = online;
    if (online) {
        if (!s_udp_open) s_udp_open = s_udp.begin(OSC_LOCAL_PORT);
        snprintf(s_status, sizeof(s_status), "%s > %s:%d", WiFi.localIP().toString().c_str(),
                 OSC_TARGET_IP, OSC_TARGET_PORT);
        log_i("WLAN verbunden: %s", s_status);
    } else {
        snprintf(s_status, sizeof(s_status), "offline (%s)", WIFI_SSID);
        log_w("WLAN getrennt");
    }
    return true;
}

bool net_is_online(void) { return s_online; }

const char *net_status_text(void) { return s_status; }

bool osc_send_floats(const char *path, const float *values, size_t count) {
    if (!s_online || !s_udp_open) return false;
    uint8_t buf[256];
    size_t len = osc_build_floats(buf, sizeof(buf), path, values, count);
    if (!len) return false;
    if (!s_udp.beginPacket(s_target, OSC_TARGET_PORT)) return false;
    s_udp.write(buf, len);
    return s_udp.endPacket() == 1;
}

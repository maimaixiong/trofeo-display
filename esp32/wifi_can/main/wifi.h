#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

typedef struct {
    char mode[4];
    char ssid[33];
    char ip[16];
    bool connected;
} wifi_info_t;

/* Start WiFi in the mode selected by Kconfig (AP by default), unless the
 * serial CLI saved an override in NVS (namespace "wifi"); see wifi_save_*. */
esp_err_t wifi_start(void);

void wifi_get_info(wifi_info_t *out);

/* True when an NVS WiFi override was active at boot. */
bool wifi_override_active(void);

/* Save runtime WiFi overrides to NVS (applied on the next restart). These
 * are additive: with nothing saved the sdkconfig values are used unchanged. */
esp_err_t wifi_save_sta(const char *ssid, const char *password);
esp_err_t wifi_save_ap(const char *ssid, const char *password);

/* Like wifi_save_ap but also persists the AP channel (1..13). */
esp_err_t wifi_save_ap_chan(const char *ssid, const char *password,
                            uint8_t channel);

/* Erase the NVS wifi namespace so the sdkconfig defaults apply again. */
esp_err_t wifi_cfg_clear(void);

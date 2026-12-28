#pragma once

#include <stdbool.h>

#include "esp_err.h"

typedef struct {
    char mode[4];
    char ssid[33];
    char ip[16];
    bool connected;
} wifi_info_t;

/* Start WiFi in the mode selected by Kconfig (AP by default). */
esp_err_t wifi_start(void);

void wifi_get_info(wifi_info_t *out);

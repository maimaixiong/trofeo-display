#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

/* Runtime settings persisted in the NVS namespace "cfg" (MQTT + CAN baud).
 * Every value is an ADDITIVE override: with an empty/missing/unreadable NVS
 * the sdkconfig CONFIG_WIFI_CAN_MQTT_* values (or the 500 kbit/s CAN default)
 * apply unchanged, so boot behaviour is identical to a pure sdkconfig build.
 * NVS is never erased on boot, so settings survive 'idf.py flash' upgrades. */

typedef struct {
    bool enabled;      /* runtime on/off switch; default true */
    char broker[128];
    uint16_t port;
    char username[64];
    char password[64]; /* write-only: never reported over HTTP */
    char base_topic[64];
    char device_id[64];
} app_mqtt_cfg_t;

/* Resolve the effective MQTT config: per-field, an NVS "cfg" value wins when
 * present and valid; otherwise the sdkconfig default is used. NVS read errors
 * are logged and never fatal. */
esp_err_t app_cfg_mqtt_load(app_mqtt_cfg_t *out);

/* Persist the full MQTT config (including the password) to NVS "cfg". */
esp_err_t app_cfg_mqtt_save(const app_mqtt_cfg_t *cfg);

/* True when kbps is one of the supported CAN baud rates. */
bool app_cfg_can_baud_allowed(uint32_t kbps);

/* Effective CAN baud in kbit/s: NVS "can_baud" when present and allowed,
 * otherwise the 500 kbit/s default. Never fails. */
uint32_t app_cfg_can_baud_kbps(void);

/* Persist the CAN baud (kbps) to NVS "can_baud". Rejects disallowed values. */
esp_err_t app_cfg_can_baud_save(uint32_t kbps);
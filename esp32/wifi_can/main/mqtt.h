#pragma once

#include <stdbool.h>

#include "esp_err.h"

/* MQTT remote-access bridge. All topics live under the prefix
 * <CONFIG_WIFI_CAN_MQTT_BASE_TOPIC>/<device_id>:
 *   <prefix>/online   retained "online"/"offline" (also the last will)
 *   <prefix>/status   retained OBD/CAN/WiFi status JSON, periodic
 *   <prefix>/can/rx   one can-utils text line per received CAN frame
 *   <prefix>/can/tx   subscribe; publish "7DF#02010C..." to inject a frame
 *
 * No-op (returns ESP_OK) when CONFIG_WIFI_CAN_MQTT_ENABLED is not set. */

/* Create and start the MQTT client plus the publish task. ESP-MQTT retries
 * the connection automatically until the broker is reachable. */
esp_err_t mqtt_start(void);

/* True while the MQTT client reports a connected broker session. */
bool mqtt_is_connected(void);
#pragma once

#include <stdbool.h>

#include "esp_err.h"

/* MQTT remote-access bridge. All topics live under the prefix
 * <CONFIG_WIFI_CAN_MQTT_BASE_TOPIC>/<device_id>:
 *   <prefix>/online   retained "online"/"offline" (also the last will);
 *                     re-announced with every status publish
 *   <prefix>/status   retained OBD/CAN/WiFi status JSON, periodic; carries
 *                     "online":true and "uptime_s" as a liveness signal
 *   <prefix>/can/rx   one can-utils text line per received CAN frame
 *   <prefix>/can/tx   subscribe; publish "7DF#02010C..." to inject a frame
 *
 * On-demand OBD/UDS diagnostics (subscribe to the req topic; the JSON
 * response — {"ok":true,...} or {"ok":false,"error":"..."} — is published
 * to the resp topic with qos 1):
 *   <prefix>/obd/req           {"service":"01","pid":"0C"}  -> <prefix>/obd/resp
 *   <prefix>/dtc/req           read stored DTCs (no payload needed)
 *                                                                -> <prefix>/dtc/resp
 *   <prefix>/dtc/clear         clear stored DTCs (no payload)   -> <prefix>/dtc/clear/resp
 *   <prefix>/vin/req           read the VIN, OBD service 09 (no payload)
 *                                                                -> <prefix>/vin/resp
 *   <prefix>/uds/did/req       {"did":"F190"} (UDS 0x22)    -> <prefix>/uds/did/resp
 *   <prefix>/uds/security/req  {"level":3} (UDS 0x27)       -> <prefix>/uds/security/resp
 *   <prefix>/obd/poll/req      {"enable":false} or {"interval_ms":0} to stop the
 *                              proactive OBD poller, {"enable":true} /
 *                              {"interval_ms":N} to resume  -> <prefix>/obd/poll/resp
 *                              {"ok":true,"enabled":bool,"interval_ms":N}
 *
 * No-op (returns ESP_OK) when CONFIG_WIFI_CAN_MQTT_ENABLED is not set. */

/* Create and start the MQTT client plus the publish task. ESP-MQTT retries
 * the connection automatically until the broker is reachable. */
esp_err_t mqtt_start(void);

/* True while the MQTT client reports a connected broker session. */
bool mqtt_is_connected(void);

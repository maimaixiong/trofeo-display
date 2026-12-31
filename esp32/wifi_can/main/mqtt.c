#include "mqtt.h"

#include "can_bus.h"
#include "wifi.h"

#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mqtt_client.h"
#include "sdkconfig.h"

#if CONFIG_WIFI_CAN_MQTT_ENABLED

static const char *TAG = "mqtt";

#define MQTT_TOPIC_CAP 192 /* prefix + "/can/rx" must fit comfortably */

static esp_mqtt_client_handle_t s_client;
static volatile bool s_connected;

/* Topic prefix "<base_topic>/<device_id>"; built once in mqtt_start(). The
 * esp-mqtt client keeps pointers into the config, so every string the client
 * may reference lives in static storage. */
static char s_prefix[MQTT_TOPIC_CAP];
static char s_uri[160];
static char s_lwt_topic[MQTT_TOPIC_CAP + 8];
static char s_client_id[64];

/* Station hostname, used as the device-id / client-id fallback. Only defined
 * in STA mode, so guard the reference to keep AP-mode builds working. */
static const char *mqtt_hostname(void) {
#ifdef CONFIG_WIFI_CAN_HOSTNAME
    return CONFIG_WIFI_CAN_HOSTNAME;
#else
    return "";
#endif
}

static void mqtt_build_prefix(void) {
    const char *device = CONFIG_WIFI_CAN_MQTT_DEVICE_ID;
    if (device == NULL || device[0] == '\0') {
        device = mqtt_hostname();
    }
    if (device == NULL || device[0] == '\0') {
        device = "myobd";
    }
    snprintf(s_prefix, sizeof(s_prefix), "%s/%s",
             CONFIG_WIFI_CAN_MQTT_BASE_TOPIC, device);
}

/* Remote CAN frame injection: payload is one can-utils line, e.g.
 * "7DF#02010C0000000000" or "18DAF110#02FF00". */
static void mqtt_handle_can_tx(esp_mqtt_event_handle_t event) {
    if (event->topic == NULL || event->data == NULL) {
        return;
    }
    char tx_topic[MQTT_TOPIC_CAP + 8];
    snprintf(tx_topic, sizeof(tx_topic), "%s/can/tx", s_prefix);

    size_t topic_len = (size_t)event->topic_len;
    if (topic_len != strlen(tx_topic) ||
        memcmp(event->topic, tx_topic, topic_len) != 0) {
        return; /* some other subscription; ignore */
    }

    if (event->total_data_len != event->data_len) {
        ESP_LOGW(TAG, "ignoring split can/tx payload (%d of %d bytes)",
                 event->data_len, event->total_data_len);
        return;
    }
    size_t len = (size_t)event->data_len;
    if (len == 0u || len >= 64u) {
        ESP_LOGW(TAG, "ignoring empty or oversized can/tx payload (%d bytes)",
                 (int)len);
        return;
    }

    char line[64];
    memcpy(line, event->data, len);
    line[len] = '\0';

    can_frame_t frame;
    char err[64] = {0};
    if (!can_frame_parse(line, &frame, err, sizeof(err))) {
        ESP_LOGW(TAG, "bad can/tx frame '%s': %s", line, err);
        return;
    }
    if (can_bus_send(&frame)) {
        char formatted[40];
        can_frame_format(&frame, formatted, sizeof(formatted));
        ESP_LOGI(TAG, "remote CAN send queued: %s", formatted);
    } else {
        ESP_LOGW(TAG, "remote CAN send dropped: TX queue full");
    }
}

static void mqtt_event_handler(void *handler_arg, esp_event_base_t base,
                               int32_t event_id, void *event_data) {
    (void)handler_arg;
    (void)base;
    esp_mqtt_event_handle_t event = event_data;
    if (event == NULL) {
        return;
    }

    switch (event->event_id) {
        case MQTT_EVENT_CONNECTED: {
            s_connected = true;
            ESP_LOGI(TAG, "broker connected; announcing online");
            char topic[MQTT_TOPIC_CAP + 8];
            snprintf(topic, sizeof(topic), "%s/online", s_prefix);
            esp_mqtt_client_publish(s_client, topic, "online", 6, 1, 1);
            snprintf(topic, sizeof(topic), "%s/can/tx", s_prefix);
            esp_mqtt_client_subscribe(s_client, topic, 1);
            break;
        }
        case MQTT_EVENT_DISCONNECTED:
            s_connected = false;
            ESP_LOGW(TAG, "broker disconnected; ESP-MQTT will auto-reconnect");
            break;
        case MQTT_EVENT_DATA:
            mqtt_handle_can_tx(event);
            break;
        case MQTT_EVENT_ERROR:
            ESP_LOGW(TAG, "MQTT client error event");
            break;
        default:
            break;
    }
}

/* Retained OBD/CAN/WiFi snapshot on <prefix>/status. */
static void mqtt_publish_status(void) {
    if (s_client == NULL || !s_connected) {
        return;
    }
    can_obd_values_t obd;
    can_bus_status_t can;
    wifi_info_t wifi;
    can_bus_get_obd(&obd);
    can_bus_get_status(&can);
    wifi_get_info(&wifi);

    char buf[640];
    int n = snprintf(buf, sizeof(buf),
                     "{\"rpm\":%.0f,\"speed\":%.0f,\"coolant\":%.0f,"
                     "\"voltage\":%.1f,"
                     "\"valid\":{\"rpm\":%s,\"speed\":%s,\"coolant\":%s,"
                     "\"voltage\":%s},"
                     "\"can\":{\"state\":\"%s\",\"rx\":%lu,\"tx\":%lu,"
                     "\"obd_seen\":%s},"
                     "\"wifi\":{\"ip\":\"%s\",\"connected\":%s},"
                     "\"ts\":%llu}",
                     (double)obd.rpm, (double)obd.speed_kmh,
                     (double)obd.coolant_c, (double)obd.voltage_v,
                     obd.rpm_valid ? "true" : "false",
                     obd.speed_valid ? "true" : "false",
                     obd.coolant_valid ? "true" : "false",
                     obd.voltage_valid ? "true" : "false",
                     can.state,
                     (unsigned long)can.rx_frames,
                     (unsigned long)can.tx_frames,
                     can.obd_seen ? "true" : "false",
                     wifi.ip, wifi.connected ? "true" : "false",
                     (unsigned long long)(esp_timer_get_time() / 1000));
    if (n < 0 || (size_t)n >= sizeof(buf)) {
        ESP_LOGW(TAG, "status JSON too large; skipping");
        return;
    }
    char topic[MQTT_TOPIC_CAP + 8];
    snprintf(topic, sizeof(topic), "%s/status", s_prefix);
    esp_mqtt_client_publish(s_client, topic, buf, n, 1, 1);
}

/* Periodically publish status and stream received CAN frames, mirroring the
 * raw-CAN TCP server's seq-based streaming pattern. */
static void mqtt_publish_task(void *arg) {
    (void)arg;
    uint32_t last_seq = 0;
    bool resync = true;
    uint32_t since_status = 0;
    const uint32_t interval_ms = CONFIG_WIFI_CAN_MQTT_STATUS_INTERVAL_MS;

    for (;;) {
        if (s_connected && s_client != NULL) {
            if (resync) { /* (re)connected: skip the backlog, stream forward */
                last_seq = can_bus_latest_seq();
                resync = false;
            }

            can_frame_t frames[16];
            size_t count = can_bus_get_frames(last_seq, frames, 16);
            if (count > 0) {
                char topic[MQTT_TOPIC_CAP + 8];
                snprintf(topic, sizeof(topic), "%s/can/rx", s_prefix);
                for (size_t i = 0; i < count; ++i) {
                    char line[40];
                    can_frame_format(&frames[i], line, sizeof(line));
                    esp_mqtt_client_publish(s_client, topic, line,
                                            (int)strlen(line), 0, 0);
                    last_seq = frames[i].seq;
                }
            }

            since_status += 100u; /* this task wakes every 100 ms */
            if (since_status >= interval_ms) {
                since_status = 0;
                mqtt_publish_status();
            }
        } else {
            resync = true;
            since_status = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

esp_err_t mqtt_start(void) {
    if (s_client != NULL) {
        return ESP_OK;
    }
    const char *broker = CONFIG_WIFI_CAN_MQTT_BROKER;
    if (broker == NULL || broker[0] == '\0') {
        ESP_LOGW(TAG, "MQTT enabled but broker address is empty; skipping");
        return ESP_OK;
    }

    mqtt_build_prefix();

    const char *client_id = CONFIG_WIFI_CAN_MQTT_CLIENT_ID;
    if (client_id == NULL || client_id[0] == '\0') {
        client_id = mqtt_hostname();
    }
    if (client_id == NULL || client_id[0] == '\0') {
        client_id = "myobd";
    }
    snprintf(s_client_id, sizeof(s_client_id), "%s", client_id);

    const char *username = CONFIG_WIFI_CAN_MQTT_USERNAME;
    const char *password = CONFIG_WIFI_CAN_MQTT_PASSWORD;

    snprintf(s_uri, sizeof(s_uri), "mqtt://%s:%d",
             broker, CONFIG_WIFI_CAN_MQTT_PORT);
    snprintf(s_lwt_topic, sizeof(s_lwt_topic), "%s/online", s_prefix);

    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = s_uri,
        .credentials.client_id = s_client_id,
        .credentials.username = (username != NULL && username[0] != '\0')
                                    ? username
                                    : NULL,
        .credentials.authentication.password =
            (password != NULL && password[0] != '\0') ? password : NULL,
        .session.last_will.topic = s_lwt_topic,
        .session.last_will.msg = "offline",
        .session.last_will.qos = 1,
        .session.last_will.retain = 1,
        .network.timeout_ms = 10000,
        .network.reconnect_timeout_ms = 5000,
        .task.priority = 5,
        .task.stack_size = 6144,
        .buffer.size = 2048,
    };

    s_client = esp_mqtt_client_init(&cfg);
    if (s_client == NULL) {
        ESP_LOGE(TAG, "esp_mqtt_client_init failed for %s", s_uri);
        return ESP_FAIL;
    }

    esp_err_t err = esp_mqtt_client_register_event(
        s_client, MQTT_EVENT_ANY, mqtt_event_handler, NULL);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "event registration failed: %s", esp_err_to_name(err));
        esp_mqtt_client_destroy(s_client);
        s_client = NULL;
        return err;
    }

    err = esp_mqtt_client_start(s_client);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "client start failed: %s", esp_err_to_name(err));
        esp_mqtt_client_destroy(s_client);
        s_client = NULL;
        return err;
    }

    ESP_LOGI(TAG, "MQTT bridge started: broker=%s prefix=%s", s_uri, s_prefix);
    xTaskCreate(mqtt_publish_task, "mqtt_pub", 6144, NULL, 4, NULL);
    return ESP_OK;
}

bool mqtt_is_connected(void) {
    return s_connected;
}

#else /* CONFIG_WIFI_CAN_MQTT_ENABLED not set */

esp_err_t mqtt_start(void) {
    return ESP_OK; /* feature disabled: no-op */
}

bool mqtt_is_connected(void) {
    return false;
}

#endif /* CONFIG_WIFI_CAN_MQTT_ENABLED */
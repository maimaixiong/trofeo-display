#include "app_cfg.h"

#include <stdio.h>
#include <string.h>

#include "esp_log.h"
#include "nvs.h"
#include "sdkconfig.h"

static const char *TAG = "app_cfg";

/* Runtime settings namespace, separate from the WiFi "wifi" namespace used by
 * wifi_save_* (which this module deliberately does not touch). */
#define NVS_NS "cfg"
#define NVS_KEY_MQTT_EN     "mqtt_en"     /* u8: 0 = off, non-zero = on */
#define NVS_KEY_MQTT_BROKER "mqtt_broker" /* str */
#define NVS_KEY_MQTT_PORT   "mqtt_port"   /* u16 */
#define NVS_KEY_MQTT_USER   "mqtt_user"   /* str */
#define NVS_KEY_MQTT_PASS   "mqtt_pass"   /* str (write-only) */
#define NVS_KEY_MQTT_BASE   "mqtt_base"   /* str */
#define NVS_KEY_MQTT_DEV    "mqtt_dev"    /* str */
#define NVS_KEY_CAN_BAUD    "can_baud"    /* u32, kbit/s */

#define CAN_BAUD_DEFAULT_KBPS 500u

/* sdkconfig fallbacks. The MQTT Kconfig symbols only exist when
 * CONFIG_WIFI_CAN_MQTT_ENABLED is set, so guard every reference to keep this
 * module compilable in both configurations; the fallback is then the sdkconfig
 * default (or the documented built-in default). */
#ifdef CONFIG_WIFI_CAN_MQTT_BROKER
#define CFG_MQTT_BROKER CONFIG_WIFI_CAN_MQTT_BROKER
#else
#define CFG_MQTT_BROKER ""
#endif
#ifdef CONFIG_WIFI_CAN_MQTT_PORT
#define CFG_MQTT_PORT ((uint16_t)CONFIG_WIFI_CAN_MQTT_PORT)
#else
#define CFG_MQTT_PORT 1883u
#endif
#ifdef CONFIG_WIFI_CAN_MQTT_USERNAME
#define CFG_MQTT_USER CONFIG_WIFI_CAN_MQTT_USERNAME
#else
#define CFG_MQTT_USER ""
#endif
#ifdef CONFIG_WIFI_CAN_MQTT_PASSWORD
#define CFG_MQTT_PASS CONFIG_WIFI_CAN_MQTT_PASSWORD
#else
#define CFG_MQTT_PASS ""
#endif
#ifdef CONFIG_WIFI_CAN_MQTT_BASE_TOPIC
#define CFG_MQTT_BASE CONFIG_WIFI_CAN_MQTT_BASE_TOPIC
#else
#define CFG_MQTT_BASE "myobd"
#endif

/* Same resolution chain mqtt_start() has always used for the device id:
 * CONFIG device id -> station hostname -> "myobd". */
static const char *cfg_default_device_id(void) {
#ifdef CONFIG_WIFI_CAN_MQTT_DEVICE_ID
    if (CONFIG_WIFI_CAN_MQTT_DEVICE_ID[0] != '\0') {
        return CONFIG_WIFI_CAN_MQTT_DEVICE_ID;
    }
#endif
#ifdef CONFIG_WIFI_CAN_HOSTNAME
    if (CONFIG_WIFI_CAN_HOSTNAME[0] != '\0') {
        return CONFIG_WIFI_CAN_HOSTNAME;
    }
#endif
    return "myobd";
}

/* Read a string from NVS; returns false (and leaves *out untouched) when the
 * key is missing, empty, or unreadable, so the sdkconfig default survives. */
static bool cfg_read_str(nvs_handle_t h, const char *key, char *out, size_t len) {
    size_t required = len;
    esp_err_t err = nvs_get_str(h, key, out, &required);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return false;
    }
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "NVS read '%s' failed (%s); using default",
                 key, esp_err_to_name(err));
        return false;
    }
    return out[0] != '\0';
}

esp_err_t app_cfg_mqtt_load(app_mqtt_cfg_t *out) {
    if (out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    /* Start from the sdkconfig defaults: identical to today's behaviour. */
    out->enabled = true;
    strlcpy(out->broker, CFG_MQTT_BROKER, sizeof(out->broker));
    out->port = CFG_MQTT_PORT;
    strlcpy(out->username, CFG_MQTT_USER, sizeof(out->username));
    strlcpy(out->password, CFG_MQTT_PASS, sizeof(out->password));
    strlcpy(out->base_topic,
            (CFG_MQTT_BASE[0] != '\0') ? CFG_MQTT_BASE : "myobd",
            sizeof(out->base_topic));
    strlcpy(out->device_id, cfg_default_device_id(), sizeof(out->device_id));

    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READONLY, &h);
    if (err != ESP_OK) {
        /* No saved override (typical on a fresh device): pure sdkconfig. */
        if (err != ESP_ERR_NVS_NOT_FOUND) {
            ESP_LOGW(TAG, "NVS open '%s' failed (%s); using defaults",
                     NVS_NS, esp_err_to_name(err));
        }
        return ESP_OK;
    }

    uint8_t enabled;
    if (nvs_get_u8(h, NVS_KEY_MQTT_EN, &enabled) == ESP_OK) {
        out->enabled = (enabled != 0u);
    }
    if (cfg_read_str(h, NVS_KEY_MQTT_BROKER, out->broker, sizeof(out->broker))) {
        /* override applied */
    }
    uint16_t port;
    if (nvs_get_u16(h, NVS_KEY_MQTT_PORT, &port) == ESP_OK) {
        if (port >= 1u) { /* u16 can never exceed 65535; 0 is invalid */
            out->port = port;
        } else {
            ESP_LOGW(TAG, "NVS '%s' out of range (0); using default",
                     NVS_KEY_MQTT_PORT);
        }
    }
    if (cfg_read_str(h, NVS_KEY_MQTT_USER, out->username, sizeof(out->username))) {
        /* override applied */
    }
    if (cfg_read_str(h, NVS_KEY_MQTT_PASS, out->password, sizeof(out->password))) {
        /* override applied */
    }
    if (cfg_read_str(h, NVS_KEY_MQTT_BASE, out->base_topic, sizeof(out->base_topic))) {
        /* override applied */
    }
    if (cfg_read_str(h, NVS_KEY_MQTT_DEV, out->device_id, sizeof(out->device_id))) {
        /* override applied */
    }

    nvs_close(h);
    return ESP_OK;
}

esp_err_t app_cfg_mqtt_save(const app_mqtt_cfg_t *cfg) {
    if (cfg == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS open '%s' failed (%s)", NVS_NS, esp_err_to_name(err));
        return err;
    }

    char base[sizeof(cfg->base_topic)];
    char dev[sizeof(cfg->device_id)];
    strlcpy(base, cfg->base_topic[0] != '\0' ? cfg->base_topic : "myobd", sizeof(base));
    strlcpy(dev, cfg->device_id[0] != '\0' ? cfg->device_id : "myobd", sizeof(dev));

    err = nvs_set_u8(h, NVS_KEY_MQTT_EN, cfg->enabled ? 1u : 0u);
    if (err == ESP_OK) {
        err = nvs_set_str(h, NVS_KEY_MQTT_BROKER, cfg->broker);
    }
    if (err == ESP_OK) {
        err = nvs_set_u16(h, NVS_KEY_MQTT_PORT, cfg->port);
    }
    if (err == ESP_OK) {
        err = nvs_set_str(h, NVS_KEY_MQTT_USER, cfg->username);
    }
    if (err == ESP_OK) {
        err = nvs_set_str(h, NVS_KEY_MQTT_PASS, cfg->password);
    }
    if (err == ESP_OK) {
        err = nvs_set_str(h, NVS_KEY_MQTT_BASE, base);
    }
    if (err == ESP_OK) {
        err = nvs_set_str(h, NVS_KEY_MQTT_DEV, dev);
    }
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS save '%s' failed (%s)", NVS_NS, esp_err_to_name(err));
    }
    return err;
}

bool app_cfg_can_baud_allowed(uint32_t kbps) {
    return kbps == 125u || kbps == 250u || kbps == 500u || kbps == 1000u;
}

uint32_t app_cfg_can_baud_kbps(void) {
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READONLY, &h);
    if (err != ESP_OK) {
        if (err != ESP_ERR_NVS_NOT_FOUND) {
            ESP_LOGW(TAG, "NVS open '%s' failed (%s); using %u kbit/s default",
                     NVS_NS, esp_err_to_name(err), CAN_BAUD_DEFAULT_KBPS);
        }
        return CAN_BAUD_DEFAULT_KBPS;
    }
    uint32_t kbps = 0;
    if (nvs_get_u32(h, NVS_KEY_CAN_BAUD, &kbps) == ESP_OK &&
        app_cfg_can_baud_allowed(kbps)) {
        nvs_close(h);
        return kbps;
    }
    if (kbps != 0u) {
        ESP_LOGW(TAG, "NVS '%s' not an allowed baud (%lu); using %u kbit/s default",
                 NVS_KEY_CAN_BAUD, (unsigned long)kbps, CAN_BAUD_DEFAULT_KBPS);
    }
    nvs_close(h);
    return CAN_BAUD_DEFAULT_KBPS;
}

esp_err_t app_cfg_can_baud_save(uint32_t kbps) {
    if (!app_cfg_can_baud_allowed(kbps)) {
        return ESP_ERR_INVALID_ARG;
    }
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS open '%s' failed (%s)", NVS_NS, esp_err_to_name(err));
        return err;
    }
    err = nvs_set_u32(h, NVS_KEY_CAN_BAUD, kbps);
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "NVS save '%s' failed (%s)", NVS_NS, esp_err_to_name(err));
    }
    return err;
}
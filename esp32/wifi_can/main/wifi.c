#include "wifi.h"

#include <stdio.h>
#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs.h"
#include "sdkconfig.h"

static const char *TAG = "wifi";

/* Runtime WiFi overrides stored in NVS (namespace "wifi"). Every key is
 * optional: a missing/empty/unreadable value falls back to the sdkconfig
 * default, so with an untouched NVS the firmware behaves exactly like a pure
 * sdkconfig build. NVS is only written by the serial CLI ('wifi' command) and
 * is never erased on boot, so settings survive 'idf.py flash' upgrades. */
#define NVS_NS "wifi"
#define NVS_KEY_MODE "mode"          /* u8: 0 = STA, 1 = AP */
#define NVS_KEY_STA_SSID "sta_ssid"
#define NVS_KEY_STA_PASS "sta_pass"
#define NVS_KEY_AP_SSID "ap_ssid"
#define NVS_KEY_AP_PASS "ap_pass"
#define NVS_KEY_AP_CHAN "ap_channel" /* u8 */

/* sdkconfig fallbacks. The Kconfig symbols only exist for the selected
 * mode, so guard each one to keep both code paths compilable under any
 * configuration; the fallback value is then the sdkconfig default. */
#ifdef CONFIG_WIFI_CAN_STA_SSID
#define CFG_STA_SSID CONFIG_WIFI_CAN_STA_SSID
#else
#define CFG_STA_SSID ""
#endif
#ifdef CONFIG_WIFI_CAN_STA_PASSWORD
#define CFG_STA_PASS CONFIG_WIFI_CAN_STA_PASSWORD
#else
#define CFG_STA_PASS ""
#endif
#ifdef CONFIG_WIFI_CAN_HOSTNAME
#define CFG_HOSTNAME CONFIG_WIFI_CAN_HOSTNAME
#else
#define CFG_HOSTNAME "myobd"
#endif
#ifdef CONFIG_WIFI_CAN_AP_SSID
#define CFG_AP_SSID CONFIG_WIFI_CAN_AP_SSID
#else
#define CFG_AP_SSID "myOBD"
#endif
#ifdef CONFIG_WIFI_CAN_AP_PASSWORD
#define CFG_AP_PASS CONFIG_WIFI_CAN_AP_PASSWORD
#else
#define CFG_AP_PASS ""
#endif
#ifdef CONFIG_WIFI_CAN_AP_CHANNEL
#define CFG_AP_CHANNEL CONFIG_WIFI_CAN_AP_CHANNEL
#else
#define CFG_AP_CHANNEL 1
#endif

static wifi_info_t s_info;
static SemaphoreHandle_t s_info_lock;
static esp_netif_t *s_netif;
static bool s_override_active; /* set when an NVS override was applied at boot */

typedef struct {
    bool sta_mode; /* true = STA, false = AP */
    char sta_ssid[33];
    char sta_pass[64];
    char ap_ssid[33];
    char ap_pass[64];
    uint8_t ap_channel;
} wifi_cfg_t;

static void set_sta_ip(const char *ip) {
    if (s_info_lock == NULL || xSemaphoreTake(s_info_lock, pdMS_TO_TICKS(10)) != pdTRUE) {
        return;
    }
    strlcpy(s_info.ip, ip, sizeof(s_info.ip));
    s_info.connected = strcmp(ip, "-") != 0;
    xSemaphoreGive(s_info_lock);
}

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data) {
    (void)arg;
    if (base == WIFI_EVENT) {
        if (id == WIFI_EVENT_STA_START) {
            esp_wifi_connect();
        } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
            set_sta_ip("-");
            esp_wifi_connect();
        } else if (id == WIFI_EVENT_AP_STACONNECTED) {
            ESP_LOGI(TAG, "station joined the AP");
        } else if (id == WIFI_EVENT_AP_STADISCONNECTED) {
            ESP_LOGI(TAG, "station left the AP");
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *event = (const ip_event_got_ip_t *)data;
        char ip[16];
        snprintf(ip, sizeof(ip), IPSTR, IP2STR(&event->ip_info.ip));
        set_sta_ip(ip);
        ESP_LOGI(TAG, "station got ip %s", ip);
    }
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
        ESP_LOGW(TAG, "NVS read '%s' failed (%s); using sdkconfig default",
                 key, esp_err_to_name(err));
        return false;
    }
    return out[0] != '\0';
}

/* Resolve the effective WiFi config: NVS override first, sdkconfig fallback.
 * Any NVS failure (missing namespace, bad value) silently keeps the sdkconfig
 * values, so boot behaviour is unchanged unless an override was saved. */
static void wifi_cfg_load(wifi_cfg_t *cfg) {
#if CONFIG_WIFI_CAN_MODE_STA
    cfg->sta_mode = true;
#else
    cfg->sta_mode = false;
#endif
    strlcpy(cfg->sta_ssid, CFG_STA_SSID, sizeof(cfg->sta_ssid));
    strlcpy(cfg->sta_pass, CFG_STA_PASS, sizeof(cfg->sta_pass));
    strlcpy(cfg->ap_ssid, CFG_AP_SSID, sizeof(cfg->ap_ssid));
    strlcpy(cfg->ap_pass, CFG_AP_PASS, sizeof(cfg->ap_pass));
    cfg->ap_channel = CFG_AP_CHANNEL;

    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READONLY, &h);
    if (err != ESP_OK) {
        /* No saved override (typical on a fresh device): pure sdkconfig. */
        return;
    }

    uint8_t mode;
    if (nvs_get_u8(h, NVS_KEY_MODE, &mode) == ESP_OK && mode <= 1) {
        cfg->sta_mode = (mode == 0);
        s_override_active = true;
    }
    if (cfg_read_str(h, NVS_KEY_STA_SSID, cfg->sta_ssid, sizeof(cfg->sta_ssid))) {
        s_override_active = true;
    }
    if (cfg_read_str(h, NVS_KEY_STA_PASS, cfg->sta_pass, sizeof(cfg->sta_pass))) {
        s_override_active = true;
    }
    if (cfg_read_str(h, NVS_KEY_AP_SSID, cfg->ap_ssid, sizeof(cfg->ap_ssid))) {
        s_override_active = true;
    }
    if (cfg_read_str(h, NVS_KEY_AP_PASS, cfg->ap_pass, sizeof(cfg->ap_pass))) {
        s_override_active = true;
    }
    uint8_t channel;
    if (nvs_get_u8(h, NVS_KEY_AP_CHAN, &channel) == ESP_OK && channel >= 1 && channel <= 13) {
        cfg->ap_channel = channel;
        s_override_active = true;
    }

    nvs_close(h);
    if (s_override_active) {
        ESP_LOGI(TAG, "NVS WiFi override active (mode=%s)", cfg->sta_mode ? "STA" : "AP");
    }
}

static esp_err_t start_ap(const wifi_cfg_t *cfg) {
    if (s_netif == NULL) {
        return ESP_ERR_NO_MEM;
    }

    size_t password_len = strlen(cfg->ap_pass);
    if (password_len != 0 && password_len < 8) {
        ESP_LOGE(TAG, "AP password must be empty or at least 8 characters");
        return ESP_ERR_INVALID_ARG;
    }

    wifi_config_t config = {0};
    strlcpy((char *)config.ap.ssid, cfg->ap_ssid, sizeof(config.ap.ssid));
    config.ap.ssid_len = (uint8_t)strlen((char *)config.ap.ssid);
    config.ap.channel = cfg->ap_channel;
    config.ap.max_connection = 4;
    if (password_len == 0) {
        config.ap.authmode = WIFI_AUTH_OPEN;
    } else {
        config.ap.authmode = WIFI_AUTH_WPA2_PSK;
        strlcpy((char *)config.ap.password, cfg->ap_pass, sizeof(config.ap.password));
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &config));
    ESP_ERROR_CHECK(esp_wifi_start());

    char ip[16] = "192.168.4.1";
    esp_netif_ip_info_t ip_info;
    if (esp_netif_get_ip_info(s_netif, &ip_info) == ESP_OK) {
        snprintf(ip, sizeof(ip), IPSTR, IP2STR(&ip_info.ip));
    }

    if (s_info_lock != NULL && xSemaphoreTake(s_info_lock, pdMS_TO_TICKS(10)) == pdTRUE) {
        strlcpy(s_info.mode, "AP", sizeof(s_info.mode));
        strlcpy(s_info.ssid, cfg->ap_ssid, sizeof(s_info.ssid));
        strlcpy(s_info.ip, ip, sizeof(s_info.ip));
        s_info.connected = true;
        xSemaphoreGive(s_info_lock);
    }
    ESP_LOGI(TAG, "AP ready: SSID=%s IP=%s", cfg->ap_ssid, ip);
    return ESP_OK;
}

static esp_err_t start_sta(const wifi_cfg_t *cfg) {
    if (cfg->sta_ssid[0] == '\0') {
        ESP_LOGE(TAG, "STA SSID is empty; set it via menuconfig or the 'wifi sta' CLI command");
        return ESP_ERR_INVALID_ARG;
    }

    if (s_netif == NULL) {
        return ESP_ERR_NO_MEM;
    }
    esp_netif_set_hostname(s_netif, CFG_HOSTNAME);

    wifi_config_t config = {0};
    strlcpy((char *)config.sta.ssid, cfg->sta_ssid, sizeof(config.sta.ssid));
    strlcpy((char *)config.sta.password, cfg->sta_pass, sizeof(config.sta.password));
    config.sta.threshold.authmode = cfg->sta_pass[0] == '\0' ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;

    if (s_info_lock != NULL && xSemaphoreTake(s_info_lock, pdMS_TO_TICKS(10)) == pdTRUE) {
        strlcpy(s_info.mode, "STA", sizeof(s_info.mode));
        strlcpy(s_info.ssid, cfg->sta_ssid, sizeof(s_info.ssid));
        strlcpy(s_info.ip, "-", sizeof(s_info.ip));
        s_info.connected = false;
        xSemaphoreGive(s_info_lock);
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
    ESP_ERROR_CHECK(esp_wifi_start());
    esp_wifi_set_ps(WIFI_PS_NONE);
    ESP_LOGI(TAG, "STA started for SSID %s", cfg->sta_ssid);
    return ESP_OK;
}

esp_err_t wifi_start(void) {
    s_info_lock = xSemaphoreCreateMutex();
    if (s_info_lock == NULL) {
        return ESP_ERR_NO_MEM;
    }
    memset(&s_info, 0, sizeof(s_info));

    wifi_cfg_t cfg;
    wifi_cfg_load(&cfg);

    s_netif = cfg.sta_mode ? esp_netif_create_default_wifi_sta()
                           : esp_netif_create_default_wifi_ap();
    if (s_netif == NULL) {
        return ESP_ERR_NO_MEM;
    }

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                        wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                                        wifi_event_handler, NULL, NULL));

    return cfg.sta_mode ? start_sta(&cfg) : start_ap(&cfg);
}

void wifi_get_info(wifi_info_t *out) {
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (s_info_lock == NULL || xSemaphoreTake(s_info_lock, pdMS_TO_TICKS(10)) != pdTRUE) {
        return;
    }
    *out = s_info;
    xSemaphoreGive(s_info_lock);
}

bool wifi_override_active(void) {
    return s_override_active;
}

esp_err_t wifi_save_sta(const char *ssid, const char *password) {
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        return err;
    }
    err = nvs_set_str(h, NVS_KEY_STA_SSID, ssid);
    if (err == ESP_OK) {
        err = nvs_set_str(h, NVS_KEY_STA_PASS, password);
    }
    if (err == ESP_OK) {
        err = nvs_set_u8(h, NVS_KEY_MODE, 0);
    }
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    return err;
}

esp_err_t wifi_save_ap(const char *ssid, const char *password) {
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        return err;
    }
    err = nvs_set_str(h, NVS_KEY_AP_SSID, ssid);
    if (err == ESP_OK) {
        err = nvs_set_str(h, NVS_KEY_AP_PASS, password);
    }
    if (err == ESP_OK) {
        err = nvs_set_u8(h, NVS_KEY_MODE, 1);
    }
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    return err;
}

esp_err_t wifi_save_ap_chan(const char *ssid, const char *password,
                            uint8_t channel) {
    if (channel < 1u || channel > 13u) {
        return ESP_ERR_INVALID_ARG;
    }
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        return err;
    }
    err = nvs_set_str(h, NVS_KEY_AP_SSID, ssid);
    if (err == ESP_OK) {
        err = nvs_set_str(h, NVS_KEY_AP_PASS, password);
    }
    if (err == ESP_OK) {
        err = nvs_set_u8(h, NVS_KEY_MODE, 1);
    }
    if (err == ESP_OK) {
        err = nvs_set_u8(h, NVS_KEY_AP_CHAN, channel);
    }
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    return err;
}

esp_err_t wifi_cfg_clear(void) {
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK; /* nothing saved */
    }
    if (err != ESP_OK) {
        return err;
    }
    err = nvs_erase_all(h);
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    return err;
}
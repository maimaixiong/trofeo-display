#include "wifi.h"

#include <stdio.h>
#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "sdkconfig.h"

static const char *TAG = "wifi";

static wifi_info_t s_info;
static SemaphoreHandle_t s_info_lock;
static esp_netif_t *s_netif;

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

#if !CONFIG_WIFI_CAN_MODE_STA
static esp_err_t start_ap(void) {
    if (s_netif == NULL) {
        return ESP_ERR_NO_MEM;
    }

    size_t password_len = strlen(CONFIG_WIFI_CAN_AP_PASSWORD);
    if (password_len != 0 && password_len < 8) {
        ESP_LOGE(TAG, "AP password must be empty or at least 8 characters");
        return ESP_ERR_INVALID_ARG;
    }

    wifi_config_t config = {0};
    strlcpy((char *)config.ap.ssid, CONFIG_WIFI_CAN_AP_SSID, sizeof(config.ap.ssid));
    config.ap.ssid_len = (uint8_t)strlen((char *)config.ap.ssid);
    config.ap.channel = CONFIG_WIFI_CAN_AP_CHANNEL;
    config.ap.max_connection = 4;
    if (password_len == 0) {
        config.ap.authmode = WIFI_AUTH_OPEN;
    } else {
        config.ap.authmode = WIFI_AUTH_WPA2_PSK;
        strlcpy((char *)config.ap.password, CONFIG_WIFI_CAN_AP_PASSWORD,
                sizeof(config.ap.password));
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
        strlcpy(s_info.ssid, CONFIG_WIFI_CAN_AP_SSID, sizeof(s_info.ssid));
        strlcpy(s_info.ip, ip, sizeof(s_info.ip));
        s_info.connected = true;
        xSemaphoreGive(s_info_lock);
    }
    ESP_LOGI(TAG, "AP ready: SSID=%s IP=%s", CONFIG_WIFI_CAN_AP_SSID, ip);
    return ESP_OK;
}
#endif

#if CONFIG_WIFI_CAN_MODE_STA
static esp_err_t start_sta(void) {
    if (strlen(CONFIG_WIFI_CAN_STA_SSID) == 0) {
        ESP_LOGE(TAG, "STA SSID is empty; edit menuconfig -> myOBD WiFi/CAN gateway");
        return ESP_ERR_INVALID_ARG;
    }

    if (s_netif == NULL) {
        return ESP_ERR_NO_MEM;
    }
    esp_netif_set_hostname(s_netif, CONFIG_WIFI_CAN_HOSTNAME);

    wifi_config_t config = {0};
    strlcpy((char *)config.sta.ssid, CONFIG_WIFI_CAN_STA_SSID, sizeof(config.sta.ssid));
    strlcpy((char *)config.sta.password, CONFIG_WIFI_CAN_STA_PASSWORD,
            sizeof(config.sta.password));
    config.sta.threshold.authmode = strlen(CONFIG_WIFI_CAN_STA_PASSWORD) == 0
                                        ? WIFI_AUTH_OPEN
                                        : WIFI_AUTH_WPA2_PSK;

    if (s_info_lock != NULL && xSemaphoreTake(s_info_lock, pdMS_TO_TICKS(10)) == pdTRUE) {
        strlcpy(s_info.mode, "STA", sizeof(s_info.mode));
        strlcpy(s_info.ssid, CONFIG_WIFI_CAN_STA_SSID, sizeof(s_info.ssid));
        strlcpy(s_info.ip, "-", sizeof(s_info.ip));
        s_info.connected = false;
        xSemaphoreGive(s_info_lock);
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
    ESP_ERROR_CHECK(esp_wifi_start());
    esp_wifi_set_ps(WIFI_PS_NONE);
    ESP_LOGI(TAG, "STA started for SSID %s", CONFIG_WIFI_CAN_STA_SSID);
    return ESP_OK;
}
#endif

esp_err_t wifi_start(void) {
    s_info_lock = xSemaphoreCreateMutex();
    if (s_info_lock == NULL) {
        return ESP_ERR_NO_MEM;
    }
    memset(&s_info, 0, sizeof(s_info));

#if CONFIG_WIFI_CAN_MODE_STA
    s_netif = esp_netif_create_default_wifi_sta();
#else
    s_netif = esp_netif_create_default_wifi_ap();
#endif
    if (s_netif == NULL) {
        return ESP_ERR_NO_MEM;
    }

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                        wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                                        wifi_event_handler, NULL, NULL));

#if CONFIG_WIFI_CAN_MODE_STA
    return start_sta();
#else
    return start_ap();
#endif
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

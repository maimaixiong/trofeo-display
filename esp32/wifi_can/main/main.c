#include <string.h>

#include "can_bus.h"
#include "console.h"
#include "isotp.h"
#include "mqtt.h"
#include "web.h"
#include "wifi.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

static const char *TAG = "wifi_can";

void app_main(void) {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    ESP_LOGI(TAG, "myOBD WiFi/CAN gateway (OBD-II 500 kbit/s, HTTP/Web + raw TCP)");

    err = can_bus_init();
    if (err == ESP_OK) {
        can_bus_start();
        err = isotp_init();
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "ISO-TP init failed: %s", esp_err_to_name(err));
        }
    } else {
        ESP_LOGE(TAG, "CAN init failed: %s", esp_err_to_name(err));
    }

    err = wifi_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "WiFi start failed: %s", esp_err_to_name(err));
    }

    err = web_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "web server start failed: %s", esp_err_to_name(err));
    }

    err = mqtt_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "MQTT start failed: %s", esp_err_to_name(err));
    }

    /* Non-blocking: the console REPL runs in its own task; on failure this
     * only logs a warning and boot continues. */
    err = console_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "console start failed: %s", esp_err_to_name(err));
    }

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(10000));
        wifi_info_t wifi;
        wifi_get_info(&wifi);
        can_bus_status_t can;
        can_bus_get_status(&can);
        can_obd_values_t obd;
        can_bus_get_obd(&obd);
        ESP_LOGI(TAG,
                 "wifi=%s ssid=%s ip=%s | CAN=%s rx=%lu tx=%lu err=%lu | "
                 "OBD seen=%s rpm=%.0f speed=%.0f coolant=%.0f voltage=%.1f",
                 wifi.mode, wifi.ssid, wifi.ip, can.state,
                 (unsigned long)can.rx_frames, (unsigned long)can.tx_frames,
                 (unsigned long)(can.tx_errors + can.bus_errors),
                 can.obd_seen ? "yes" : "no",
                 (double)obd.rpm, (double)obd.speed_kmh,
                 (double)obd.coolant_c, (double)obd.voltage_v);
    }
}

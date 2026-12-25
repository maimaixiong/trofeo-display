#include "can_obd.h"
#include "board.h"

#include <string.h>

#include "driver/gpio.h"
#include "driver/twai.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "can_obd";

#define OBD_REQUEST_ID 0x7DFu
#define OBD_FIRST_REPLY_ID 0x7E8u
#define OBD_LAST_REPLY_ID 0x7EFu
#define OBD_PID_RPM 0x0Cu
#define OBD_PID_COOLANT 0x05u
#define OBD_PID_SPEED 0x0Du
#define OBD_PID_VOLTAGE 0x42u

static bool s_obd_seen;
static bool s_started;

static esp_err_t enable_transceiver(void) {
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << IBMU_CAN_STB_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t err = gpio_config(&io);
    if (err == ESP_OK) {
        gpio_set_level(IBMU_CAN_STB_GPIO, 0); /* TJA1042 STB low = normal mode */
    }
    return err;
}

esp_err_t can_obd_init(void) {
    if (s_started) {
        return ESP_OK;
    }

    esp_err_t err = enable_transceiver();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "CAN transceiver enable failed: %s", esp_err_to_name(err));
        return err;
    }

    twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT(
        (gpio_num_t)IBMU_CAN_TX_GPIO,
        (gpio_num_t)IBMU_CAN_RX_GPIO,
        TWAI_MODE_NORMAL);
    general.tx_queue_len = 8;
    general.rx_queue_len = 16;
    twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    err = twai_driver_install(&general, &timing, &filter);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "TWAI install failed: %s", esp_err_to_name(err));
        return err;
    }
    err = twai_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "TWAI start failed: %s", esp_err_to_name(err));
        return err;
    }

    s_started = true;
    ESP_LOGI(TAG, "CAN 500 kbit/s on TX=GPIO%d RX=GPIO%d STB=GPIO%d",
             IBMU_CAN_TX_GPIO, IBMU_CAN_RX_GPIO, IBMU_CAN_STB_GPIO);
    return ESP_OK;
}

bool can_obd_has_obd(void) {
    return s_obd_seen;
}

/* Request one OBD-II PID and wait for one positive CAN response. */
static bool obd_query(uint8_t pid, uint8_t *payload, size_t max_len, size_t *out_len) {
    twai_message_t tx = {0};
    tx.identifier = OBD_REQUEST_ID;
    tx.extd = 0;
    tx.rtr = 0;
    tx.data_length_code = 8;
    tx.data[0] = 0x02; /* two data bytes: mode + PID */
    tx.data[1] = 0x01; /* mode 01: current powertrain data */
    tx.data[2] = pid;

    if (twai_transmit(&tx, pdMS_TO_TICKS(15)) != ESP_OK) {
        return false;
    }

    TickType_t start = xTaskGetTickCount();
    while ((xTaskGetTickCount() - start) < pdMS_TO_TICKS(25)) {
        twai_message_t rx;
        if (twai_receive(&rx, pdMS_TO_TICKS(3)) != ESP_OK) {
            continue;
        }
        if (rx.extd || rx.rtr || rx.data_length_code < 3) {
            continue;
        }
        if (rx.identifier < OBD_FIRST_REPLY_ID || rx.identifier > OBD_LAST_REPLY_ID) {
            continue;
        }
        if (rx.data[1] != 0x41 || rx.data[2] != pid) {
            continue;
        }
        /* CAN OBD-II single-frame encoding: data[0] = number of following
         * data bytes. For a positive response those are [0x41, pid, ...]. */
        size_t n = rx.data[0];
        if (n < 3u || n > (size_t)rx.data_length_code - 1u) {
            continue;
        }
        n -= 2u;
        if (n == 0u || n > max_len || n > 6u) {
            continue;
        }
        memcpy(payload, &rx.data[3], n);
        *out_len = n;
        s_obd_seen = true;
        return true;
    }
    return false;
}

void can_obd_poll(can_values_t *out) {
    if (!s_started || out == NULL) {
        return;
    }

    uint8_t data[6];
    size_t len = 0u;

    if (obd_query(OBD_PID_RPM, data, sizeof(data), &len) && len >= 2u) {
        out->rpm = (float)(((uint32_t)data[0] << 8) | data[1]) / 4.0f;
        out->rpm_valid = true;
    }
    if (obd_query(OBD_PID_SPEED, data, sizeof(data), &len) && len >= 1u) {
        out->speed_kmh = (float)data[0];
        out->speed_valid = true;
    }
    if (obd_query(OBD_PID_COOLANT, data, sizeof(data), &len) && len >= 1u) {
        out->coolant_c = (float)data[0] - 40.0f;
        out->coolant_valid = true;
    }
    if (obd_query(OBD_PID_VOLTAGE, data, sizeof(data), &len) && len >= 2u) {
        out->battery_v = (float)(((uint32_t)data[0] << 8) | data[1]) / 1000.0f;
        out->battery_valid = true;
    }
}

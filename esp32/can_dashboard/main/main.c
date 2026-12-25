#include <stdio.h>
#include <string.h>

#include "board.h"
#include "can_obd.h"
#include "tdof_usb.h"

#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "can_dashboard";

/* TDOF_CMD_WIDGET_DATA ABI (firmware dashboard.h). */
typedef struct __attribute__((packed)) {
    uint8_t  widget_id;
    uint8_t  update_mask;
    uint8_t  status;
    uint8_t  accent;
    uint16_t progress_pm;
    uint16_t chart_sample;
    char     title[16];
    char     value[24];
} tdof_widget_item_t;

_Static_assert(sizeof(tdof_widget_item_t) == 48u, "widget item must be 48 bytes");

#define DASH_LAYOUT_GAUGE 3u
#define DASH_UPD_TITLE 0x01u
#define DASH_UPD_VALUE 0x02u
#define DASH_UPD_PROGRESS 0x04u
#define DASH_UPD_STATUS 0x10u
#define DASH_UPD_ACCENT 0x20u
#define DASH_UPD_ALL (DASH_UPD_TITLE | DASH_UPD_VALUE | DASH_UPD_PROGRESS | \
                      DASH_UPD_STATUS | DASH_UPD_ACCENT)

#define WIDGET_FLAGS (TDOF_FLAG_VSYNC | TDOF_FLAG_HOLD)
#define DASH_UPDATE_MS 20

/* UTF-8: 水温, 转速, 车速, 电压. Widget order matches firmware layout 3:
 * coolant, RPM, speed, battery. */
static const char *const k_titles[4] = {
    "\xE6\xB0\xB4\xE6\xB8\xA9",
    "\xE8\xBD\xAC\xE9\x80\x9F",
    "\xE8\xBD\xA6\xE9\x80\x9F",
    "\xE7\x94\xB5\xE5\x8E\x8B",
};
static const uint8_t k_accents[4] = { 2u, 3u, 0u, 1u };

static can_values_t s_values;
static SemaphoreHandle_t s_values_lock;

static uint16_t clamp_pm(float value, float low, float high) {
    if (!(value >= low)) {
        value = low;
    }
    if (value > high) {
        value = high;
    }
    float f = (value - low) * 1000.0f / (high - low);
    if (f < 0.0f) {
        f = 0.0f;
    }
    if (f > 1000.0f) {
        f = 1000.0f;
    }
    return (uint16_t)(f + 0.5f);
}

static uint8_t rpm_status(const can_values_t *v) {
    if (!v->rpm_valid) return 0u;
    if (v->rpm > 7600.0f) return 3u;
    if (v->rpm > 6500.0f) return 2u;
    return 1u;
}

static uint8_t coolant_status(const can_values_t *v) {
    if (!v->coolant_valid) return 0u;
    if (v->coolant_c > 118.0f) return 3u;
    if (v->coolant_c > 110.0f) return 2u;
    return 1u;
}

static uint8_t battery_status(const can_values_t *v) {
    if (!v->battery_valid) return 0u;
    if (v->battery_v < 11.0f) return 3u;
    if (v->battery_v < 12.0f) return 2u;
    return 1u;
}

static void build_items(const can_values_t *v, tdof_widget_item_t items[4]) {
    memset(items, 0, sizeof(tdof_widget_item_t) * 4u);

    for (unsigned i = 0u; i < 4u; ++i) {
        items[i].widget_id = (uint8_t)i;
        items[i].update_mask = (uint8_t)DASH_UPD_ALL;
        items[i].status = 1u;
        items[i].accent = k_accents[i];
        snprintf(items[i].title, sizeof(items[i].title), "%s", k_titles[i]);
        snprintf(items[i].value, sizeof(items[i].value), "--");
    }

    if (v->coolant_valid) {
        items[0].progress_pm = clamp_pm(v->coolant_c, 40.0f, 130.0f);
        items[0].status = coolant_status(v);
        snprintf(items[0].value, sizeof(items[0].value), "%.0f", (double)v->coolant_c);
    }
    if (v->rpm_valid) {
        items[1].progress_pm = clamp_pm(v->rpm, 0.0f, 8000.0f);
        items[1].status = rpm_status(v);
        snprintf(items[1].value, sizeof(items[1].value), "%.0f", (double)v->rpm);
    }
    if (v->speed_valid) {
        items[2].progress_pm = clamp_pm(v->speed_kmh, 0.0f, 180.0f);
        items[2].status = 1u;
        snprintf(items[2].value, sizeof(items[2].value), "%.0f", (double)v->speed_kmh);
    }
    if (v->battery_valid) {
        items[3].progress_pm = clamp_pm(v->battery_v, 10.0f, 16.0f);
        items[3].status = battery_status(v);
        snprintf(items[3].value, sizeof(items[3].value), "%.1f", (double)v->battery_v);
    }
}

static esp_err_t select_gauge_layout(void) {
    uint32_t args[4] = { DASH_LAYOUT_GAUGE, 0u, 0u, 0u };
    tdof_reply_t reply;
    esp_err_t err = tdof_transact(TDOF_CMD_LAYOUT_SELECT, WIDGET_FLAGS, args, 0u,
                                  NULL, NULL, &reply);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "display layout %lu selected", (unsigned long)DASH_LAYOUT_GAUGE);
    }
    return err;
}

static esp_err_t send_items(const tdof_widget_item_t items[4]) {
    uint32_t args[4] = { 4u, 0u, 0u, 0u };
    tdof_reply_t reply;
    return tdof_transact_extra(TDOF_CMD_WIDGET_DATA, WIDGET_FLAGS, args, 0u,
                               NULL, NULL, items, sizeof(tdof_widget_item_t) * 4u,
                               &reply, NULL, 0u);
}

static void can_task(void *arg) {
    (void)arg;
    esp_err_t err = can_obd_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "CAN init failed: %s", esp_err_to_name(err));
        vTaskDelete(NULL);
        return;
    }

    can_values_t local;
    memset(&local, 0, sizeof(local));
    for (;;) {
        can_obd_poll(&local);
        xSemaphoreTake(s_values_lock, portMAX_DELAY);
        s_values = local;
        xSemaphoreGive(s_values_lock);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

static void display_task(void *arg) {
    (void)arg;
    bool layout_ready = false;

    for (;;) {
        if (!tdof_connected()) {
            layout_ready = false;
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }

        if (!layout_ready) {
            if (select_gauge_layout() != ESP_OK) {
                vTaskDelay(pdMS_TO_TICKS(200));
                continue;
            }
            layout_ready = true;
        }

        can_values_t values;
        xSemaphoreTake(s_values_lock, portMAX_DELAY);
        values = s_values;
        xSemaphoreGive(s_values_lock);

        tdof_widget_item_t items[4];
        build_items(&values, items);

        if (send_items(items) != ESP_OK) {
            ESP_LOGW(TAG, "widget update failed; will re-select layout");
            layout_ready = false;
            tdof_recover();
            vTaskDelay(pdMS_TO_TICKS(200));
            continue;
        }
        vTaskDelay(pdMS_TO_TICKS(DASH_UPDATE_MS));
    }
}

void app_main(void) {
    s_values_lock = xSemaphoreCreateMutex();
    if (s_values_lock == NULL) {
        ESP_LOGE(TAG, "failed to create values mutex");
        return;
    }
    memset(&s_values, 0, sizeof(s_values));

    /* The board's USB port is the only console while it is a USB device. Once
     * USB host mode starts this log usually disappears (by design). */
    ESP_LOGI(TAG, "Trofeo CAN dashboard (IBMU board, 500 kbit/s OBD-II)");
    vTaskDelay(pdMS_TO_TICKS(200));

    ESP_ERROR_CHECK(tdof_usb_start());

    if (xTaskCreate(can_task, "can", 4096, NULL, 5, NULL) != pdPASS) {
        ESP_LOGE(TAG, "failed to create CAN task");
    }
    if (xTaskCreate(display_task, "display", 6144, NULL, 5, NULL) != pdPASS) {
        ESP_LOGE(TAG, "failed to create display task");
    }

    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(10000));
        can_values_t v;
        xSemaphoreTake(s_values_lock, portMAX_DELAY);
        v = s_values;
        xSemaphoreGive(s_values_lock);
        ESP_LOGI(TAG, "display=%s OBD=%s rpm=%.0f speed=%.0f coolant=%.0f battery=%.1f",
                 tdof_connected() ? "attached" : "absent",
                 can_obd_has_obd() ? "yes" : "no",
                 (double)v.rpm, (double)v.speed_kmh, (double)v.coolant_c,
                 (double)v.battery_v);
    }
}

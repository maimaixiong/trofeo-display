#include "app_cfg.h"
#include "can_bus.h"
#include "board.h"
#include "isotp.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/twai.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "sdkconfig.h"

static const char *TAG = "can_bus";

#define OBD_REQUEST_ID      0x7DFu
#define OBD_FIRST_REPLY_ID  0x7E8u
#define OBD_LAST_REPLY_ID   0x7EFu
#define OBD_PID_COOLANT     0x05u
#define OBD_PID_RPM         0x0Cu
#define OBD_PID_SPEED       0x0Du
#define OBD_PID_VOLTAGE     0x42u

static bool s_initialized;
static QueueHandle_t s_tx_queue;
static SemaphoreHandle_t s_ring_lock;
static SemaphoreHandle_t s_obd_lock;

static can_frame_t s_ring[CAN_BUS_RING_SIZE];
static size_t s_ring_head;
static size_t s_ring_count;
static uint32_t s_next_seq = 1u;

static can_obd_values_t s_obd;
static volatile bool s_obd_seen;
static volatile uint32_t s_obd_requests;
static volatile uint32_t s_obd_responses;
static volatile uint32_t s_rx_frames;
static volatile uint32_t s_tx_frames;
static volatile uint32_t s_tx_errors;
static volatile uint32_t s_tx_drops;

/* On-demand OBD query state. Only one query runs at a time and the proactive
 * poller is paused while one is in flight, so a reply is unambiguous. */
static SemaphoreHandle_t s_query_lock;
static SemaphoreHandle_t s_query_done;
static volatile bool s_query_active;
static volatile uint8_t s_query_mode; /* expected reply mode = service + 0x40 */
static volatile uint8_t s_query_pid;  /* expected PID for service 01, else 0xFF */
static can_obd_reply_t s_query_reply;
static volatile bool s_poll_paused;
static volatile bool s_poll_disabled; /* runtime stop switch for the poller */
static volatile uint32_t s_poll_interval_ms = CONFIG_WIFI_CAN_OBD_POLL_MS;

/* Optional receive hook for the ISO-TP layer. */
static can_bus_rx_hook_t s_rx_hook;

void can_bus_set_rx_hook(can_bus_rx_hook_t hook) {
    s_rx_hook = hook;
}

void can_bus_set_poll_paused(bool paused) {
    s_poll_paused = paused;
}

/* Runtime polling control. Independent of s_poll_paused so an on-demand query
 * (which clears its own temporary pause) never turns a user's stop back on. */
void can_bus_set_obd_poll_enabled(bool enabled) {
    s_poll_disabled = !enabled;
    if (enabled && s_poll_interval_ms == 0u) {
        s_poll_interval_ms = 200u; /* default when the build had polling off */
    }
}

bool can_bus_obd_poll_enabled(void) {
    return !s_poll_disabled && s_poll_interval_ms > 0u;
}

uint32_t can_bus_obd_poll_interval_ms(void) {
    return s_poll_interval_ms;
}

void can_bus_set_obd_poll_interval_ms(uint32_t interval_ms) {
    s_poll_interval_ms = interval_ms;
    s_poll_disabled = (interval_ms == 0u);
}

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

static void record_frame(const twai_message_t *msg) {
    can_frame_t frame = {0};
    frame.timestamp_ms = (uint32_t)(esp_timer_get_time() / 1000);
    frame.id = msg->identifier;
    frame.dlc = msg->data_length_code > 8u ? 8u : msg->data_length_code;
    frame.ext = msg->extd;
    frame.rtr = msg->rtr;
    memcpy(frame.data, msg->data, frame.dlc);

    if (s_ring_lock == NULL || xSemaphoreTake(s_ring_lock, pdMS_TO_TICKS(5)) != pdTRUE) {
        return;
    }
    frame.seq = s_next_seq++;
    s_ring[s_ring_head] = frame;
    s_ring_head = (s_ring_head + 1u) % CAN_BUS_RING_SIZE;
    if (s_ring_count < CAN_BUS_RING_SIZE) {
        s_ring_count++;
    }
    xSemaphoreGive(s_ring_lock);
    s_rx_frames++;

    if (s_rx_hook != NULL) {
        s_rx_hook(&frame);
    }
}

/* Decode the four standard OBD-II PIDs this project cares about. */
static void decode_obd(const twai_message_t *msg) {
    if (msg->extd || msg->rtr || msg->data_length_code < 4u) {
        return;
    }
    if (msg->identifier < OBD_FIRST_REPLY_ID || msg->identifier > OBD_LAST_REPLY_ID) {
        return;
    }
    if (msg->data[1] != 0x41u) {
        return;
    }

    uint8_t n = msg->data[0]; /* number of bytes after this length byte */
    if (n < 3u || n > (uint8_t)(msg->data_length_code - 1u)) {
        return;
    }

    uint8_t pid = msg->data[2];
    uint8_t p0 = msg->data[3];
    uint8_t p1 = n >= 4u ? msg->data[4] : 0u;
    bool updated = false;

    if (s_obd_lock == NULL || xSemaphoreTake(s_obd_lock, pdMS_TO_TICKS(5)) != pdTRUE) {
        return;
    }
    switch (pid) {
        case OBD_PID_RPM:
            if (n >= 4u) {
                s_obd.rpm = (float)(((uint32_t)p0 << 8) | p1) / 4.0f;
                s_obd.rpm_valid = true;
                updated = true;
            }
            break;
        case OBD_PID_SPEED:
            s_obd.speed_kmh = (float)p0;
            s_obd.speed_valid = true;
            updated = true;
            break;
        case OBD_PID_COOLANT:
            s_obd.coolant_c = (float)p0 - 40.0f;
            s_obd.coolant_valid = true;
            updated = true;
            break;
        case OBD_PID_VOLTAGE:
            if (n >= 4u) {
                s_obd.voltage_v = (float)(((uint32_t)p0 << 8) | p1) / 1000.0f;
                s_obd.voltage_valid = true;
                updated = true;
            }
            break;
        default:
            break;
    }
    if (updated) {
        s_obd_seen = true;
        s_obd_responses++;
    }
    xSemaphoreGive(s_obd_lock);
}

/* Fulfil a pending on-demand OBD query when its reply frame arrives. */
static void obd_match_query(const twai_message_t *msg) {
    if (!s_query_active || s_query_done == NULL) {
        return;
    }
    if (msg->extd || msg->rtr || msg->data_length_code < 2u) {
        return;
    }
    if (msg->identifier < OBD_FIRST_REPLY_ID || msg->identifier > OBD_LAST_REPLY_ID) {
        return;
    }
    uint8_t mode = msg->data[1];
    if (mode == 0x7Fu) { /* negative response: 7F <service> <code> */
        s_query_reply.received = true;
        s_query_reply.positive = false;
        s_query_reply.mode = 0x7F;
        s_query_reply.neg_code = msg->data_length_code >= 4u ? msg->data[3] : 0u;
        s_query_active = false;
        xSemaphoreGive(s_query_done);
        return;
    }
    if (mode != s_query_mode) {
        return;
    }
    if (s_query_pid != 0xFFu && msg->data_length_code >= 3u && msg->data[2] != s_query_pid) {
        return; /* a different PID's reply; keep waiting */
    }
    s_query_reply.received = true;
    s_query_reply.positive = true;
    s_query_reply.mode = mode;
    s_query_reply.b2 = msg->data_length_code >= 3u ? msg->data[2] : 0u;
    uint8_t copy = msg->data_length_code >= 3u ? (uint8_t)(msg->data_length_code - 3u) : 0u;
    if (copy > 5u) {
        copy = 5u;
    }
    for (uint8_t i = 0; i < copy; ++i) {
        s_query_reply.data[i] = msg->data[3u + i];
    }
    s_query_reply.data_len = copy;
    s_query_active = false;
    xSemaphoreGive(s_query_done);
}

static void can_rx_task(void *arg) {
    (void)arg;
    for (;;) {
        twai_message_t msg;
        if (twai_receive(&msg, pdMS_TO_TICKS(50)) != ESP_OK) {
            continue;
        }
        record_frame(&msg);
        decode_obd(&msg);
        obd_match_query(&msg);
    }
}

static void can_tx_task(void *arg) {
    (void)arg;
    can_frame_t frame;
    for (;;) {
        if (xQueueReceive(s_tx_queue, &frame, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        twai_message_t msg = {0};
        msg.identifier = frame.id;
        msg.extd = frame.ext;
        msg.rtr = frame.rtr;
        msg.data_length_code = frame.dlc > 8u ? 8u : frame.dlc;
        memcpy(msg.data, frame.data, msg.data_length_code);

        if (twai_transmit(&msg, pdMS_TO_TICKS(20)) == ESP_OK) {
            s_tx_frames++;
        } else {
            s_tx_errors++;
        }
    }
}

static void can_recovery_task(void *arg) {
    (void)arg;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        if (!s_initialized) {
            continue;
        }
        twai_status_info_t info;
        if (twai_get_status_info(&info) == ESP_OK && info.state == TWAI_STATE_BUS_OFF) {
            ESP_LOGW(TAG, "bus-off detected; starting recovery");
            twai_initiate_recovery();
        }
    }
}

static void can_obd_poll_task(void *arg) {
    (void)arg;
    static const uint8_t pids[] = {
        OBD_PID_RPM, OBD_PID_SPEED, OBD_PID_COOLANT, OBD_PID_VOLTAGE,
    };

    for (;;) {
        uint32_t interval = s_poll_interval_ms;
        if (s_poll_disabled || interval == 0u) {
            vTaskDelay(pdMS_TO_TICKS(100)); /* stopped; re-check the switch */
            continue;
        }
        uint32_t gap_ms = interval / 4u;
        if (gap_ms < 10u) {
            gap_ms = 10u;
        }
        for (size_t i = 0; i < sizeof(pids); ++i) {
            if (s_poll_paused || s_poll_disabled) {
                /* an on-demand query owns the bus right now, or polling is off */
                vTaskDelay(pdMS_TO_TICKS(gap_ms));
                continue;
            }
            can_frame_t request = {0};
            request.id = OBD_REQUEST_ID;
            request.dlc = 8u;
            request.data[0] = 0x02u; /* two bytes follow: mode + PID */
            request.data[1] = 0x01u; /* mode 01: current powertrain data */
            request.data[2] = pids[i];
            if (can_bus_send(&request)) {
                s_obd_requests++;
            }
            vTaskDelay(pdMS_TO_TICKS(gap_ms));
        }
    }
}

/* Map a kbit/s value to the ESP-IDF TWAI timing constants. Unknown values
 * (which app_cfg_can_baud_kbps() never returns) fall back to 500 kbit/s. */
static twai_timing_config_t can_timing_for_baud(uint32_t kbps) {
    switch (kbps) {
    case 125u:
        return (twai_timing_config_t)TWAI_TIMING_CONFIG_125KBITS();
    case 250u:
        return (twai_timing_config_t)TWAI_TIMING_CONFIG_250KBITS();
    case 1000u:
        return (twai_timing_config_t)TWAI_TIMING_CONFIG_1MBITS();
    case 500u:
    default:
        return (twai_timing_config_t)TWAI_TIMING_CONFIG_500KBITS();
    }
}

esp_err_t can_bus_init(void) {
    if (s_initialized) {
        return ESP_OK;
    }

    s_tx_queue = xQueueCreate(CAN_BUS_TX_QUEUE_LEN, sizeof(can_frame_t));
    s_ring_lock = xSemaphoreCreateMutex();
    s_obd_lock = xSemaphoreCreateMutex();
    s_query_lock = xSemaphoreCreateMutex();
    s_query_done = xSemaphoreCreateBinary();
    if (s_tx_queue == NULL || s_ring_lock == NULL || s_obd_lock == NULL ||
        s_query_lock == NULL || s_query_done == NULL) {
        ESP_LOGE(TAG, "failed to allocate CAN queues/locks");
        return ESP_ERR_NO_MEM;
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
    general.tx_queue_len = CAN_BUS_TX_QUEUE_LEN;
    general.rx_queue_len = 32;
    /* Baud from the NVS "cfg" override (set via POST /api/can); with an
     * empty/missing NVS this is the 500 kbit/s sdkconfig-equivalent default,
     * so boot behaviour is unchanged. Any read failure falls back to 500. */
    uint32_t baud_kbps = app_cfg_can_baud_kbps();
    twai_timing_config_t timing = can_timing_for_baud(baud_kbps);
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

    s_initialized = true;
    ESP_LOGI(TAG, "CAN %lu kbit/s ready: TX=GPIO%d RX=GPIO%d STB=GPIO%d",
             (unsigned long)baud_kbps, IBMU_CAN_TX_GPIO, IBMU_CAN_RX_GPIO,
             IBMU_CAN_STB_GPIO);
    return ESP_OK;
}

void can_bus_start(void) {
    if (!s_initialized) {
        ESP_LOGE(TAG, "can_bus_start called before can_bus_init");
        return;
    }
    xTaskCreate(can_rx_task, "can_rx", 4096, NULL, 6, NULL);
    xTaskCreate(can_tx_task, "can_tx", 3072, NULL, 6, NULL);
    xTaskCreate(can_recovery_task, "can_rec", 2048, NULL, 3, NULL);
    /* Always create it: the runtime switch can enable polling even when the
     * build-time default was 0; with 0 the task just idles. */
    xTaskCreate(can_obd_poll_task, "can_obd", 3072, NULL, 4, NULL);
}

bool can_bus_send(const can_frame_t *frame) {
    if (!s_initialized || frame == NULL || s_tx_queue == NULL) {
        return false;
    }
    if (xQueueSend(s_tx_queue, frame, 0) != pdTRUE) {
        s_tx_drops++;
        return false;
    }
    return true;
}

void can_bus_get_obd(can_obd_values_t *out) {
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (s_obd_lock == NULL) {
        return;
    }
    if (xSemaphoreTake(s_obd_lock, pdMS_TO_TICKS(10)) == pdTRUE) {
        *out = s_obd;
        xSemaphoreGive(s_obd_lock);
    }
}

void can_bus_get_status(can_bus_status_t *out) {
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    strlcpy(out->state, "UNKNOWN", sizeof(out->state));

    if (s_initialized) {
        twai_status_info_t info;
        if (twai_get_status_info(&info) == ESP_OK) {
            switch (info.state) {
                case TWAI_STATE_STOPPED:    strlcpy(out->state, "STOPPED", sizeof(out->state)); break;
                case TWAI_STATE_RUNNING:    strlcpy(out->state, "RUNNING", sizeof(out->state)); break;
                case TWAI_STATE_BUS_OFF:    strlcpy(out->state, "BUS_OFF", sizeof(out->state)); break;
                case TWAI_STATE_RECOVERING: strlcpy(out->state, "RECOVERING", sizeof(out->state)); break;
                default:                    break;
            }
            out->rx_missed = info.rx_missed_count;
            out->bus_errors = info.bus_error_count;
            out->arb_lost = info.arb_lost_count;
            out->tx_error_counter = info.tx_error_counter;
            out->rx_error_counter = info.rx_error_counter;
        }
    }

    out->rx_frames = s_rx_frames;
    out->tx_frames = s_tx_frames;
    out->tx_errors = s_tx_errors;
    out->tx_drops = s_tx_drops;
    out->obd_requests = s_obd_requests;
    out->obd_responses = s_obd_responses;
    out->obd_seen = s_obd_seen;
    out->tx_queued = s_tx_queue != NULL ? (uint32_t)uxQueueMessagesWaiting(s_tx_queue) : 0u;
}

bool can_bus_obd_query(uint8_t service, uint8_t pid, can_obd_reply_t *out, uint32_t timeout_ms) {
    if (!s_initialized || out == NULL || s_query_lock == NULL || s_query_done == NULL) {
        return false;
    }
    if (xSemaphoreTake(s_query_lock, pdMS_TO_TICKS(250)) != pdTRUE) {
        return false; /* another on-demand query is already running */
    }
    memset(out, 0, sizeof(*out));
    while (xSemaphoreTake(s_query_done, 0) == pdTRUE) { /* drop any stale signal */ }

    s_query_reply.received = false;
    s_query_reply.positive = false;
    s_query_mode = (uint8_t)(service + 0x40u);
    s_query_pid = (service == 0x01u || service == 0x09u) ? pid : 0xFFu;
    s_poll_paused = true;
    s_query_active = true;

    can_frame_t request = {0};
    request.id = OBD_REQUEST_ID;
    request.dlc = 8u;
    request.data[0] = 0x02u; /* count byte: mode (+ PID) follow, matches the poller */
    request.data[1] = service;
    if (service == 0x01u || service == 0x09u) {
        request.data[2] = pid;
    }
    bool sent = can_bus_send(&request);
    if (sent) {
        s_obd_requests++;
    }

    bool got = false;
    if (sent) {
        got = (xSemaphoreTake(s_query_done, pdMS_TO_TICKS(timeout_ms)) == pdTRUE);
    }
    s_query_active = false;
    s_poll_paused = false;

    if (got) {
        *out = s_query_reply;
    }
    xSemaphoreGive(s_query_lock);
    return sent && got && out->received;
}

uint32_t can_bus_latest_seq(void) {
    if (s_ring_lock == NULL || xSemaphoreTake(s_ring_lock, pdMS_TO_TICKS(10)) != pdTRUE) {
        return 0;
    }
    uint32_t seq = s_next_seq - 1u;
    xSemaphoreGive(s_ring_lock);
    return seq;
}

size_t can_bus_get_frames(uint32_t after_seq, can_frame_t *out, size_t max_frames) {
    if (out == NULL || max_frames == 0 || s_ring_lock == NULL) {
        return 0;
    }
    if (xSemaphoreTake(s_ring_lock, pdMS_TO_TICKS(10)) != pdTRUE) {
        return 0;
    }

    size_t copied = 0;
    size_t start = (s_ring_head + CAN_BUS_RING_SIZE - s_ring_count) % CAN_BUS_RING_SIZE;
    for (size_t i = 0; i < s_ring_count && copied < max_frames; ++i) {
        const can_frame_t *frame = &s_ring[(start + i) % CAN_BUS_RING_SIZE];
        if (frame->seq > after_seq) {
            out[copied++] = *frame;
        }
    }
    xSemaphoreGive(s_ring_lock);
    return copied;
}

static int hex_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static void set_error(char *err, size_t err_size, const char *message) {
    if (err != NULL && err_size > 0) {
        strlcpy(err, message, err_size);
    }
}

bool can_frame_parse(const char *text, can_frame_t *out, char *err, size_t err_size) {
    if (text == NULL || out == NULL) {
        set_error(err, err_size, "missing frame");
        return false;
    }

    const char *s = text;
    while (isspace((unsigned char)*s)) {
        s++;
    }
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        len--;
    }
    if (len == 0 || len >= 64u) {
        set_error(err, err_size, "empty or too long");
        return false;
    }
    char line[64];
    memcpy(line, s, len);
    line[len] = '\0';

    char *hash = strchr(line, '#');
    if (hash == NULL) {
        set_error(err, err_size, "expected ID#DATA");
        return false;
    }
    *hash = '\0';
    const char *data_text = hash + 1;
    size_t id_len = strlen(line);
    if (id_len != 3u && id_len != 8u) {
        set_error(err, err_size, "ID must be 3 (standard) or 8 (extended) hex digits");
        return false;
    }
    for (size_t i = 0; i < id_len; ++i) {
        if (hex_digit(line[i]) < 0) {
            set_error(err, err_size, "ID is not hexadecimal");
            return false;
        }
    }

    memset(out, 0, sizeof(*out));
    out->id = (uint32_t)strtoul(line, NULL, 16);
    out->ext = id_len == 8u;
    if ((!out->ext && out->id > 0x7FFu) || (out->ext && out->id > 0x1FFFFFFFu)) {
        set_error(err, err_size, "ID out of range");
        return false;
    }

    if (strcmp(data_text, "R") == 0 || strcmp(data_text, "r") == 0) {
        out->rtr = true;
        out->dlc = 0;
        return true;
    }

    size_t data_len = strlen(data_text);
    if (data_len > 16u || (data_len & 1u) != 0u) {
        set_error(err, err_size, "DATA must be 0-8 bytes of hex pairs");
        return false;
    }
    out->dlc = (uint8_t)(data_len / 2u);
    for (size_t i = 0; i < out->dlc; ++i) {
        int hi = hex_digit(data_text[i * 2u]);
        int lo = hex_digit(data_text[i * 2u + 1u]);
        if (hi < 0 || lo < 0) {
            set_error(err, err_size, "DATA is not hexadecimal");
            return false;
        }
        out->data[i] = (uint8_t)((hi << 4) | lo);
    }
    return true;
}

void can_frame_format(const can_frame_t *frame, char *out, size_t out_size) {
    if (frame == NULL || out == NULL || out_size == 0) {
        return;
    }
    int n = snprintf(out, out_size, "%0*lX#", frame->ext ? 8 : 3, (unsigned long)frame->id);
    if (n < 0 || (size_t)n >= out_size) {
        out[0] = '\0';
        return;
    }
    if (frame->rtr) {
        if ((size_t)n + 1u < out_size) {
            out[n++] = 'R';
            out[n] = '\0';
        }
        return;
    }
    for (uint8_t i = 0; i < frame->dlc && i < 8u; ++i) {
        int written = snprintf(out + n, out_size - (size_t)n, "%02X", frame->data[i]);
        if (written < 0 || (size_t)written >= out_size - (size_t)n) {
            out[n] = '\0';
            return;
        }
        n += written;
    }
}

/* ---- OBD reply shaping helpers (shared by the HTTP and MQTT layers) ------ */

void can_bytes_to_hex(const uint8_t *data, uint8_t len, char *out, size_t cap) {
    size_t j = 0;
    if (out == NULL || cap == 0) {
        return;
    }
    out[0] = '\0';
    if (data == NULL) {
        return;
    }
    for (uint8_t i = 0; i < len && j + 3u < cap; ++i) {
        j += (size_t)snprintf(out + j, cap - j, "%s%02X", i ? " " : "", data[i]);
    }
}

bool can_decode_pid(uint8_t pid, const uint8_t *d, uint8_t len, float *value, const char **unit) {
    if (d == NULL || len == 0 || value == NULL || unit == NULL) {
        return false;
    }
    uint16_t ab = len >= 2 ? (uint16_t)(((uint16_t)d[0] << 8) | d[1]) : d[0];
    switch (pid) {
        case 0x04: *value = d[0] * 100.0f / 255.0f; *unit = "%";     return true; /* engine load */
        case 0x05: *value = (float)d[0] - 40.0f;    *unit = "C";     return true; /* coolant temp */
        case 0x0C: *value = ab / 4.0f;              *unit = "rpm";   return true;
        case 0x0D: *value = (float)d[0];            *unit = "km/h";  return true;
        case 0x0F: *value = (float)d[0] - 40.0f;    *unit = "C";     return true; /* intake temp */
        case 0x10: *value = ab / 100.0f;            *unit = "g/s";   return true; /* MAF */
        case 0x11: *value = d[0] * 100.0f / 255.0f; *unit = "%";     return true; /* throttle */
        case 0x2F: *value = d[0] * 100.0f / 255.0f; *unit = "%";     return true; /* fuel level */
        case 0x31: *value = (float)ab;              *unit = "km";    return true; /* distance w/ MIL on */
        case 0x42: *value = ab / 1000.0f;           *unit = "V";     return true; /* control module V */
        case 0x5E: *value = ab / 20.0f;             *unit = "L/h";   return true; /* engine fuel rate */
        default:   return false;
    }
}

void can_format_dtc(uint8_t hi, uint8_t lo, char *out, size_t cap) {
    static const char letters[] = "PCBU";
    if (out == NULL || cap == 0) {
        return;
    }
    snprintf(out, cap, "%c%1X%1X%1X%1X",
             letters[(hi >> 6) & 0x03u],
             (hi >> 4) & 0x03u, hi & 0x0Fu, (lo >> 4) & 0x0Fu, lo & 0x0Fu);
}

bool can_bus_get_vin(char out[18], uint32_t timeout_ms) {
    if (!s_initialized || out == NULL) {
        return false;
    }
    out[0] = '\0';

    /* OBD service 09 PID 02 (VIN). The request is a single OBD frame on
     * 0x7DF; the 17-character VIN comes back as an ISO-TP multi-frame reply
     * from 0x7E8: payload [0x49, 0x02, <count>, VIN ASCII x17]. */
    const uint8_t request[] = {0x02u, 0x09u, 0x02u};
    uint8_t payload[ISOTP_RX_BUF];
    size_t payload_len = 0;

    can_bus_set_poll_paused(true); /* keep the bus quiet while reassembling */
    esp_err_t err = isotp_request(request, sizeof(request), 0x49u,
                                  payload, &payload_len, timeout_ms);
    can_bus_set_poll_paused(false);

    if (err != ESP_OK) {
        ESP_LOGW(TAG, "VIN request failed: %s", esp_err_to_name(err));
        return false;
    }
    if (payload_len == 0u) {
        return false;
    }
    if (payload[0] == 0x7Fu) { /* negative response */
        ESP_LOGW(TAG, "VIN request answered negatively (NRC 0x%02X)",
                 payload_len >= 3u ? payload[2] : 0u);
        return false;
    }
    if (payload[0] != 0x49u || payload[1] != 0x02u || payload_len < 3u + 17u) {
        ESP_LOGW(TAG, "unexpected VIN reply (%u bytes)", (unsigned)payload_len);
        return false;
    }

    memcpy(out, &payload[3], 17);
    out[17] = '\0';
    ESP_LOGI(TAG, "VIN read: %s", out);
    return true;
}

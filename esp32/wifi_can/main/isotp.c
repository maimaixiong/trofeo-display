#include "isotp.h"

#include "can_bus.h"

#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "isotp";

/* ISO-TP transaction state. s_iso_lock serialises concurrent transactions;
 * the receive hook runs in the CAN RX task and only touches the reassembly
 * state while a transaction is armed. */
static SemaphoreHandle_t s_iso_lock; /* one transaction at a time */
static SemaphoreHandle_t s_rx_done;  /* signalled when a reply is complete */

static volatile bool s_armed;         /* a transaction awaits its reply */
static uint8_t s_expect_first;        /* expected first payload byte */
static uint8_t s_rx_buf[ISOTP_RX_BUF]; /* reassembled payload */
static volatile size_t s_rx_len;      /* bytes reassembled so far */
static size_t s_rx_expected;          /* total payload length (multi-frame) */
static volatile bool s_rx_mf_active;  /* reassembling a multi-frame reply */
static volatile uint8_t s_rx_next_sn; /* expected consecutive-frame SN */
static volatile uint32_t s_rx_resp_id; /* ID of the ECU that replied */

/* CAN receive hook: reassemble single- and multi-frame ISO-TP replies from
 * any ECU in ISOTP_ADDR_RESP..ISOTP_ADDR_RESP_LAST. Inactive unless a
 * transaction is armed. */
static void isotp_rx_hook(const can_frame_t *frame) {
    if (!s_armed || frame == NULL) {
        return;
    }
    if (frame->ext || frame->rtr ||
        frame->id < ISOTP_ADDR_RESP || frame->id > ISOTP_ADDR_RESP_LAST) {
        return;
    }
    if (frame->dlc < 1u) {
        return;
    }

    uint8_t pci = (uint8_t)(frame->data[0] >> 4);

    if (s_rx_mf_active) {
        /* Mid-reassembly: only consecutive frames (PCI 0x2) from the ECU that
         * sent the first frame are valid. */
        if (frame->id != s_rx_resp_id || pci != 0x2u) {
            return;
        }
        uint8_t sn = (uint8_t)(frame->data[0] & 0x0Fu);
        if (sn != s_rx_next_sn) {
            ESP_LOGW(TAG, "CF sequence error (got %u, want %u); aborting",
                     (unsigned)sn, (unsigned)s_rx_next_sn);
            s_rx_mf_active = false;
            s_armed = false; /* let the waiter time out */
            return;
        }
        s_rx_next_sn ^= 1u; /* sequence number toggles 1 <-> 0 */
        size_t chunk = (size_t)(frame->dlc - 1u);
        if (s_rx_len + chunk > s_rx_expected) {
            chunk = s_rx_expected - s_rx_len;
        }
        memcpy(&s_rx_buf[s_rx_len], &frame->data[1], chunk);
        s_rx_len += chunk;
        if (s_rx_len >= s_rx_expected) {
            s_rx_mf_active = false;
            s_armed = false;
            if (s_rx_done != NULL) {
                xSemaphoreGive(s_rx_done);
            }
        }
        return;
    }

    switch (pci) {
        case 0x0u: { /* single frame: [0x0N, payload...] */
            uint8_t len = (uint8_t)(frame->data[0] & 0x0Fu);
            if (len == 0u || (size_t)len + 1u > frame->dlc) {
                return;
            }
            uint8_t first = frame->data[1];
            if (first != s_expect_first && first != 0x7Fu) {
                return; /* unrelated single frame (e.g. an OBD poll reply) */
            }
            s_rx_resp_id = frame->id;
            size_t n = len;
            if (n > ISOTP_RX_BUF) {
                n = ISOTP_RX_BUF;
            }
            memcpy(s_rx_buf, &frame->data[1], n);
            s_rx_len = n;
            s_armed = false;
            if (s_rx_done != NULL) {
                xSemaphoreGive(s_rx_done);
            }
            break;
        }
        case 0x1u: { /* first frame: [0x1N, len_lo, payload...] */
            if (frame->dlc < 3u) {
                return;
            }
            uint16_t total = (uint16_t)(((uint16_t)(frame->data[0] & 0x0Fu) << 8)
                                        | frame->data[1]);
            if (total == 0u || total > ISOTP_RX_BUF) {
                return;
            }
            uint8_t first = frame->data[2];
            if (first != s_expect_first && first != 0x7Fu) {
                return;
            }
            s_rx_expected = total;
            s_rx_len = 0;
            s_rx_resp_id = frame->id;
            size_t ff_payload = (size_t)(frame->dlc - 2u);
            if (ff_payload > total) {
                ff_payload = total;
            }
            memcpy(s_rx_buf, &frame->data[2], ff_payload);
            s_rx_len = ff_payload;
            s_rx_next_sn = 1u;

            /* Answer with flow control [0x3N, BS, STmin] to the replying
             * ECU's physical request address (0x7E0 for a 0x7E8 reply,
             * 0x7E2 for 0x7EA, ...). Sending it to the functional 0x7DF is
             * ignored by real ECUs (ISO 15765-4 requires physical flow
             * control), which made VIN/UDS multi-frame replies time out on a
             * real vehicle. */
            can_frame_t fc = {0};
            fc.id = ISOTP_ADDR_RESP_PHYS(frame->id);
            fc.dlc = 8u;
            fc.data[0] = 0x30u; /* FC, block size 0 = no limit */
            fc.data[1] = 0x00u; /* STmin = 0 ms */
            fc.data[2] = 0x00u;
            can_bus_send(&fc);

            if (s_rx_len >= s_rx_expected) {
                s_rx_mf_active = false;
                s_armed = false;
                if (s_rx_done != NULL) {
                    xSemaphoreGive(s_rx_done);
                }
            } else {
                s_rx_mf_active = true;
            }
            break;
        }
        case 0x3u: /* flow control: only relevant when transmitting; ignore */
        default:
            break;
    }
}

esp_err_t isotp_init(void) {
    if (s_iso_lock != NULL) {
        return ESP_OK; /* already initialised */
    }
    s_iso_lock = xSemaphoreCreateMutex();
    s_rx_done = xSemaphoreCreateBinary();
    if (s_iso_lock == NULL || s_rx_done == NULL) {
        ESP_LOGE(TAG, "failed to allocate ISO-TP semaphores");
        return ESP_ERR_NO_MEM;
    }
    can_bus_set_rx_hook(isotp_rx_hook);
    ESP_LOGI(TAG, "ISO-TP ready (req=0x%03X resp=0x%03X..0x%03X)",
             (unsigned)ISOTP_ADDR_REQ, (unsigned)ISOTP_ADDR_RESP,
             (unsigned)ISOTP_ADDR_RESP_LAST);
    return ESP_OK;
}

bool isotp_is_busy(void) {
    return s_armed;
}

esp_err_t isotp_request(const uint8_t *request, size_t request_len,
                        uint8_t expected_first, uint8_t *out,
                        size_t *out_len, uint32_t timeout_ms) {
    if (s_iso_lock == NULL || s_rx_done == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    if (request == NULL || out == NULL || out_len == NULL ||
        request_len == 0u || request_len > 8u) {
        /* Requests are single OBD/UDS frames; multi-frame TX is not needed
         * for the current service set (and not implemented). */
        return ESP_ERR_INVALID_ARG;
    }
    if (xSemaphoreTake(s_iso_lock, pdMS_TO_TICKS(500)) != pdTRUE) {
        return ESP_ERR_TIMEOUT; /* another transaction owns the bus */
    }

    /* Reset leftover state and arm the receiver before transmitting so a fast
     * reply cannot slip in between. */
    s_rx_len = 0;
    s_rx_expected = 0;
    s_rx_mf_active = false;
    s_rx_next_sn = 1;
    s_rx_resp_id = 0;
    s_expect_first = expected_first;
    while (xSemaphoreTake(s_rx_done, 0) == pdTRUE) { /* drop stale signal */ }
    s_armed = true;

    can_frame_t req = {0};
    req.id = ISOTP_ADDR_REQ;
    req.dlc = 8u;
    memcpy(req.data, request, request_len); /* remainder stays zero-padded */
    bool sent = can_bus_send(&req);

    bool received = false;
    if (sent) {
        received =
            (xSemaphoreTake(s_rx_done, pdMS_TO_TICKS(timeout_ms)) == pdTRUE);
    }

    s_armed = false;
    s_rx_mf_active = false;

    esp_err_t result;
    if (sent && received) {
        *out_len = s_rx_len;
        memcpy(out, s_rx_buf, s_rx_len);
        result = ESP_OK;
    } else {
        result = sent ? ESP_ERR_TIMEOUT : ESP_FAIL;
    }

    xSemaphoreGive(s_iso_lock);
    return result;
}

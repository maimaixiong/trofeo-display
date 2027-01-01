#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

/* ISO 15765-2 (ISO-TP) transport layer with the standard 11-bit OBD-II
 * addressing: requests are broadcast on ISOTP_ADDR_REQ (0x7DF); any ECU in
 * ISOTP_ADDR_RESP..ISOTP_ADDR_RESP_LAST (0x7E8..0x7EF) may answer. */
#define ISOTP_ADDR_REQ       0x7DFu
#define ISOTP_ADDR_RESP      0x7E8u
#define ISOTP_ADDR_RESP_LAST 0x7EFu

/* Physical request address for the ECU that answers on *resp*: ISO 15765-4
 * maps tester->ECU 0x7E0..0x7E7 to ECU->tester 0x7E8..0x7EF, so a multi-frame
 * reply's flow control must go to resp - 8, NOT to the functional 0x7DF
 * (real ECUs ignore functional flow control). */
#define ISOTP_ADDR_RESP_PHYS(resp) ((uint32_t)((resp) - 8u))

/* Largest payload this layer assembles/reassembles (bench replies are small). */
#define ISOTP_RX_BUF 64u

/* Create the semaphores and install the CAN receive hook. Call once after
 * can_bus_init()/can_bus_start(). */
esp_err_t isotp_init(void);

/* True while a request/reply transaction owns the ISO-TP layer. */
bool isotp_is_busy(void);

/* Send request to ISOTP_ADDR_REQ and wait for the complete reply from any ECU
 * in ISOTP_ADDR_RESP..ISOTP_ADDR_RESP_LAST (0x7E8..0x7EF). Flow control is
 * sent to the replying ECU's physical address (resp - 8). expected_first is
 * the first payload byte of the expected positive reply (0x49 for OBD mode 09,
 * 0x62/0x67 for UDS positives); a 0x7F negative response is always accepted.
 * Single-frame and multi-frame (FF/FC/CF) replies are both handled. out must
 * be able to hold ISOTP_RX_BUF bytes. Returns ESP_OK, ESP_ERR_TIMEOUT or
 * ESP_FAIL. */
esp_err_t isotp_request(const uint8_t *request, size_t request_len,
                        uint8_t expected_first, uint8_t *out,
                        size_t *out_len, uint32_t timeout_ms);

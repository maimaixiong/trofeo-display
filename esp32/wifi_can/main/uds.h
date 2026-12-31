#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

/* UDS (ISO 14229) client services layered on top of ISO-TP. Requests are sent
 * to ISOTP_ADDR_REQ and replies reassembled from ISOTP_ADDR_RESP by the
 * isotp layer. */

#define UDS_MAX_RESPONSE 64u
#define UDS_MAX_KEY_LEN  16u /* key buffer for the (stubbed) security algorithm */

/* Result of one UDS request/reply exchange. */
typedef struct {
    bool received;    /* a reply arrived before the timeout */
    bool positive;    /* positive response; false = negative (0x7F) or none */
    uint8_t service;  /* reply service byte: 0x62/0x67... or 0x7F if negative */
    uint8_t neg_code; /* SAE J1979 response code when negative */
    uint8_t data[UDS_MAX_RESPONSE]; /* payload after the reply service byte */
    size_t data_len;
} uds_result_t;

/* ReadDataByIdentifier (0x22). On success out->data holds the identifier's
 * bytes (the 0x62 response service and DID are stripped). */
esp_err_t uds_read_data_by_identifier(uint16_t did, uds_result_t *out,
                                      uint32_t timeout_ms);

/* SecurityAccess (0x27): requestSeed then sendKey at the given level. The
 * seed->key derivation is a STUB (see uds.c). On success out->positive is true
 * once the (stub) key was accepted. */
esp_err_t uds_security_access(uint8_t level, uds_result_t *out,
                              uint32_t timeout_ms);

/* One generic UDS request/response exchange over ISO-TP. request is the raw
 * UDS request bytes (e.g. {0x22, 0xF1, 0x90}); expected_first is the first
 * payload byte of the expected positive reply. */
esp_err_t uds_request(const uint8_t *request, size_t request_len,
                      uint8_t expected_first, uds_result_t *out,
                      uint32_t timeout_ms);
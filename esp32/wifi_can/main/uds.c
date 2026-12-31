#include "uds.h"

#include "isotp.h"

#include <string.h>

#include "esp_log.h"

static const char *TAG = "uds";

/* TODO: replace with the target vehicle's manufacturer security algorithm.
 * The SecurityAccess protocol structure below is complete; only this
 * seed->key derivation is stubbed (it returns a zero key of the seed length). */
static esp_err_t udsec_derive_key(uint8_t level, const uint8_t *seed,
                                  size_t seed_len, uint8_t *key,
                                  size_t *key_len) {
    (void)level;
    (void)seed;
    if (key == NULL || key_len == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    *key_len = seed_len;
    memset(key, 0, seed_len);
    return ESP_OK;
}

esp_err_t uds_request(const uint8_t *request, size_t request_len,
                      uint8_t expected_first, uds_result_t *out,
                      uint32_t timeout_ms) {
    if (request == NULL || out == NULL || request_len == 0u) {
        return ESP_ERR_INVALID_ARG;
    }
    memset(out, 0, sizeof(*out));

    uint8_t payload[ISOTP_RX_BUF];
    size_t payload_len = 0;
    esp_err_t err = isotp_request(request, request_len, expected_first,
                                  payload, &payload_len, timeout_ms);
    if (err != ESP_OK) {
        return err;
    }

    out->received = true;
    out->service = payload[0];
    if (payload[0] == 0x7Fu) { /* negative response: [0x7F, svc, NRC] */
        out->positive = false;
        out->neg_code = payload_len >= 3u ? payload[2] : 0u;
        ESP_LOGI(TAG, "UDS negative response: NRC 0x%02X", out->neg_code);
        return ESP_OK;
    }
    if (payload[0] != expected_first) {
        ESP_LOGW(TAG, "unexpected UDS reply byte 0x%02X (expected 0x%02X)",
                 payload[0], expected_first);
        return ESP_ERR_INVALID_RESPONSE;
    }

    out->positive = true;
    out->data_len = payload_len - 1u; /* strip the reply service byte */
    if (out->data_len > UDS_MAX_RESPONSE) {
        out->data_len = UDS_MAX_RESPONSE;
    }
    memcpy(out->data, &payload[1], out->data_len);
    return ESP_OK;
}

esp_err_t uds_read_data_by_identifier(uint16_t did, uds_result_t *out,
                                      uint32_t timeout_ms) {
    if (out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    uint8_t request[] = {0x22u, (uint8_t)(did >> 8), (uint8_t)(did & 0xFFu)};
    esp_err_t err = uds_request(request, sizeof(request), 0x62u, out,
                                timeout_ms);
    if (err == ESP_OK && out->positive && out->data_len >= 2u) {
        /* Positive reply payload is [did_hi, did_lo, data...]; strip the DID
         * so out->data holds just the identifier's bytes. */
        size_t remaining = out->data_len - 2u;
        memmove(out->data, &out->data[2], remaining);
        out->data_len = remaining;
    } else if (err == ESP_OK && out->positive) {
        out->data_len = 0;
    }
    return err;
}

esp_err_t uds_security_access(uint8_t level, uds_result_t *out,
                              uint32_t timeout_ms) {
    if (out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    memset(out, 0, sizeof(*out));

    /* 1) requestSeed: [0x27, level] -> [0x67, level, seed...] */
    uint8_t seed_request[] = {0x27u, level};
    uds_result_t seed;
    esp_err_t err = uds_request(seed_request, sizeof(seed_request), 0x67u,
                                &seed, timeout_ms);
    if (err != ESP_OK) {
        return err;
    }
    if (!seed.positive) {
        *out = seed; /* negative response (e.g. level not supported) */
        return ESP_OK;
    }
    if (seed.data_len < 2u) {
        ESP_LOGW(TAG, "seed reply too short (%u bytes)",
                 (unsigned)seed.data_len);
        return ESP_ERR_INVALID_RESPONSE;
    }

    /* seed.data is [level, seed...] after uds_request stripped the 0x67. */
    const uint8_t *seed_bytes = &seed.data[1];
    size_t seed_len = seed.data_len - 1u;

    /* 2) derive the key from the seed (stubbed algorithm). */
    uint8_t key[UDS_MAX_KEY_LEN];
    size_t key_len = 0;
    if (seed_len > sizeof(key)) {
        ESP_LOGW(TAG, "seed of %u bytes exceeds the key buffer",
                 (unsigned)seed_len);
        return ESP_ERR_INVALID_SIZE;
    }
    err = udsec_derive_key(level, seed_bytes, seed_len, key, &key_len);
    if (err != ESP_OK) {
        return err;
    }
    if (2u + key_len > 8u) {
        /* sendKey would need ISO-TP multi-frame TX, which is not implemented;
         * the stub key is short so this never trips today. */
        ESP_LOGW(TAG, "sendKey request (%u bytes) exceeds single-frame limit",
                 (unsigned)(2u + key_len));
        return ESP_ERR_INVALID_SIZE;
    }

    /* 3) sendKey: [0x27, level+1, key...] -> [0x67, level+1] */
    uint8_t key_request[2u + UDS_MAX_KEY_LEN];
    key_request[0] = 0x27u;
    key_request[1] = (uint8_t)(level + 1u);
    memcpy(&key_request[2], key, key_len);
    err = uds_request(key_request, 2u + key_len, 0x67u, out, timeout_ms);
    if (err == ESP_OK && out->positive) {
        ESP_LOGI(TAG, "security access level 0x%02X unlocked", level);
    }
    return err;
}
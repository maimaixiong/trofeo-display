#include "mqtt.h"

#include "app_cfg.h"
#include "can_bus.h"
#include "uds.h"
#include "wifi.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "mqtt_client.h"
#include "sdkconfig.h"

#if CONFIG_WIFI_CAN_MQTT_ENABLED

static const char *TAG = "mqtt";

#define MQTT_TOPIC_CAP 192 /* prefix + "/can/rx" must fit comfortably */

static esp_mqtt_client_handle_t s_client;
static volatile bool s_connected;

/* Topic prefix "<base_topic>/<device_id>"; built once in mqtt_start(). The
 * esp-mqtt client keeps pointers into the config, so every string the client
 * may reference lives in static storage. */
static char s_prefix[MQTT_TOPIC_CAP];
static char s_uri[160];
static char s_lwt_topic[MQTT_TOPIC_CAP + 8];
static char s_client_id[64];

/* ---- on-demand OBD/UDS diagnostics ----------------------------------------
 * Request topics are dispatched from the MQTT event handler into a small
 * queue; a dedicated worker task runs the blocking (self-timing) OBD/UDS
 * calls and publishes the JSON response, so neither the event loop nor the
 * periodic status/CAN-stream task is ever starved. */

#define MQTT_DIAG_QUEUE_LEN   4u
#define MQTT_DIAG_PAYLOAD_CAP 128u

typedef enum {
    DIAG_OBD = 0,        /* <prefix>/obd/req          -> <prefix>/obd/resp */
    DIAG_DTC_READ,       /* <prefix>/dtc/req          -> <prefix>/dtc/resp */
    DIAG_DTC_CLEAR,      /* <prefix>/dtc/clear        -> <prefix>/dtc/clear/resp */
    DIAG_VIN,            /* <prefix>/vin/req          -> <prefix>/vin/resp */
    DIAG_UDS_DID,        /* <prefix>/uds/did/req      -> <prefix>/uds/did/resp */
    DIAG_UDS_SECURITY,   /* <prefix>/uds/security/req -> <prefix>/uds/security/resp */
    DIAG_OBD_POLL,       /* <prefix>/obd/poll/req     -> <prefix>/obd/poll/resp */
    DIAG_OP_COUNT,
} mqtt_diag_op_t;

typedef struct {
    mqtt_diag_op_t op;
    char payload[MQTT_DIAG_PAYLOAD_CAP];
} mqtt_diag_req_t;

static QueueHandle_t s_diag_queue;

/* Request/response topic suffixes, indexed by mqtt_diag_op_t. */
static const char *const s_diag_req_topics[DIAG_OP_COUNT] = {
    [DIAG_OBD]          = "/obd/req",
    [DIAG_DTC_READ]     = "/dtc/req",
    [DIAG_DTC_CLEAR]    = "/dtc/clear",
    [DIAG_VIN]          = "/vin/req",
    [DIAG_UDS_DID]      = "/uds/did/req",
    [DIAG_UDS_SECURITY] = "/uds/security/req",
    [DIAG_OBD_POLL]     = "/obd/poll/req",
};
static const char *const s_diag_resp_topics[DIAG_OP_COUNT] = {
    [DIAG_OBD]          = "/obd/resp",
    [DIAG_DTC_READ]     = "/dtc/resp",
    [DIAG_DTC_CLEAR]    = "/dtc/clear/resp",
    [DIAG_VIN]          = "/vin/resp",
    [DIAG_UDS_DID]      = "/uds/did/resp",
    [DIAG_UDS_SECURITY] = "/uds/security/resp",
    [DIAG_OBD_POLL]     = "/obd/poll/resp",
};

/* Station hostname, used as the device-id / client-id fallback. Only defined
 * in STA mode, so guard the reference to keep AP-mode builds working. */
static const char *mqtt_hostname(void) {
#ifdef CONFIG_WIFI_CAN_HOSTNAME
    return CONFIG_WIFI_CAN_HOSTNAME;
#else
    return "";
#endif
}

/* Build "<base_topic>/<device_id>" from the already-resolved values returned
 * by app_cfg_mqtt_load() (NVS override over sdkconfig; both are guaranteed
 * non-empty by that resolver, but defend anyway). */
static void mqtt_build_prefix(const char *base_topic, const char *device) {
    if (base_topic == NULL || base_topic[0] == '\0') {
        base_topic = "myobd";
    }
    if (device == NULL || device[0] == '\0') {
        device = mqtt_hostname();
    }
    if (device == NULL || device[0] == '\0') {
        device = "myobd";
    }
    snprintf(s_prefix, sizeof(s_prefix), "%s/%s", base_topic, device);
}

/* True when the event topic equals <prefix><suffix>. */
static bool mqtt_topic_is(const char *topic, int topic_len, const char *suffix) {
    if (topic == NULL || topic_len < 0) {
        return false;
    }
    size_t plen = strlen(s_prefix);
    size_t slen = strlen(suffix);
    return (size_t)topic_len == plen + slen &&
           memcmp(topic, s_prefix, plen) == 0 &&
           memcmp(topic + plen, suffix, slen) == 0;
}

/* Extract "key":"value" from one small flat JSON object. Defensive: fails on
 * malformed input and never writes past cap-1 bytes. */
static bool json_find_string(const char *json, const char *key, char *out, size_t cap) {
    if (json == NULL || key == NULL || out == NULL || cap == 0) {
        return false;
    }
    out[0] = '\0';
    char pattern[24];
    int n = snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    if (n <= 0 || (size_t)n >= sizeof(pattern)) {
        return false; /* key name too long to search for */
    }
    const char *p = strstr(json, pattern);
    if (p == NULL) {
        return false;
    }
    p += (size_t)n;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p != ':') {
        return false;
    }
    p++;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p != '"') {
        return false;
    }
    p++;
    size_t j = 0;
    bool closed = false;
    while (*p != '\0' && j + 1u < cap) {
        if (*p == '"') {
            closed = true;
            break;
        }
        if (*p == '\\' && p[1] != '\0') {
            p++; /* copy the escaped character verbatim */
        }
        out[j++] = *p++;
    }
    out[j] = '\0';
    return closed;
}

/* Extract the numeric value of "key" (3 or "3"); parsed as hex like web.c. */
static bool json_find_number(const char *json, const char *key, uint32_t *out) {
    if (json == NULL || key == NULL || out == NULL) {
        return false;
    }
    char pattern[24];
    int n = snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    if (n <= 0 || (size_t)n >= sizeof(pattern)) {
        return false;
    }
    const char *p = strstr(json, pattern);
    if (p == NULL) {
        return false;
    }
    p += (size_t)n;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p != ':') {
        return false;
    }
    p++;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p == '"') {
        p++; /* tolerate {"level":"3"} as well as {"level":3} */
    }
    char *end = NULL;
    unsigned long value = strtoul(p, &end, 16);
    if (end == p) {
        return false;
    }
    *out = (uint32_t)value;
    return true;
}

/* Extract a JSON boolean: "key":true|false (or the quoted "true"/"false"). */
static bool json_find_bool(const char *json, const char *key, bool *out) {
    if (json == NULL || key == NULL || out == NULL) {
        return false;
    }
    char pattern[24];
    int n = snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    if (n <= 0 || (size_t)n >= sizeof(pattern)) {
        return false;
    }
    const char *p = strstr(json, pattern);
    if (p == NULL) {
        return false;
    }
    p += (size_t)n;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p != ':') {
        return false;
    }
    p++;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p == '"') {
        p++;
    }
    if (strncmp(p, "true", 4) == 0) {
        *out = true;
        return true;
    }
    if (strncmp(p, "false", 5) == 0) {
        *out = false;
        return true;
    }
    return false;
}

/* Extract a decimal integer: "key":200 (or the quoted "200"). */
static bool json_find_dec(const char *json, const char *key, uint32_t *out) {
    if (json == NULL || key == NULL || out == NULL) {
        return false;
    }
    char pattern[24];
    int n = snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    if (n <= 0 || (size_t)n >= sizeof(pattern)) {
        return false;
    }
    const char *p = strstr(json, pattern);
    if (p == NULL) {
        return false;
    }
    p += (size_t)n;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p != ':') {
        return false;
    }
    p++;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p == '"') {
        p++;
    }
    char *end = NULL;
    unsigned long value = strtoul(p, &end, 10);
    if (end == p) {
        return false;
    }
    *out = (uint32_t)value;
    return true;
}

/* Strict hex parser: 1..max_digits hex digits and nothing else. Used for the
 * service/pid/did values in the diagnostics request payloads. */
static bool parse_hex_u32(const char *s, uint8_t max_digits, uint32_t *out) {
    if (s == NULL || out == NULL) {
        return false;
    }
    uint32_t value = 0;
    uint8_t n = 0;
    for (; s[n] != '\0' && n < max_digits; ++n) {
        unsigned digit;
        char c = s[n];
        if (c >= '0' && c <= '9') {
            digit = (unsigned)(c - '0');
        } else if (c >= 'a' && c <= 'f') {
            digit = (unsigned)(c - 'a' + 10u);
        } else if (c >= 'A' && c <= 'F') {
            digit = (unsigned)(c - 'A' + 10u);
        } else {
            return false;
        }
        value = (value << 4) | digit;
    }
    if (n == 0 || s[n] != '\0') {
        return false; /* empty or trailing garbage */
    }
    *out = value;
    return true;
}

static void json_escape(const char *src, char *dst, size_t cap) {
    if (dst == NULL || cap == 0) {
        return;
    }
    size_t j = 0;
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    for (; *src != '\0' && j + 1u < cap; ++src) {
        unsigned char c = (unsigned char)*src;
        if (c == '"' || c == '\\') {
            if (j + 2u >= cap) {
                break;
            }
            dst[j++] = '\\';
            dst[j++] = (char)c;
        } else if (c < 0x20u) {
            if (j + 6u >= cap) {
                break;
            }
            j += (size_t)snprintf(dst + j, cap - j, "\\u%04x", c);
        } else {
            dst[j++] = (char)c;
        }
    }
    dst[j] = '\0';
}

static bool append_format(char *buf, size_t cap, size_t *offset, const char *fmt, ...) {
    if (*offset >= cap) {
        return false;
    }
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf + *offset, cap - *offset, fmt, args);
    va_end(args);
    if (n < 0 || (size_t)n >= cap - *offset) {
        return false;
    }
    *offset += (size_t)n;
    return true;
}

/* Publish one diagnostics JSON response (qos 1, not retained). */
static void mqtt_publish_diag(mqtt_diag_op_t op, const char *json) {
    if (s_client == NULL || !s_connected || json == NULL) {
        return;
    }
    char topic[MQTT_TOPIC_CAP + 24]; /* "/uds/security/resp" is the longest */
    snprintf(topic, sizeof(topic), "%s%s", s_prefix, s_diag_resp_topics[op]);
    esp_mqtt_client_publish(s_client, topic, json, (int)strlen(json), 1, 0);
}

static void mqtt_diag_error(mqtt_diag_op_t op, const char *error) {
    char json[160];
    snprintf(json, sizeof(json), "{\"ok\":false,\"error\":\"%s\"}", error);
    mqtt_publish_diag(op, json);
}

/* P/obd/req {"service":"01","pid":"0C"} -> P/obd/resp. Mirrors /api/obd:
 * can_bus_obd_query + the shared PID decoder. */
static void mqtt_diag_obd(const char *payload) {
    char service_str[8] = {0};
    char pid_str[8] = {0};
    uint32_t service = 0x01u;
    uint32_t pid = 0;

    /* /api/obd implies service 01; tolerate a missing/empty value. */
    if (!json_find_string(payload, "service", service_str, sizeof(service_str)) ||
        service_str[0] == '\0') {
        snprintf(service_str, sizeof(service_str), "01");
    }
    if (!parse_hex_u32(service_str, 2, &service) ||
        (service != 0x01u && service != 0x03u && service != 0x04u)) {
        mqtt_diag_error(DIAG_OBD, "invalid service (expected 01, 03 or 04)");
        return;
    }
    if (service == 0x01u &&
        (!json_find_string(payload, "pid", pid_str, sizeof(pid_str)) ||
         !parse_hex_u32(pid_str, 2, &pid))) {
        mqtt_diag_error(DIAG_OBD, "missing or invalid pid (hex, e.g. pid=0C)");
        return;
    }

    can_obd_reply_t reply;
    uint32_t timeout_ms = service == 0x01u ? 600u : 900u; /* web.c timeouts */
    if (!can_bus_obd_query((uint8_t)service, (uint8_t)pid, &reply, timeout_ms)) {
        mqtt_diag_error(DIAG_OBD, "no OBD reply (timeout)");
        return;
    }
    if (!reply.positive) {
        mqtt_diag_error(DIAG_OBD, "vehicle returned a negative response");
        return;
    }

    char raw[40];
    can_bytes_to_hex(reply.data, reply.data_len, raw, sizeof(raw));
    char json[256];
    if (service != 0x01u) {
        snprintf(json, sizeof(json),
                 "{\"ok\":true,\"service\":\"%02X\",\"hex\":\"%s\"}",
                 (unsigned)service, raw);
    } else {
        float value = 0.0f;
        const char *unit = "";
        if (can_decode_pid((uint8_t)pid, reply.data, reply.data_len, &value, &unit)) {
            snprintf(json, sizeof(json),
                     "{\"ok\":true,\"service\":\"%02X\",\"pid\":\"%02X\",\"hex\":\"%s\","
                     "\"decoded\":{\"value\":%.2f,\"unit\":\"%s\"}}",
                     (unsigned)service, (unsigned)pid, raw, (double)value, unit);
        } else {
            snprintf(json, sizeof(json),
                     "{\"ok\":true,\"service\":\"%02X\",\"pid\":\"%02X\",\"hex\":\"%s\","
                     "\"decoded\":null}",
                     (unsigned)service, (unsigned)pid, raw);
        }
    }
    mqtt_publish_diag(DIAG_OBD, json);
}

/* P/dtc/req -> P/dtc/resp. Mirrors /api/dtc (OBD service 03). */
static void mqtt_diag_dtc_read(void) {
    can_obd_reply_t reply;
    if (!can_bus_obd_query(0x03, 0, &reply, 900)) {
        mqtt_diag_error(DIAG_DTC_READ, "no OBD reply (timeout)");
        return;
    }
    if (!reply.positive) {
        mqtt_diag_error(DIAG_DTC_READ, "vehicle returned a negative response");
        return;
    }
    uint8_t count = reply.b2; /* number-of-DTCs byte from the reply */
    if (count > 8u) {
        count = 8u;
    }
    char buf[512];
    size_t off = 0;
    bool ok = append_format(buf, sizeof(buf), &off,
                            "{\"ok\":true,\"count\":%u,\"dtcs\":[", (unsigned)count);
    for (uint8_t i = 0; ok && i < count; ++i) {
        uint8_t hi = (2u * i < reply.data_len) ? reply.data[2u * i] : 0u;
        uint8_t lo = (2u * i + 1u < reply.data_len) ? reply.data[2u * i + 1u] : 0u;
        char code[8];
        can_format_dtc(hi, lo, code, sizeof(code));
        ok = append_format(buf, sizeof(buf), &off, "%s\"%s\"", i ? "," : "", code);
    }
    if (!ok) {
        mqtt_diag_error(DIAG_DTC_READ, "dtc list too large");
        return;
    }
    append_format(buf, sizeof(buf), &off, "]}");
    mqtt_publish_diag(DIAG_DTC_READ, buf);
}

/* P/dtc/clear -> P/dtc/clear/resp. Mirrors /api/dtc/clear (service 04). */
static void mqtt_diag_dtc_clear(void) {
    can_obd_reply_t reply;
    if (!can_bus_obd_query(0x04, 0, &reply, 900)) {
        mqtt_diag_error(DIAG_DTC_CLEAR, "no OBD reply (timeout)");
        return;
    }
    if (!reply.positive) {
        mqtt_diag_error(DIAG_DTC_CLEAR, "vehicle returned a negative response");
        return;
    }
    mqtt_publish_diag(DIAG_DTC_CLEAR, "{\"ok\":true,\"cleared\":true}");
}

/* P/vin/req -> P/vin/resp. Mirrors /api/vin (OBD service 09 PID 02 via
 * ISO-TP, so the 17-character VIN reassembles from multi-frame replies). */
static void mqtt_diag_vin(void) {
    char vin[18];
    if (!can_bus_get_vin(vin, 2500)) {
        mqtt_diag_error(DIAG_VIN, "no VIN reply (timeout or negative response)");
        return;
    }
    char escaped[40];
    json_escape(vin, escaped, sizeof(escaped));
    char json[128];
    snprintf(json, sizeof(json), "{\"ok\":true,\"vin\":\"%s\"}", escaped);
    mqtt_publish_diag(DIAG_VIN, json);
}

/* P/uds/did/req {"did":"F190"} -> P/uds/did/resp. Mirrors /api/uds/did and
 * routes through uds.c/ISO-TP so multi-frame replies reassemble correctly. */
static void mqtt_diag_uds_did(const char *payload) {
    char did_str[8] = {0};
    uint32_t did = 0;
    if (!json_find_string(payload, "did", did_str, sizeof(did_str)) ||
        !parse_hex_u32(did_str, 4, &did) || did > 0xFFFFu) {
        mqtt_diag_error(DIAG_UDS_DID,
                        "missing or invalid did (hex, e.g. did=F190)");
        return;
    }

    uds_result_t resp;
    esp_err_t err = uds_read_data_by_identifier((uint16_t)did, &resp, 2000);
    if (err == ESP_ERR_TIMEOUT) {
        mqtt_diag_error(DIAG_UDS_DID, "no UDS reply (timeout)");
        return;
    }
    if (err != ESP_OK) {
        mqtt_diag_error(DIAG_UDS_DID, "UDS exchange failed");
        return;
    }
    if (!resp.positive) {
        char json[96];
        snprintf(json, sizeof(json),
                 "{\"ok\":false,\"error\":\"negative response 0x%02X\"}",
                 resp.neg_code);
        mqtt_publish_diag(DIAG_UDS_DID, json);
        return;
    }

    char hex[UDS_MAX_RESPONSE * 3u + 1u];
    can_bytes_to_hex(resp.data, (uint8_t)resp.data_len, hex, sizeof(hex));
    char buf[UDS_MAX_RESPONSE * 3u + 160u];
    if (did == 0xF190u && resp.data_len == 17u) {
        /* F190 is the VIN; surface it as ASCII as well as raw hex (web.c). */
        char vin[18];
        memcpy(vin, resp.data, 17);
        vin[17] = '\0';
        char escaped[40];
        json_escape(vin, escaped, sizeof(escaped));
        snprintf(buf, sizeof(buf),
                 "{\"ok\":true,\"did\":\"%04X\",\"vin\":\"%s\",\"hex\":\"%s\"}",
                 (unsigned)did, escaped, hex);
    } else {
        snprintf(buf, sizeof(buf),
                 "{\"ok\":true,\"did\":\"%04X\",\"hex\":\"%s\"}",
                 (unsigned)did, hex);
    }
    mqtt_publish_diag(DIAG_UDS_DID, buf);
}

/* P/uds/security/req {"level":3} -> P/uds/security/resp. Mirrors
 * /api/uds/security (level parsed as hex, 1..0x7E, like web.c). */
static void mqtt_diag_uds_security(const char *payload) {
    uint32_t level = 0;
    if (!json_find_number(payload, "level", &level) ||
        level < 1u || level > 0x7Eu) {
        mqtt_diag_error(DIAG_UDS_SECURITY,
                        "missing or invalid level (hex 01..7E)");
        return;
    }

    uds_result_t resp;
    esp_err_t err = uds_security_access((uint8_t)level, &resp, 2500);
    if (err == ESP_ERR_TIMEOUT) {
        mqtt_diag_error(DIAG_UDS_SECURITY, "no UDS reply (timeout)");
        return;
    }
    if (err != ESP_OK) {
        mqtt_diag_error(DIAG_UDS_SECURITY, "UDS exchange failed");
        return;
    }
    if (!resp.positive) {
        char json[96];
        snprintf(json, sizeof(json),
                 "{\"ok\":false,\"error\":\"negative response 0x%02X\"}",
                 resp.neg_code);
        mqtt_publish_diag(DIAG_UDS_SECURITY, json);
        return;
    }
    mqtt_publish_diag(DIAG_UDS_SECURITY, "{\"ok\":true,\"unlocked\":true}");
}

/* P/obd/poll/req {"enable":false} | {"interval_ms":0} -> P/obd/poll/resp.
 * Runtime stop/resume of the proactive OBD poller (on-demand diagnostics still
 * work). Independent of the temporary pause used by on-demand queries. */
static void mqtt_diag_obd_poll(const char *payload) {
    bool enable = false;
    uint32_t interval = 0;
    bool have_enable = json_find_bool(payload, "enable", &enable);
    bool have_interval = json_find_dec(payload, "interval_ms", &interval);
    if (!have_enable && !have_interval) {
        /* Empty payload / "{}" is a state query; anything else is an error. */
        bool empty = true;
        for (const char *q = payload; q != NULL && *q != '\0'; ++q) {
            if (*q != ' ' && *q != '\t' && *q != '\r' && *q != '\n'
                && *q != '{' && *q != '}') {
                empty = false;
                break;
            }
        }
        if (!empty) {
            mqtt_diag_error(DIAG_OBD_POLL,
                            "expected {\"enable\":true|false} or {\"interval_ms\":N}");
            return;
        }
    }
    if (have_interval) {
        can_bus_set_obd_poll_interval_ms(interval);
    }
    if (have_enable) {
        can_bus_set_obd_poll_enabled(enable);
    }
    char json[128];
    snprintf(json, sizeof(json),
             "{\"ok\":true,\"enabled\":%s,\"interval_ms\":%lu}",
             can_bus_obd_poll_enabled() ? "true" : "false",
             (unsigned long)can_bus_obd_poll_interval_ms());
    mqtt_publish_diag(DIAG_OBD_POLL, json);
}

/* Runs the blocking OBD/UDS exchanges off the MQTT event loop. */
static void mqtt_diag_task(void *arg) {
    (void)arg;
    for (;;) {
        mqtt_diag_req_t req;
        if (xQueueReceive(s_diag_queue, &req, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        switch (req.op) {
            case DIAG_OBD:
                mqtt_diag_obd(req.payload);
                break;
            case DIAG_DTC_READ:
                mqtt_diag_dtc_read();
                break;
            case DIAG_DTC_CLEAR:
                mqtt_diag_dtc_clear();
                break;
            case DIAG_VIN:
                mqtt_diag_vin();
                break;
            case DIAG_UDS_DID:
                mqtt_diag_uds_did(req.payload);
                break;
            case DIAG_UDS_SECURITY:
                mqtt_diag_uds_security(req.payload);
                break;
            case DIAG_OBD_POLL:
                mqtt_diag_obd_poll(req.payload);
                break;
            default:
                break;
        }
    }
}

/* Dispatch diagnostics request topics into the worker queue. Malformed or
 * oversized payloads get an error response instead of crashing or hanging;
 * split payloads are ignored like can/tx. An empty payload is allowed (the
 * dtc/vin/clear requests need no fields). */
static void mqtt_handle_diag_request(esp_mqtt_event_handle_t event) {
    if (event->topic == NULL) {
        return;
    }
    for (size_t i = 0; i < (size_t)DIAG_OP_COUNT; ++i) {
        if (!mqtt_topic_is(event->topic, event->topic_len,
                           s_diag_req_topics[i])) {
            continue;
        }
        if (event->total_data_len != event->data_len) {
            ESP_LOGW(TAG, "ignoring split %s payload (%d of %d bytes)",
                     s_diag_req_topics[i], event->data_len,
                     event->total_data_len);
            return;
        }
        size_t len = (size_t)event->data_len;
        if (len >= MQTT_DIAG_PAYLOAD_CAP) {
            ESP_LOGW(TAG, "oversized %s payload (%d bytes)",
                     s_diag_req_topics[i], (int)len);
            mqtt_diag_error((mqtt_diag_op_t)i, "payload too large");
            return;
        }
        mqtt_diag_req_t req;
        req.op = (mqtt_diag_op_t)i;
        if (len > 0u && event->data != NULL) {
            memcpy(req.payload, event->data, len);
        }
        req.payload[len] = '\0';
        if (s_diag_queue == NULL ||
            xQueueSend(s_diag_queue, &req, 0) != pdTRUE) {
            mqtt_diag_error((mqtt_diag_op_t)i, "diagnostics busy, try again");
            return;
        }
        ESP_LOGI(TAG, "%s request queued", s_diag_req_topics[i]);
        return;
    }
}

/* Remote CAN frame injection: payload is one can-utils line, e.g.
 * "7DF#02010C0000000000" or "18DAF110#02FF00". */
static void mqtt_handle_can_tx(esp_mqtt_event_handle_t event) {
    if (event->topic == NULL || event->data == NULL) {
        return;
    }
    char tx_topic[MQTT_TOPIC_CAP + 8];
    snprintf(tx_topic, sizeof(tx_topic), "%s/can/tx", s_prefix);

    size_t topic_len = (size_t)event->topic_len;
    if (topic_len != strlen(tx_topic) ||
        memcmp(event->topic, tx_topic, topic_len) != 0) {
        return; /* some other subscription; ignore */
    }

    if (event->total_data_len != event->data_len) {
        ESP_LOGW(TAG, "ignoring split can/tx payload (%d of %d bytes)",
                 event->data_len, event->total_data_len);
        return;
    }
    size_t len = (size_t)event->data_len;
    if (len == 0u || len >= 64u) {
        ESP_LOGW(TAG, "ignoring empty or oversized can/tx payload (%d bytes)",
                 (int)len);
        return;
    }

    char line[64];
    memcpy(line, event->data, len);
    line[len] = '\0';

    can_frame_t frame;
    char err[64] = {0};
    if (!can_frame_parse(line, &frame, err, sizeof(err))) {
        ESP_LOGW(TAG, "bad can/tx frame '%s': %s", line, err);
        return;
    }
    if (can_bus_send(&frame)) {
        char formatted[40];
        can_frame_format(&frame, formatted, sizeof(formatted));
        ESP_LOGI(TAG, "remote CAN send queued: %s", formatted);
    } else {
        ESP_LOGW(TAG, "remote CAN send dropped: TX queue full");
    }
}

static void mqtt_event_handler(void *handler_arg, esp_event_base_t base,
                               int32_t event_id, void *event_data) {
    (void)handler_arg;
    (void)base;
    esp_mqtt_event_handle_t event = event_data;
    if (event == NULL) {
        return;
    }

    switch (event->event_id) {
        case MQTT_EVENT_CONNECTED: {
            s_connected = true;
            ESP_LOGI(TAG, "broker connected; announcing online");
            char topic[MQTT_TOPIC_CAP + 24];
            snprintf(topic, sizeof(topic), "%s/online", s_prefix);
            esp_mqtt_client_publish(s_client, topic, "online", 6, 1, 1);
            snprintf(topic, sizeof(topic), "%s/can/tx", s_prefix);
            esp_mqtt_client_subscribe(s_client, topic, 1);
            for (size_t i = 0; i < (size_t)DIAG_OP_COUNT; ++i) {
                snprintf(topic, sizeof(topic), "%s%s", s_prefix,
                         s_diag_req_topics[i]);
                esp_mqtt_client_subscribe(s_client, topic, 1);
            }
            break;
        }
        case MQTT_EVENT_DISCONNECTED:
            s_connected = false;
            ESP_LOGW(TAG, "broker disconnected; ESP-MQTT will auto-reconnect");
            break;
        case MQTT_EVENT_DATA:
            mqtt_handle_can_tx(event);
            mqtt_handle_diag_request(event);
            break;
        case MQTT_EVENT_ERROR:
            ESP_LOGW(TAG, "MQTT client error event");
            break;
        default:
            break;
    }
}

/* Retained OBD/CAN/WiFi snapshot on <prefix>/status. */
static void mqtt_publish_status(void) {
    if (s_client == NULL || !s_connected) {
        return;
    }
    can_obd_values_t obd;
    can_bus_status_t can;
    wifi_info_t wifi;
    can_bus_get_obd(&obd);
    can_bus_get_status(&can);
    wifi_get_info(&wifi);

    char buf[768];
    int n = snprintf(buf, sizeof(buf),
                     "{\"online\":true,\"uptime_s\":%llu,"
                      "\"rpm\":%.0f,\"speed\":%.0f,\"coolant\":%.0f,"
                     "\"voltage\":%.1f,"
                     "\"valid\":{\"rpm\":%s,\"speed\":%s,\"coolant\":%s,"
                     "\"voltage\":%s},"
                     "\"can\":{\"state\":\"%s\",\"rx\":%lu,\"tx\":%lu,"
                     "\"obd_seen\":%s},"
                     "\"wifi\":{\"ip\":\"%s\",\"connected\":%s},"
                     "\"ts\":%llu}",
                     (unsigned long long)(esp_timer_get_time() / 1000000),
                     (double)obd.rpm, (double)obd.speed_kmh,
                     (double)obd.coolant_c, (double)obd.voltage_v,
                     obd.rpm_valid ? "true" : "false",
                     obd.speed_valid ? "true" : "false",
                     obd.coolant_valid ? "true" : "false",
                     obd.voltage_valid ? "true" : "false",
                     can.state,
                     (unsigned long)can.rx_frames,
                     (unsigned long)can.tx_frames,
                     can.obd_seen ? "true" : "false",
                     wifi.ip, wifi.connected ? "true" : "false",
                     (unsigned long long)(esp_timer_get_time() / 1000));
    if (n < 0 || (size_t)n >= sizeof(buf)) {
        ESP_LOGW(TAG, "status JSON too large; skipping");
        return;
    }
    char topic[MQTT_TOPIC_CAP + 8];
    snprintf(topic, sizeof(topic), "%s/status", s_prefix);
    esp_mqtt_client_publish(s_client, topic, buf, n, 1, 1);
    /* Re-announce liveness: keep the retained P/online flag fresh alongside
     * every status publish so a subscriber can never see a stale "offline"
     * while data is flowing (the LWT still covers a real disconnect). */
    snprintf(topic, sizeof(topic), "%s/online", s_prefix);
    esp_mqtt_client_publish(s_client, topic, "online", 6, 1, 1);
}

/* Periodically publish status and stream received CAN frames, mirroring the
 * raw-CAN TCP server's seq-based streaming pattern. */
static void mqtt_publish_task(void *arg) {
    (void)arg;
    uint32_t last_seq = 0;
    bool resync = true;
    uint32_t since_status = 0;
    const uint32_t interval_ms = CONFIG_WIFI_CAN_MQTT_STATUS_INTERVAL_MS;

    for (;;) {
        if (s_connected && s_client != NULL) {
            if (resync) { /* (re)connected: skip the backlog, stream forward */
                last_seq = can_bus_latest_seq();
                resync = false;
            }

            can_frame_t frames[16];
            size_t count = can_bus_get_frames(last_seq, frames, 16);
            if (count > 0) {
                char topic[MQTT_TOPIC_CAP + 8];
                snprintf(topic, sizeof(topic), "%s/can/rx", s_prefix);
                for (size_t i = 0; i < count; ++i) {
                    char line[40];
                    can_frame_format(&frames[i], line, sizeof(line));
                    esp_mqtt_client_publish(s_client, topic, line,
                                            (int)strlen(line), 0, 0);
                    last_seq = frames[i].seq;
                }
            }

            since_status += 100u; /* this task wakes every 100 ms */
            if (since_status >= interval_ms) {
                since_status = 0;
                mqtt_publish_status();
            }
        } else {
            resync = true;
            since_status = 0;
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

esp_err_t mqtt_start(void) {
    if (s_client != NULL) {
        return ESP_OK;
    }

    /* Effective config: NVS "cfg" override per field over the sdkconfig
     * defaults. With an empty/missing NVS this is exactly the old
     * CONFIG_WIFI_CAN_MQTT_* behaviour. */
    app_mqtt_cfg_t mc;
    app_cfg_mqtt_load(&mc);
    if (!mc.enabled) {
        ESP_LOGI(TAG, "MQTT disabled by runtime config; not starting the client");
        return ESP_OK;
    }

    const char *broker = mc.broker;
    if (broker == NULL || broker[0] == '\0') {
        ESP_LOGW(TAG, "MQTT enabled but broker address is empty; skipping");
        return ESP_OK;
    }

    mqtt_build_prefix(mc.base_topic, mc.device_id);

    s_diag_queue = xQueueCreate(MQTT_DIAG_QUEUE_LEN, sizeof(mqtt_diag_req_t));
    if (s_diag_queue == NULL) {
        ESP_LOGE(TAG, "diagnostics queue allocation failed");
        return ESP_FAIL;
    }

    const char *client_id = CONFIG_WIFI_CAN_MQTT_CLIENT_ID;
    if (client_id == NULL || client_id[0] == '\0') {
        client_id = mqtt_hostname();
    }
    if (client_id == NULL || client_id[0] == '\0') {
        client_id = "myobd";
    }
    snprintf(s_client_id, sizeof(s_client_id), "%s", client_id);

    const char *username = mc.username;
    const char *password = mc.password;

    snprintf(s_uri, sizeof(s_uri), "mqtt://%s:%u",
             broker, (unsigned)mc.port);
    snprintf(s_lwt_topic, sizeof(s_lwt_topic), "%s/online", s_prefix);

    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = s_uri,
        .credentials.client_id = s_client_id,
        .credentials.username = (username != NULL && username[0] != '\0')
                                    ? username
                                    : NULL,
        .credentials.authentication.password =
            (password != NULL && password[0] != '\0') ? password : NULL,
        .session.last_will.topic = s_lwt_topic,
        .session.last_will.msg = "offline",
        .session.last_will.qos = 1,
        .session.last_will.retain = 1,
        .network.timeout_ms = 10000,
        .network.reconnect_timeout_ms = 5000,
        .task.priority = 5,
        .task.stack_size = 6144,
        .buffer.size = 2048,
    };

    s_client = esp_mqtt_client_init(&cfg);
    if (s_client == NULL) {
        ESP_LOGE(TAG, "esp_mqtt_client_init failed for %s", s_uri);
        return ESP_FAIL;
    }

    esp_err_t err = esp_mqtt_client_register_event(
        s_client, MQTT_EVENT_ANY, mqtt_event_handler, NULL);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "event registration failed: %s", esp_err_to_name(err));
        esp_mqtt_client_destroy(s_client);
        s_client = NULL;
        return err;
    }

    err = esp_mqtt_client_start(s_client);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "client start failed: %s", esp_err_to_name(err));
        esp_mqtt_client_destroy(s_client);
        s_client = NULL;
        return err;
    }

    ESP_LOGI(TAG, "MQTT bridge started: broker=%s prefix=%s", s_uri, s_prefix);
    xTaskCreate(mqtt_publish_task, "mqtt_pub", 6144, NULL, 4, NULL);
    xTaskCreate(mqtt_diag_task, "mqtt_diag", 6144, NULL, 4, NULL);
    return ESP_OK;
}

bool mqtt_is_connected(void) {
    return s_connected;
}

#else /* CONFIG_WIFI_CAN_MQTT_ENABLED not set */

esp_err_t mqtt_start(void) {
    return ESP_OK; /* feature disabled: no-op */
}

bool mqtt_is_connected(void) {
    return false;
}

#endif /* CONFIG_WIFI_CAN_MQTT_ENABLED */

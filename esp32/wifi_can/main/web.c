#include "web.h"

#include "can_bus.h"
#include "uds.h"
#include "wifi.h"

#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "sdkconfig.h"

extern const char index_html_start[] asm("_binary_index_html_start");

static const char *TAG = "web";

static const char *json_bool(bool value) {
    return value ? "true" : "false";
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

static esp_err_t send_json(httpd_req_t *req, const char *status, const char *body) {
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, body, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t index_get(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, index_html_start, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t api_status_get(httpd_req_t *req) {
    wifi_info_t wifi;
    can_bus_status_t can;
    can_obd_values_t obd;
    wifi_get_info(&wifi);
    can_bus_get_status(&can);
    can_bus_get_obd(&obd);

    char ssid[192];
    json_escape(wifi.ssid, ssid, sizeof(ssid));

    char *buf = malloc(1024);
    if (buf == NULL) {
        return send_json(req, "500 Internal Server Error",
                         "{\"ok\":false,\"error\":\"out of memory\"}");
    }

    int n = snprintf(buf, 1024,
                     "{"
                     "\"uptime_ms\":%llu,"
                     "\"ports\":{\"http\":%d,\"tcp\":%d},"
                     "\"wifi\":{\"mode\":\"%s\",\"ssid\":\"%s\",\"ip\":\"%s\",\"connected\":%s},"
                     "\"can\":{\"state\":\"%s\",\"rx\":%lu,\"tx\":%lu,\"tx_errors\":%lu,"
                     "\"tx_queued\":%lu,\"tx_drops\":%lu,\"rx_missed\":%lu,"
                     "\"bus_errors\":%lu,\"arb_lost\":%lu,\"obd_seen\":%s},"
                     "\"obd\":{\"rpm\":%.0f,\"speed\":%.0f,\"coolant\":%.0f,\"voltage\":%.1f,"
                     "\"valid\":{\"rpm\":%s,\"speed\":%s,\"coolant\":%s,\"voltage\":%s}}"
                     "}",
                     (unsigned long long)(esp_timer_get_time() / 1000),
                     CONFIG_WIFI_CAN_HTTP_PORT, CONFIG_WIFI_CAN_TCP_PORT,
                     wifi.mode, ssid, wifi.ip, json_bool(wifi.connected),
                     can.state,
                     (unsigned long)can.rx_frames, (unsigned long)can.tx_frames,
                     (unsigned long)can.tx_errors, (unsigned long)can.tx_queued,
                     (unsigned long)can.tx_drops, (unsigned long)can.rx_missed,
                     (unsigned long)can.bus_errors, (unsigned long)can.arb_lost,
                     json_bool(can.obd_seen),
                     (double)obd.rpm, (double)obd.speed_kmh,
                     (double)obd.coolant_c, (double)obd.voltage_v,
                     json_bool(obd.rpm_valid), json_bool(obd.speed_valid),
                     json_bool(obd.coolant_valid), json_bool(obd.voltage_valid));
    if (n < 0 || n >= 1024) {
        free(buf);
        return send_json(req, "500 Internal Server Error",
                         "{\"ok\":false,\"error\":\"status too large\"}");
    }
    esp_err_t err = send_json(req, "200 OK", buf);
    free(buf);
    return err;
}

static esp_err_t api_frames_get(httpd_req_t *req) {
    uint32_t after = 0;
    char query[64];
    if (httpd_req_get_url_query_len(req) > 0 &&
        httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char value[16];
        if (httpd_query_key_value(query, "after", value, sizeof(value)) == ESP_OK) {
            after = (uint32_t)strtoul(value, NULL, 10);
        }
    }

    can_frame_t frames[CAN_BUS_RING_SIZE];
    size_t count = can_bus_get_frames(after, frames, CAN_BUS_RING_SIZE);
    size_t cap = CAN_BUS_RING_SIZE * 160u + 64u;
    char *buf = malloc(cap);
    if (buf == NULL) {
        return send_json(req, "500 Internal Server Error",
                         "{\"ok\":false,\"error\":\"out of memory\"}");
    }

    size_t offset = 0;
    bool ok = append_format(buf, cap, &offset, "[");
    for (size_t i = 0; ok && i < count; ++i) {
        char id[12];
        char data[17];
        snprintf(id, sizeof(id), "%0*lX", frames[i].ext ? 8 : 3,
                 (unsigned long)frames[i].id);
        data[0] = '\0';
        size_t data_offset = 0;
        for (uint8_t b = 0; b < frames[i].dlc && b < 8u; ++b) {
            snprintf(data + data_offset, sizeof(data) - data_offset, "%02X", frames[i].data[b]);
            data_offset += 2u;
        }
        ok = append_format(buf, cap, &offset,
                           "%s{\"seq\":%lu,\"ms\":%lu,\"id\":\"%s\",\"ext\":%s,"
                           "\"rtr\":%s,\"dlc\":%u,\"data\":\"%s\"}",
                           i == 0 ? "" : ",",
                           (unsigned long)frames[i].seq,
                           (unsigned long)frames[i].timestamp_ms,
                           id, json_bool(frames[i].ext), json_bool(frames[i].rtr),
                           (unsigned)frames[i].dlc, data);
    }
    if (ok) {
        ok = append_format(buf, cap, &offset, "]");
    }
    if (!ok) {
        free(buf);
        return send_json(req, "500 Internal Server Error",
                         "{\"ok\":false,\"error\":\"frame list too large\"}");
    }
    esp_err_t err = send_json(req, "200 OK", buf);
    free(buf);
    return err;
}

static esp_err_t api_send_post(httpd_req_t *req) {
    char body[80];
    if (req->content_len <= 0 || req->content_len >= (int)sizeof(body)) {
        return send_json(req, "413 Payload Too Large",
                         "{\"ok\":false,\"error\":\"body must be one ID#DATA frame\"}");
    }
    size_t received = 0;
    while (received < (size_t)req->content_len) {
        int ret = httpd_req_recv(req, body + received, (size_t)req->content_len - received);
        if (ret <= 0) {
            if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
                continue;
            }
            return send_json(req, "400 Bad Request",
                             "{\"ok\":false,\"error\":\"could not read body\"}");
        }
        received += (size_t)ret;
    }
    body[received] = '\0';

    can_frame_t frame;
    char err[64] = {0};
    if (!can_frame_parse(body, &frame, err, sizeof(err))) {
        char response[192];
        snprintf(response, sizeof(response),
                 "{\"ok\":false,\"error\":\"%s\"}", err);
        return send_json(req, "400 Bad Request", response);
    }
    if (!can_bus_send(&frame)) {
        return send_json(req, "503 Service Unavailable",
                         "{\"ok\":false,\"error\":\"CAN transmit queue is full\"}");
    }

    char formatted[40];
    can_frame_format(&frame, formatted, sizeof(formatted));
    char response[192];
    snprintf(response, sizeof(response),
             "{\"ok\":true,\"queued\":true,\"frame\":\"%s\"}", formatted);
    return send_json(req, "200 OK", response);
}

/* ---- on-demand OBD endpoints ------------------------------------------- */

static void bytes_to_hex(const uint8_t *data, uint8_t len, char *out, size_t cap) {
    size_t j = 0;
    if (cap == 0) {
        return;
    }
    out[0] = '\0';
    for (uint8_t i = 0; i < len && j + 3u < cap; ++i) {
        j += (size_t)snprintf(out + j, cap - j, "%s%02X", i ? " " : "", data[i]);
    }
}

/* Decode the common service-01 PIDs. Returns true and fills value/unit when the
 * PID is recognised; otherwise the caller reports the raw bytes only. */
static bool decode_pid(uint8_t pid, const uint8_t *d, uint8_t len, float *value, const char **unit) {
    if (d == NULL || len == 0) {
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

static esp_err_t api_obd_get(httpd_req_t *req) {
    char query[64];
    uint32_t pid = 0;
    bool have_pid = false;
    if (httpd_req_get_url_query_len(req) > 0 &&
        httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char value[8];
        if (httpd_query_key_value(query, "pid", value, sizeof(value)) == ESP_OK) {
            pid = (uint32_t)strtoul(value, NULL, 16);
            have_pid = pid <= 0xFFu;
        }
    }
    if (!have_pid) {
        return send_json(req, "400 Bad Request",
                         "{\"ok\":false,\"error\":\"missing or invalid pid (hex, e.g. pid=0C)\"}");
    }
    can_obd_reply_t reply;
    if (!can_bus_obd_query(0x01, (uint8_t)pid, &reply, 600)) {
        return send_json(req, "504 Gateway Timeout",
                         "{\"ok\":false,\"error\":\"no OBD reply (timeout)\"}");
    }
    if (!reply.positive) {
        return send_json(req, "200 OK",
                         "{\"ok\":false,\"error\":\"vehicle returned a negative response\"}");
    }
    float value = 0.0f;
    const char *unit = "";
    bool decoded = decode_pid((uint8_t)pid, reply.data, reply.data_len, &value, &unit);
    char raw[40];
    bytes_to_hex(reply.data, reply.data_len, raw, sizeof(raw));
    char buf[256];
    if (decoded) {
        snprintf(buf, sizeof(buf),
                 "{\"ok\":true,\"pid\":\"0x%02X\",\"value\":%.2f,\"unit\":\"%s\",\"raw\":\"%s\"}",
                 (unsigned)pid, (double)value, unit, raw);
    } else {
        snprintf(buf, sizeof(buf),
                 "{\"ok\":true,\"pid\":\"0x%02X\",\"value\":null,\"raw\":\"%s\"}",
                 (unsigned)pid, raw);
    }
    return send_json(req, "200 OK", buf);
}

/* Format one 2-byte DTC as e.g. P0171 (letter from the top 2 bits, 4 hex digits). */
static void format_dtc(uint8_t hi, uint8_t lo, char *out, size_t cap) {
    static const char letters[] = "PCBU";
    snprintf(out, cap, "%c%1X%1X%1X%1X",
             letters[(hi >> 6) & 0x03u],
             (hi >> 4) & 0x03u, hi & 0x0Fu, (lo >> 4) & 0x0Fu, lo & 0x0Fu);
}

static esp_err_t api_dtc_get(httpd_req_t *req) {
    can_obd_reply_t reply;
    if (!can_bus_obd_query(0x03, 0, &reply, 900)) {
        return send_json(req, "504 Gateway Timeout",
                         "{\"ok\":false,\"error\":\"no OBD reply (timeout)\"}");
    }
    if (!reply.positive) {
        return send_json(req, "200 OK",
                         "{\"ok\":false,\"error\":\"vehicle returned a negative response\"}");
    }
    uint8_t count = reply.b2;              /* number-of-DTCs byte from the reply */
    if (count > 8u) {
        count = 8u;
    }
    char buf[512];
    size_t off = 0;
    bool ok = append_format(buf, sizeof(buf), &off, "{\"ok\":true,\"count\":%u,\"dtcs\":[",
                            (unsigned)count);
    for (uint8_t i = 0; ok && i < count; ++i) {
        uint8_t hi = (2u * i < reply.data_len) ? reply.data[2u * i] : 0u;
        uint8_t lo = (2u * i + 1u < reply.data_len) ? reply.data[2u * i + 1u] : 0u;
        char code[8];
        format_dtc(hi, lo, code, sizeof(code));
        ok = append_format(buf, sizeof(buf), &off, "%s\"%s\"", i ? "," : "", code);
    }
    if (ok) {
        append_format(buf, sizeof(buf), &off, "]}");
    } else {
        off = 0;
        snprintf(buf, sizeof(buf), "{\"ok\":false,\"error\":\"dtc list too large\"}");
    }
    return send_json(req, "200 OK", buf);
}

static esp_err_t api_dtc_clear_post(httpd_req_t *req) {
    (void)req;
    can_obd_reply_t reply;
    if (!can_bus_obd_query(0x04, 0, &reply, 900)) {
        return send_json(req, "504 Gateway Timeout",
                         "{\"ok\":false,\"error\":\"no OBD reply (timeout)\"}");
    }
    if (!reply.positive) {
        return send_json(req, "200 OK",
                         "{\"ok\":false,\"error\":\"vehicle returned a negative response\"}");
    }
    return send_json(req, "200 OK", "{\"ok\":true,\"cleared\":true}");
}

static esp_err_t api_readiness_get(httpd_req_t *req) {
    can_obd_reply_t reply;
    if (!can_bus_obd_query(0x01, 0x01, &reply, 700)) {
        return send_json(req, "504 Gateway Timeout",
                         "{\"ok\":false,\"error\":\"no OBD reply (timeout)\"}");
    }
    if (!reply.positive) {
        return send_json(req, "200 OK",
                         "{\"ok\":false,\"error\":\"vehicle returned a negative response\"}");
    }
    /* reply.data[0..3] is the 4-byte monitor-status bitmap; report it raw. */
    uint8_t n = reply.data_len > 4u ? 4u : reply.data_len;
    char hex[16];
    bytes_to_hex(reply.data, n, hex, sizeof(hex));
    char buf[128];
    snprintf(buf, sizeof(buf), "{\"ok\":true,\"monitors\":\"%s\"}", hex);
    return send_json(req, "200 OK", buf);
}

/* ---- VIN (OBD service 09) and UDS endpoints ---------------------------- */

static esp_err_t api_vin_get(httpd_req_t *req) {
    char vin[18];
    if (!can_bus_get_vin(vin, 2500)) {
        return send_json(req, "504 Gateway Timeout",
                         "{\"ok\":false,\"error\":\"no VIN reply "
                         "(timeout or negative response)\"}");
    }
    char escaped[40];
    json_escape(vin, escaped, sizeof(escaped));
    char buf[128];
    snprintf(buf, sizeof(buf), "{\"ok\":true,\"vin\":\"%s\"}", escaped);
    return send_json(req, "200 OK", buf);
}

static esp_err_t api_uds_did_get(httpd_req_t *req) {
    char query[64];
    uint32_t did = 0;
    bool have_did = false;
    if (httpd_req_get_url_query_len(req) > 0 &&
        httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char value[8];
        if (httpd_query_key_value(query, "did", value, sizeof(value)) == ESP_OK) {
            did = (uint32_t)strtoul(value, NULL, 16);
            have_did = did <= 0xFFFFu;
        }
    }
    if (!have_did) {
        return send_json(req, "400 Bad Request",
                         "{\"ok\":false,\"error\":\"missing or invalid did "
                         "(hex, e.g. did=F190)\"}");
    }

    uds_result_t resp;
    esp_err_t err = uds_read_data_by_identifier((uint16_t)did, &resp, 2000);
    if (err == ESP_ERR_TIMEOUT) {
        return send_json(req, "504 Gateway Timeout",
                         "{\"ok\":false,\"error\":\"no UDS reply (timeout)\"}");
    }
    if (err != ESP_OK) {
        return send_json(req, "502 Bad Gateway",
                         "{\"ok\":false,\"error\":\"UDS exchange failed\"}");
    }
    if (!resp.positive) {
        char buf[96];
        snprintf(buf, sizeof(buf),
                 "{\"ok\":false,\"error\":\"negative response 0x%02X\"}",
                 resp.neg_code);
        return send_json(req, "200 OK", buf);
    }

    char hex[UDS_MAX_RESPONSE * 3u + 1u];
    bytes_to_hex(resp.data, (uint8_t)resp.data_len, hex, sizeof(hex));
    char buf[UDS_MAX_RESPONSE * 3u + 160u];
    if (did == 0xF190u && resp.data_len == 17u) {
        /* F190 is the VIN; surface it as ASCII as well as raw hex. */
        char vin[18];
        memcpy(vin, resp.data, 17);
        vin[17] = '\0';
        char escaped[40];
        json_escape(vin, escaped, sizeof(escaped));
        snprintf(buf, sizeof(buf),
                 "{\"ok\":true,\"did\":\"%04X\",\"vin\":\"%s\",\"data\":\"%s\"}",
                 (unsigned)did, escaped, hex);
    } else {
        snprintf(buf, sizeof(buf),
                 "{\"ok\":true,\"did\":\"%04X\",\"data\":\"%s\"}",
                 (unsigned)did, hex);
    }
    return send_json(req, "200 OK", buf);
}

static esp_err_t api_uds_security_post(httpd_req_t *req) {
    uint8_t level = 0x01u; /* requestSeed sub-function (odd) */
    char query[64];
    if (httpd_req_get_url_query_len(req) > 0 &&
        httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char value[8];
        if (httpd_query_key_value(query, "level", value, sizeof(value)) == ESP_OK) {
            uint32_t parsed = (uint32_t)strtoul(value, NULL, 16);
            if (parsed >= 1u && parsed <= 0x7Eu) {
                level = (uint8_t)parsed;
            }
        }
    }

    uds_result_t resp;
    esp_err_t err = uds_security_access(level, &resp, 2500);
    if (err == ESP_ERR_TIMEOUT) {
        return send_json(req, "504 Gateway Timeout",
                         "{\"ok\":false,\"error\":\"no UDS reply (timeout)\"}");
    }
    if (err != ESP_OK) {
        return send_json(req, "502 Bad Gateway",
                         "{\"ok\":false,\"error\":\"UDS exchange failed\"}");
    }
    if (!resp.positive) {
        char buf[96];
        snprintf(buf, sizeof(buf),
                 "{\"ok\":false,\"error\":\"negative response 0x%02X\"}",
                 resp.neg_code);
        return send_json(req, "200 OK", buf);
    }
    return send_json(req, "200 OK", "{\"ok\":true,\"unlocked\":true}");
}

static bool tcp_send_all(int sock, const void *data, size_t len) {
    const uint8_t *p = data;
    while (len > 0) {
        int n = send(sock, p, len, 0);
        if (n <= 0) {
            return false;
        }
        p += n;
        len -= (size_t)n;
    }
    return true;
}

static bool stream_frames(int sock, uint32_t *last_seq) {
    can_frame_t frames[16];
    for (;;) {
        size_t count = can_bus_get_frames(*last_seq, frames, 16);
        if (count == 0) {
            return true;
        }
        for (size_t i = 0; i < count; ++i) {
            char line[40];
            can_frame_format(&frames[i], line, sizeof(line));
            size_t len = strlen(line);
            if (len + 1u >= sizeof(line)) {
                return true;
            }
            line[len++] = '\n';
            line[len] = '\0';
            if (!tcp_send_all(sock, line, len)) {
                return false;
            }
            *last_seq = frames[i].seq;
        }
    }
}

static void process_tcp_line(int sock, char *line) {
    can_frame_t frame;
    char err[64] = {0};
    if (!can_frame_parse(line, &frame, err, sizeof(err))) {
        char message[128];
        snprintf(message, sizeof(message), "# error: %s\n", err);
        tcp_send_all(sock, message, strlen(message));
        return;
    }
    if (!can_bus_send(&frame)) {
        const char *message = "# error: CAN transmit queue is full\n";
        tcp_send_all(sock, message, strlen(message));
    }
}

static void tcp_client_task(int sock) {
    const char *greeting =
        "# myOBD raw CAN debug\n"
        "# send ID#DATA, receive received frames\n";
    tcp_send_all(sock, greeting, strlen(greeting));

    uint32_t last_seq = can_bus_latest_seq();
    char line[160];
    size_t line_len = 0;
    char input[32];

    for (;;) {
        int n = recv(sock, input, sizeof(input), 0);
        if (n > 0) {
            for (int i = 0; i < n; ++i) {
                char c = input[i];
                if (c == '\n') {
                    line[line_len] = '\0';
                    if (line_len > 0) {
                        process_tcp_line(sock, line);
                    }
                    line_len = 0;
                } else if (c != '\r') {
                    if (line_len + 1u < sizeof(line)) {
                        line[line_len++] = c;
                    } else {
                        line_len = 0;
                        const char *message = "# error: input line too long\n";
                        tcp_send_all(sock, message, strlen(message));
                    }
                }
            }
        } else if (n == 0) {
            break;
        } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
            break;
        }

        if (!stream_frames(sock, &last_seq)) {
            break;
        }
    }
}

static void tcp_server_task(void *arg) {
    (void)arg;
    int server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server < 0) {
        ESP_LOGE(TAG, "TCP socket failed: %d", errno);
        vTaskDelete(NULL);
        return;
    }
    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(CONFIG_WIFI_CAN_TCP_PORT),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    if (bind(server, (struct sockaddr *)&addr, sizeof(addr)) != 0 ||
        listen(server, 1) != 0) {
        ESP_LOGE(TAG, "TCP bind/listen on %d failed: %d", CONFIG_WIFI_CAN_TCP_PORT, errno);
        close(server);
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGI(TAG, "raw CAN TCP server listening on port %d", CONFIG_WIFI_CAN_TCP_PORT);

    for (;;) {
        struct sockaddr_in peer;
        socklen_t peer_len = sizeof(peer);
        int sock = accept(server, (struct sockaddr *)&peer, &peer_len);
        if (sock < 0) {
            continue;
        }
        setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof(yes));
        struct timeval timeout = {.tv_sec = 0, .tv_usec = 20000};
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        timeout.tv_sec = 2;
        timeout.tv_usec = 0;
        setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

        ESP_LOGI(TAG, "TCP client connected");
        tcp_client_task(sock);
        shutdown(sock, 0);
        close(sock);
        ESP_LOGI(TAG, "TCP client disconnected");
    }
}

esp_err_t web_start(void) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = CONFIG_WIFI_CAN_HTTP_PORT;
    config.stack_size = 8192;
    config.max_open_sockets = 4;
    config.lru_purge_enable = true;

    httpd_handle_t server = NULL;
    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "HTTP server start failed: %s", esp_err_to_name(err));
        return err;
    }

    const httpd_uri_t uris[] = {
        {.uri = "/", .method = HTTP_GET, .handler = index_get, .user_ctx = NULL},
        {.uri = "/api/status", .method = HTTP_GET, .handler = api_status_get, .user_ctx = NULL},
        {.uri = "/api/frames", .method = HTTP_GET, .handler = api_frames_get, .user_ctx = NULL},
        {.uri = "/api/send", .method = HTTP_POST, .handler = api_send_post, .user_ctx = NULL},
        {.uri = "/api/obd", .method = HTTP_GET, .handler = api_obd_get, .user_ctx = NULL},
        {.uri = "/api/dtc", .method = HTTP_GET, .handler = api_dtc_get, .user_ctx = NULL},
        {.uri = "/api/dtc/clear", .method = HTTP_POST, .handler = api_dtc_clear_post, .user_ctx = NULL},
        {.uri = "/api/readiness", .method = HTTP_GET, .handler = api_readiness_get, .user_ctx = NULL},
        {.uri = "/api/vin", .method = HTTP_GET, .handler = api_vin_get, .user_ctx = NULL},
        {.uri = "/api/uds/did", .method = HTTP_GET, .handler = api_uds_did_get, .user_ctx = NULL},
        {.uri = "/api/uds/security", .method = HTTP_POST, .handler = api_uds_security_post, .user_ctx = NULL},
    };
    for (size_t i = 0; i < sizeof(uris) / sizeof(uris[0]); ++i) {
        err = httpd_register_uri_handler(server, &uris[i]);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "HTTP handler %s failed: %s", uris[i].uri, esp_err_to_name(err));
            return err;
        }
    }
    ESP_LOGI(TAG, "HTTP/Web UI on port %d", CONFIG_WIFI_CAN_HTTP_PORT);

    xTaskCreate(tcp_server_task, "tcp_can", 6144, NULL, 5, NULL);
    return ESP_OK;
}

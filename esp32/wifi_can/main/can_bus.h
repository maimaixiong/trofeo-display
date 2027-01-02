#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#define CAN_BUS_RING_SIZE 64u
#define CAN_BUS_TX_QUEUE_LEN 32u

typedef struct {
    uint32_t seq;          /* Monotonic receive sequence, 0 means no frame yet. */
    uint32_t timestamp_ms; /* Milliseconds since boot. */
    uint32_t id;
    uint8_t dlc;
    bool ext;              /* 29-bit identifier. */
    bool rtr;
    uint8_t data[8];
} can_frame_t;

typedef struct {
    float rpm;
    float speed_kmh;
    float coolant_c;
    float voltage_v;
    bool rpm_valid;
    bool speed_valid;
    bool coolant_valid;
    bool voltage_valid;
} can_obd_values_t;

typedef struct {
    char state[16];
    uint32_t rx_frames;
    uint32_t tx_frames;
    uint32_t tx_errors;
    uint32_t tx_queued;
    uint32_t tx_drops;
    uint32_t rx_missed;
    uint32_t bus_errors;
    uint32_t arb_lost;
    uint32_t obd_requests;
    uint32_t obd_responses;
    uint32_t tx_error_counter;
    uint32_t rx_error_counter;
    bool obd_seen;
} can_bus_status_t;

/* Install the TWAI driver and create the internal queues. Baud comes from the
 * NVS "cfg" override (500 kbit/s default; see app_cfg_can_baud_kbps). */
esp_err_t can_bus_init(void);

/* Start the continuous RX, TX and OBD-II request tasks. */
void can_bus_start(void);

/* Queue one raw frame for transmission. Returns false when the queue is full. */
bool can_bus_send(const can_frame_t *frame);

void can_bus_get_obd(can_obd_values_t *out);
void can_bus_get_status(can_bus_status_t *out);

/* Result of one on-demand OBD request/reply exchange. The proactive poller is
 * paused while a query is in flight so the reply is unambiguous. */
typedef struct {
    bool received;   /* a reply frame arrived before the timeout */
    bool positive;   /* positive response; false = negative (0x7F) or no reply */
    uint8_t mode;    /* reply mode byte: 0x41 (svc01) / 0x43 (svc03) / 0x44 (svc04) */
    uint8_t b2;      /* reply byte 2: PID (svc 01) or DTC count (svc 03) */
    uint8_t data[5]; /* reply bytes 3..7 */
    uint8_t data_len;
    uint8_t neg_code; /* negative response code when received && !positive */
} can_obd_reply_t;

/* Send one on-demand OBD request and wait up to timeout_ms for the reply.
 * service: 0x01 current data (pid required), 0x03 stored DTC, 0x04 clear DTC.
 * pid: the PID for service 0x01; ignored (pass 0) for 0x03/0x04.
 * Returns false when no reply arrived in time; out->received tells you more. */
bool can_bus_obd_query(uint8_t service, uint8_t pid, can_obd_reply_t *out, uint32_t timeout_ms);

/* Latest received sequence number; 0 when nothing has been received. */
uint32_t can_bus_latest_seq(void);

/* Copy frames newer than after_seq, oldest first. */
size_t can_bus_get_frames(uint32_t after_seq, can_frame_t *out, size_t max_frames);

/* can-utils syntax: 7DF#02010C0000000000, or 18DAF110#... for 29-bit IDs. */
bool can_frame_parse(const char *text, can_frame_t *out, char *err, size_t err_size);
void can_frame_format(const can_frame_t *frame, char *out, size_t out_size);

/* OBD reply shaping helpers, shared by the HTTP and MQTT layers. */

/* Space-separated uppercase hex of up to len bytes, e.g. "0C 03". Truncates
 * safely when cap is too small; never writes past cap. */
void can_bytes_to_hex(const uint8_t *data, uint8_t len, char *out, size_t cap);

/* Decode the common service-01 PIDs (04 load, 05 coolant, 0C rpm, 0D speed,
 * 0F intake, 10 MAF, 11 throttle, 2F fuel level, 31 distance, 42 module V,
 * 5E fuel rate). Returns true and fills value/unit when the PID is
 * recognised; otherwise the caller reports the raw bytes only. */
bool can_decode_pid(uint8_t pid, const uint8_t *d, uint8_t len,
                    float *value, const char **unit);

/* Format one 2-byte DTC as e.g. P0171 (letter from the top 2 bits, 4 hex
 * digits). */
void can_format_dtc(uint8_t hi, uint8_t lo, char *out, size_t cap);

/* Optional receive hook, invoked (from the CAN RX task) for every received
 * frame. Used by the ISO-TP layer to reassemble multi-frame replies. Only a
 * single hook may be installed; pass NULL to remove it. */
typedef void (*can_bus_rx_hook_t)(const can_frame_t *frame);
void can_bus_set_rx_hook(can_bus_rx_hook_t hook);

/* Pause/resume the proactive OBD poller. ISO-TP transactions pause it so the
 * bus is quiet while a multi-frame reply is being reassembled. */
void can_bus_set_poll_paused(bool paused);

/* Runtime control of the proactive OBD poller, independent of the temporary
 * query pause above: an on-demand query clearing its pause must not undo a
 * user's "poll off". Disabling stops the periodic OBD requests; on-demand
 * can_bus_obd_query() still works. */
void can_bus_set_obd_poll_enabled(bool enabled);
bool can_bus_obd_poll_enabled(void);
uint32_t can_bus_obd_poll_interval_ms(void);
void can_bus_set_obd_poll_interval_ms(uint32_t interval_ms);

/* Read the VIN via OBD service 09 PID 02 over ISO-TP. out must hold at least
 * 18 bytes. Returns true and NUL-terminates the 17-character VIN on success. */
bool can_bus_get_vin(char out[18], uint32_t timeout_ms);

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

/* Install the TWAI driver at 500 kbit/s and create the internal queues. */
esp_err_t can_bus_init(void);

/* Start the continuous RX, TX and OBD-II request tasks. */
void can_bus_start(void);

/* Queue one raw frame for transmission. Returns false when the queue is full. */
bool can_bus_send(const can_frame_t *frame);

void can_bus_get_obd(can_obd_values_t *out);
void can_bus_get_status(can_bus_status_t *out);

/* Latest received sequence number; 0 when nothing has been received. */
uint32_t can_bus_latest_seq(void);

/* Copy frames newer than after_seq, oldest first. */
size_t can_bus_get_frames(uint32_t after_seq, can_frame_t *out, size_t max_frames);

/* can-utils syntax: 7DF#02010C0000000000, or 18DAF110#... for 29-bit IDs. */
bool can_frame_parse(const char *text, can_frame_t *out, char *err, size_t err_size);
void can_frame_format(const can_frame_t *frame, char *out, size_t out_size);

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

typedef struct {
    float rpm;
    float speed_kmh;
    float coolant_c;
    float battery_v;
    bool rpm_valid;
    bool speed_valid;
    bool coolant_valid;
    bool battery_valid;
} can_values_t;

/* Install TWAI at 500 kbit/s and enable the board's TJA1042T/3 transceiver. */
esp_err_t can_obd_init(void);

/* Poll the standard OBD-II PIDs (RPM, speed, coolant, voltage) once. The
 * previous valid values are kept when a PID does not answer. */
void can_obd_poll(can_values_t *out);

/* True when the standard OBD-II request ID is answered. */
bool can_obd_has_obd(void);

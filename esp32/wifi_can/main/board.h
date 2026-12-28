#pragma once

/* IBMU_WIFI / IBMU/IBS board (ESP32-S3FH4R2).
 *
 * Only the CAN transceiver pins are used by this debug project. The
 * battery-monitor peripherals and the USB display host are intentionally
 * left unused.
 */
#define IBMU_CAN_TX_GPIO   5
#define IBMU_CAN_RX_GPIO   4
#define IBMU_CAN_STB_GPIO  45

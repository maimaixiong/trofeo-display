#pragma once

/* IBMU_WIFI / IBMU/IBS board (ESP32-S3FH4R2).
 *
 * Confirmed from IBMU_WIFI.pdf:
 *   - TJA1042T/3 CAN transceiver: CAN_RX=GPIO4, CAN_TX=GPIO5, STB=GPIO45
 *   - native USB: D-=GPIO19, D+=GPIO20 (J5, 1.25 mm 4-pin)
 *   - X1 pin 8 = 12 V, pin 7 = CAN0_L, pin 6 = CAN0_H, pin 5 = GND
 *   - X1 pin 4 = 24 V (battery measurement input; not required for the
 *     dashboard-only build)
 *
 * The original Arduino firmware is for a 24 V battery monitor. This project
 * uses the board only as a CAN dashboard; the battery-monitor peripherals are
 * ignored.
 */
#define IBMU_CAN_TX_GPIO   5
#define IBMU_CAN_RX_GPIO   4
#define IBMU_CAN_STB_GPIO  45

#define IBMU_I2C0_SDA_GPIO 21
#define IBMU_I2C0_SCL_GPIO 18
#define IBMU_I2C1_SDA_GPIO 34
#define IBMU_I2C1_SCL_GPIO 35

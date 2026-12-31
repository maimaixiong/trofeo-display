#pragma once

#include "esp_err.h"

/* Interactive USB-serial console CLI (status / send / mqtt status / can stats /
 * restart). The REPL runs in its own FreeRTOS task, so app_main is never
 * blocked; any console failure is logged and boot continues without the CLI.
 * No-op (returns ESP_OK) when CONFIG_WIFI_CAN_CONSOLE is disabled. */
esp_err_t console_start(void);
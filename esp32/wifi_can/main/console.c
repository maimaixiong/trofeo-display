#include "console.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "can_bus.h"
#include "mqtt.h"
#include "wifi.h"

#include "esp_console.h"
#include "esp_log.h"
#include "esp_system.h"
#include "sdkconfig.h"

static const char *TAG = "console";

#if CONFIG_WIFI_CAN_CONSOLE

static int cmd_status(int argc, char **argv) {
    (void)argc;
    (void)argv;

    can_obd_values_t obd;
    can_bus_get_obd(&obd);
    can_bus_status_t can;
    can_bus_get_status(&can);
    wifi_info_t wifi;
    wifi_get_info(&wifi);

    printf("OBD  : rpm=%.0f%s speed=%.0f%s coolant=%.0f%s voltage=%.1f%s\n",
           (double)obd.rpm, obd.rpm_valid ? "*" : "",
           (double)obd.speed_kmh, obd.speed_valid ? "*" : "",
           (double)obd.coolant_c, obd.coolant_valid ? "*" : "",
           (double)obd.voltage_v, obd.voltage_valid ? "*" : "");
    printf("       (* = value valid; last received seq=%lu)\n",
           (unsigned long)can_bus_latest_seq());
    printf("CAN  : state=%s rx=%lu tx=%lu errors=%lu obd_seen=%s\n",
           can.state,
           (unsigned long)can.rx_frames, (unsigned long)can.tx_frames,
           (unsigned long)(can.tx_errors + can.bus_errors),
           can.obd_seen ? "yes" : "no");
    printf("WiFi : mode=%s ssid=%s ip=%s connected=%s\n",
           wifi.mode, wifi.ssid, wifi.ip, wifi.connected ? "yes" : "no");
    printf("MQTT : connected=%s\n", mqtt_is_connected() ? "yes" : "no");
    printf("POLL : %s (interval=%lu ms)\n",
           can_bus_obd_poll_enabled() ? "on" : "off",
           (unsigned long)can_bus_obd_poll_interval_ms());
    return 0;
}

static int cmd_send(int argc, char **argv) {
    if (argc != 2) {
        printf("usage: send <can-frame>   e.g. send 7DF#02010C0000000000\n");
        return 1;
    }
    can_frame_t frame;
    char err[64] = {0};
    if (!can_frame_parse(argv[1], &frame, err, sizeof(err))) {
        printf("invalid frame: %s\n", err[0] != '\0' ? err : "parse error");
        return 1;
    }
    if (!can_bus_send(&frame)) {
        printf("send failed: TX queue full\n");
        return 1;
    }
    char text[48];
    can_frame_format(&frame, text, sizeof(text));
    printf("sent %s\n", text);
    return 0;
}

static int cmd_mqtt(int argc, char **argv) {
    if (argc != 2 || strcmp(argv[1], "status") != 0) {
        printf("usage: mqtt status\n");
        return 1;
    }
#if CONFIG_WIFI_CAN_MQTT_ENABLED
    printf("broker=%s:%d base_topic=%s connected=%s\n",
           CONFIG_WIFI_CAN_MQTT_BROKER, CONFIG_WIFI_CAN_MQTT_PORT,
           CONFIG_WIFI_CAN_MQTT_BASE_TOPIC,
           mqtt_is_connected() ? "yes" : "no");
#else
    printf("MQTT remote access disabled (menuconfig); connected=no\n");
#endif
    return 0;
}

static int cmd_can(int argc, char **argv) {
    if (argc != 2 || strcmp(argv[1], "stats") != 0) {
        printf("usage: can stats\n");
        return 1;
    }
    can_bus_status_t can;
    can_bus_get_status(&can);
    printf("state=%s rx=%lu tx=%lu\n",
           can.state, (unsigned long)can.rx_frames, (unsigned long)can.tx_frames);
    printf("tx_errors=%lu tx_queued=%lu tx_drops=%lu rx_missed=%lu\n",
           (unsigned long)can.tx_errors, (unsigned long)can.tx_queued,
           (unsigned long)can.tx_drops, (unsigned long)can.rx_missed);
    printf("bus_errors=%lu arb_lost=%lu obd_req=%lu obd_resp=%lu\n",
           (unsigned long)can.bus_errors, (unsigned long)can.arb_lost,
           (unsigned long)can.obd_requests, (unsigned long)can.obd_responses);
    printf("tx_err_ctr=%lu rx_err_ctr=%lu obd_seen=%s\n",
           (unsigned long)can.tx_error_counter,
           (unsigned long)can.rx_error_counter,
           can.obd_seen ? "yes" : "no");
    return 0;
}

static int cmd_restart(int argc, char **argv) {
    (void)argc;
    (void)argv;
    printf("restarting...\n");
    fflush(stdout);
    esp_restart();
    return 0; /* not reached */
}

static void cmd_wifi_print(void) {
    wifi_info_t wifi;
    wifi_get_info(&wifi);
    printf("WiFi : mode=%s ssid=%s ip=%s connected=%s\n",
           wifi.mode, wifi.ssid, wifi.ip, wifi.connected ? "yes" : "no");
    printf("       override=%s\n",
           wifi_override_active() ? "yes (NVS, applied at boot)" : "no (sdkconfig defaults)");
}

static int cmd_wifi(int argc, char **argv) {
    if (argc == 1 || (argc == 2 && strcmp(argv[1], "status") == 0)) {
        cmd_wifi_print();
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "clear") == 0) {
        esp_err_t err = wifi_cfg_clear();
        if (err != ESP_OK) {
            printf("clear failed: %s\n", esp_err_to_name(err));
            return 1;
        }
        printf("wifi config cleared (sdkconfig defaults), restarting to apply...\n");
        fflush(stdout);
        esp_restart();
        return 0; /* not reached */
    }
    if (argc == 4 && (strcmp(argv[1], "sta") == 0 || strcmp(argv[1], "ap") == 0)) {
        bool sta = strcmp(argv[1], "sta") == 0;
        if (argv[2][0] == '\0') {
            printf("ssid must not be empty\n");
            return 1;
        }
        if (strlen(argv[2]) > 32 || strlen(argv[3]) > 64) {
            printf("ssid must be <= 32 characters, password <= 64 characters\n");
            return 1;
        }
        esp_err_t err = sta ? wifi_save_sta(argv[2], argv[3])
                            : wifi_save_ap(argv[2], argv[3]);
        if (err != ESP_OK) {
            printf("save failed: %s\n", esp_err_to_name(err));
            return 1;
        }
        printf("%s '%s' saved, restarting to apply...\n",
               sta ? "STA" : "AP", argv[2]);
        fflush(stdout);
        esp_restart();
        return 0; /* not reached */
    }
    printf("usage: wifi | wifi status | wifi sta <ssid> <password> | "
           "wifi ap <ssid> <password> | wifi clear\n");
    return 1;
}

static int cmd_poll(int argc, char **argv) {
    if (argc == 1 || (argc == 2 && strcmp(argv[1], "status") == 0)) {
        printf("OBD poll: %s (interval=%lu ms)\n",
               can_bus_obd_poll_enabled() ? "on" : "off",
               (unsigned long)can_bus_obd_poll_interval_ms());
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "off") == 0) {
        can_bus_set_obd_poll_enabled(false);
        printf("OBD polling off\n");
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "on") == 0) {
        can_bus_set_obd_poll_enabled(true);
        printf("OBD polling on (interval=%lu ms)\n",
               (unsigned long)can_bus_obd_poll_interval_ms());
        return 0;
    }
    if (argc == 2) {
        char *end = NULL;
        unsigned long ms = strtoul(argv[1], &end, 10);
        if (end != argv[1] && *end == '\0' && ms <= 10000ul) {
            can_bus_set_obd_poll_interval_ms((uint32_t)ms);
            printf("OBD polling %s (interval=%lu ms)\n",
                   ms == 0ul ? "off" : "on",
                   (unsigned long)can_bus_obd_poll_interval_ms());
            return 0;
        }
    }
    printf("usage: poll [status|on|off|<ms>]\n");
    return 1;
}

static const esp_console_cmd_t s_commands[] = {
    {.command = "status",
     .help = "Show OBD, CAN, WiFi and MQTT status",
     .func = cmd_status},
    {.command = "send",
     .help = "Send one raw CAN frame (can-utils syntax)",
     .hint = "<can-frame>  e.g. 7DF#02010C0000000000",
     .func = cmd_send},
    {.command = "mqtt",
     .help = "MQTT bridge: mqtt status",
     .hint = "status",
     .func = cmd_mqtt},
    {.command = "can",
     .help = "CAN bridge: can stats",
     .hint = "stats",
     .func = cmd_can},
    {.command = "restart",
     .help = "Restart the device",
     .func = cmd_restart},
    {.command = "wifi",
     .help = "WiFi config: wifi status | wifi sta <ssid> <password> | "
             "wifi ap <ssid> <password> | wifi clear (restart to apply)",
     .hint = "status | sta <ssid> <password> | ap <ssid> <password> | clear",
     .func = cmd_wifi},
    {.command = "poll",
     .help = "OBD polling: poll [status|on|off|<ms>]",
     .hint = "status | on | off | <interval_ms>",
     .func = cmd_poll},
};

esp_err_t console_start(void) {
    esp_console_repl_t *repl = NULL;
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    repl_config.prompt = "myobd> ";
    esp_err_t err;

    /* The REPL creation spawns its own FreeRTOS task (esp_console_repl_task)
     * and returns immediately; esp_console_start_repl only wakes that task,
     * so app_main is never blocked. On any failure we log and continue: the
     * firmware must boot without the console. */
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
    esp_console_dev_usb_serial_jtag_config_t dev_config =
        ESP_CONSOLE_DEV_USB_SERIAL_JTAG_CONFIG_DEFAULT();
    err = esp_console_new_repl_usb_serial_jtag(&dev_config, &repl_config, &repl);
#elif CONFIG_ESP_CONSOLE_UART_DEFAULT || CONFIG_ESP_CONSOLE_UART_CUSTOM
    esp_console_dev_uart_config_t dev_config = ESP_CONSOLE_DEV_UART_CONFIG_DEFAULT();
    err = esp_console_new_repl_uart(&dev_config, &repl_config, &repl);
#else
    err = ESP_ERR_NOT_SUPPORTED;
#endif
    if (err != ESP_OK || repl == NULL) {
        ESP_LOGW(TAG, "console init failed (%s); continuing without CLI",
                 esp_err_to_name(err));
        return ESP_OK;
    }

    for (size_t i = 0; i < sizeof(s_commands) / sizeof(s_commands[0]); ++i) {
        err = esp_console_cmd_register(&s_commands[i]);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "command '%s' registration failed: %s",
                     s_commands[i].command, esp_err_to_name(err));
        }
    }

    err = esp_console_start_repl(repl);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "console start failed (%s); continuing without CLI",
                 esp_err_to_name(err));
        repl->del(repl);
        return ESP_OK;
    }

    ESP_LOGI(TAG, "serial console CLI ready on the USB serial port (type 'help')");
    return ESP_OK;
}

#else /* CONFIG_WIFI_CAN_CONSOLE not set */

esp_err_t console_start(void) {
    return ESP_OK; /* feature disabled: no-op */
}

#endif /* CONFIG_WIFI_CAN_CONSOLE */

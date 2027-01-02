idf_component_register(
    SRCS "main.c" "can_bus.c" "wifi.c" "web.c" "mqtt.c" "isotp.c" "uds.c" "console.c" "app_cfg.c"
    INCLUDE_DIRS "."
    EMBED_TXTFILES "index.html"
    PRIV_REQUIRES driver esp_driver_twai esp_driver_gpio esp_wifi esp_netif esp_event nvs_flash lwip esp_http_server esp_timer mqtt console
)
target_compile_options(${COMPONENT_LIB} PRIVATE -O2)

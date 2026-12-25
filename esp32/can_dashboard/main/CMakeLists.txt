idf_component_register(
    SRCS "main.c" "can_obd.c" "tdof_usb.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES usb esp_driver_twai esp_driver_gpio driver
)
target_compile_options(${COMPONENT_LIB} PRIVATE -O2)

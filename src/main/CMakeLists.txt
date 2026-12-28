idf_component_register(
    SRCS
        "main.c"
        "adc_sensor.c"
        "servo.c"
    INCLUDE_DIRS "."
    REQUIRES
        driver
        esp_adc
)

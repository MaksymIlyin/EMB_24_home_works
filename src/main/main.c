#include "app_config.h"
#include "adc_sensor.h"
#include "servo.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"
#include "esp_log.h"


static const char *TAG = "MAIN";

static int clamp_int(int value, int min_value, int max_value)
{
    if (value < min_value) {
        return min_value;
    }

    if (value > max_value) {
        return max_value;
    }

    return value;
}

// Convert one numeric range into another using integer arithmetic.
static int map_range(
    int value,
    int input_min,
    int input_max,
    int output_min,
    int output_max
)
{
    if (input_min >= input_max) {
        return output_min;
    }

    value = clamp_int(value, input_min, input_max);

    return output_min
        + (int)(((int64_t)(value - input_min) * (output_max - output_min))
                / (input_max - input_min));
}

void app_main(void)
{
    ESP_ERROR_CHECK(adc_sensor_init());
    ESP_ERROR_CHECK(servo_init());

    ESP_LOGI(TAG, "LDR-servo mini-project started");

    while (1) {
        int raw_value = 0;
        int voltage_mv = 0;

        ESP_ERROR_CHECK(
            adc_sensor_read_voltage(&voltage_mv, &raw_value)
        );

        const int angle_deg = map_range(
            voltage_mv,
            LIGHT_MIN_MV,
            LIGHT_MAX_MV,
            SERVO_MIN_ANGLE,
            SERVO_MAX_ANGLE
        );

        ESP_ERROR_CHECK(servo_set_angle(angle_deg));

        ESP_LOGI(
            TAG,
            "ADC raw: %d | Voltage: %d mV | Target angle: %d deg",
            raw_value,
            voltage_mv,
            angle_deg
        );

        vTaskDelay(pdMS_TO_TICKS(SUPERLOOP_DELAY_MS));
    }
}

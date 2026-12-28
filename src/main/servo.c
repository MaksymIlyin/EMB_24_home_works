#include "servo.h"

#include "app_config.h"

#include <stdint.h>

#include "esp_log.h"

static const char *TAG = "SERVO";

#define SERVO_PERIOD_US (1000000U / SERVO_FREQUENCY_HZ)
#define SERVO_DUTY_LEVELS (1U << SERVO_LEDC_RESOLUTION)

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

static uint32_t angle_to_pulse_us(int angle_deg)
{
    const int angle = clamp_int(
        angle_deg,
        SERVO_MIN_ANGLE,
        SERVO_MAX_ANGLE
    );

    const int angle_range = SERVO_MAX_ANGLE - SERVO_MIN_ANGLE;
    const uint32_t pulse_range = SERVO_MAX_PULSE_US - SERVO_MIN_PULSE_US;

    if (angle_range <= 0) {
        return SERVO_MIN_PULSE_US;
    }

    return SERVO_MIN_PULSE_US
        + ((uint32_t)(angle - SERVO_MIN_ANGLE) * pulse_range
           + (uint32_t)angle_range / 2U) / (uint32_t)angle_range;
}

static uint32_t pulse_us_to_duty(uint32_t pulse_us)
{
    return (pulse_us * SERVO_DUTY_LEVELS + SERVO_PERIOD_US / 2U)
        / SERVO_PERIOD_US;
}

esp_err_t servo_init(void)
{
    const ledc_timer_config_t timer_config = {
        .speed_mode = SERVO_LEDC_MODE,
        .timer_num = SERVO_LEDC_TIMER,
        .duty_resolution = SERVO_LEDC_RESOLUTION,
        .freq_hz = SERVO_FREQUENCY_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };

    esp_err_t err = ledc_timer_config(&timer_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "LEDC timer initialization failed: %s", esp_err_to_name(err));
        return err;
    }

    const ledc_channel_config_t channel_config = {
        .speed_mode = SERVO_LEDC_MODE,
        .channel = SERVO_LEDC_CHANNEL,
        .timer_sel = SERVO_LEDC_TIMER,
        .intr_type = LEDC_INTR_DISABLE,
        .gpio_num = SERVO_GPIO,
        .duty = 0,
        .hpoint = 0,
    };

    err = ledc_channel_config(&channel_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "LEDC channel initialization failed: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "Servo initialized on GPIO%d", (int)SERVO_GPIO);
    return ESP_OK;
}

esp_err_t servo_set_angle(int angle_deg)
{
    const int angle = clamp_int(
        angle_deg,
        SERVO_MIN_ANGLE,
        SERVO_MAX_ANGLE
    );

    const uint32_t pulse_us = angle_to_pulse_us(angle);
    const uint32_t duty = pulse_us_to_duty(pulse_us);

    esp_err_t err = ledc_set_duty(
        SERVO_LEDC_MODE,
        SERVO_LEDC_CHANNEL,
        duty
    );
    if (err != ESP_OK) {
        return err;
    }

    err = ledc_update_duty(
        SERVO_LEDC_MODE,
        SERVO_LEDC_CHANNEL
    );
    if (err != ESP_OK) {
        return err;
    }

    ESP_LOGI(
        TAG,
        "Angle: %d deg | Pulse: %lu us | Duty: %lu",
        angle,
        (unsigned long)pulse_us,
        (unsigned long)duty
    );

    return ESP_OK;
}

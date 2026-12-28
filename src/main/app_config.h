#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"

// -------------------- LDR / ADC --------------------

// ESP32-S3: ADC1_CHANNEL_8 corresponds to GPIO9.
#define LDR_ADC_UNIT          ADC_UNIT_1
#define LDR_ADC_CHANNEL       ADC_CHANNEL_8
#define LDR_ADC_ATTEN         ADC_ATTEN_DB_12
#define LDR_ADC_BITWIDTH      ADC_BITWIDTH_12

// -------------------- SERVO / LEDC --------------------

#define SERVO_GPIO            GPIO_NUM_14
#define SERVO_LEDC_MODE       LEDC_LOW_SPEED_MODE
#define SERVO_LEDC_TIMER      LEDC_TIMER_0
#define SERVO_LEDC_CHANNEL    LEDC_CHANNEL_0
#define SERVO_LEDC_RESOLUTION LEDC_TIMER_12_BIT
#define SERVO_FREQUENCY_HZ    50U

// Servo calibration. Confirm these pulse limits for your servo.
#define SERVO_MIN_ANGLE       10
#define SERVO_MAX_ANGLE       170
#define SERVO_MIN_PULSE_US    500U
#define SERVO_MAX_PULSE_US    2500U

// -------------------- SENSOR CALIBRATION --------------------

// Voltage limits used to map the LDR reading to the servo angle.
// Measure actual values in your circuit and adjust if necessary.
#define LIGHT_MIN_MV          50
#define LIGHT_MAX_MV          3000

// -------------------- SUPERLOOP --------------------

#define SUPERLOOP_DELAY_MS    100U

#endif

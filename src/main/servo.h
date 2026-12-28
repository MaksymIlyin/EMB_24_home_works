#ifndef SERVO_H
#define SERVO_H

#include "esp_err.h"

// Initialize LEDC timer and servo output channel.
esp_err_t servo_init(void);

// Set servo target angle. The input is clamped to configured limits.
esp_err_t servo_set_angle(int angle_deg);

#endif

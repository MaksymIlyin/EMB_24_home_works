#ifndef ADC_SENSOR_H
#define ADC_SENSOR_H

#include "esp_err.h"

// Initialize ADC one-shot driver and voltage calibration.
esp_err_t adc_sensor_init(void);

// Read calibrated voltage in millivolts.
// raw_value may be NULL if the raw ADC reading is not needed.
esp_err_t adc_sensor_read_voltage(int *voltage_mv, int *raw_value);

#endif

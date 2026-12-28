#include "adc_sensor.h"

#include "app_config.h"

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

static const char *TAG = "ADC_SENSOR";

static adc_oneshot_unit_handle_t s_adc_handle;
static adc_cali_handle_t s_adc_cali_handle;

esp_err_t adc_sensor_init(void)
{
    const adc_oneshot_unit_init_cfg_t unit_config = {
        .unit_id = LDR_ADC_UNIT,
    };

    esp_err_t err = adc_oneshot_new_unit(&unit_config, &s_adc_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize ADC unit: %s", esp_err_to_name(err));
        return err;
    }

    const adc_oneshot_chan_cfg_t channel_config = {
        .atten = LDR_ADC_ATTEN,
        .bitwidth = LDR_ADC_BITWIDTH,
    };

    err = adc_oneshot_config_channel(
        s_adc_handle,
        LDR_ADC_CHANNEL,
        &channel_config
    );
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure ADC channel: %s", esp_err_to_name(err));
        return err;
    }

    const adc_cali_curve_fitting_config_t cali_config = {
        .unit_id = LDR_ADC_UNIT,
        .chan = LDR_ADC_CHANNEL,
        .atten = LDR_ADC_ATTEN,
        .bitwidth = LDR_ADC_BITWIDTH,
    };

    err = adc_cali_create_scheme_curve_fitting(
        &cali_config,
        &s_adc_cali_handle
    );
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "ADC calibration initialization failed: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "ADC initialized");
    return ESP_OK;
}

esp_err_t adc_sensor_read_voltage(int *voltage_mv, int *raw_value)
{
    if (voltage_mv == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    int raw = 0;

    esp_err_t err = adc_oneshot_read(
        s_adc_handle,
        LDR_ADC_CHANNEL,
        &raw
    );
    if (err != ESP_OK) {
        return err;
    }

    err = adc_cali_raw_to_voltage(
        s_adc_cali_handle,
        raw,
        voltage_mv
    );
    if (err != ESP_OK) {
        return err;
    }

    if (raw_value != NULL) {
        *raw_value = raw;
    }

    return ESP_OK;
}

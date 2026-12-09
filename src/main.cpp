#include <cstdint>

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {

constexpr const char* kTag = "servo";

// GPIO
constexpr gpio_num_t kServoGpio = GPIO_NUM_7;

// ADC: GPIO4 = ADC1_CHANNEL_3
constexpr adc_unit_t kAdcUnit = ADC_UNIT_1;
constexpr adc_channel_t kPotChannel = ADC_CHANNEL_3;

// Межі потенціометра для спільного робочого діапазону.
// За потреби відкоригувати після калібрування.
constexpr int kPotMinRaw = 500;
constexpr int kPotMaxRaw = 3500;

// Кути сервоприводу
constexpr int kMinAngle = 0;
constexpr int kMaxAngle = 180;

// LEDC
constexpr ledc_mode_t kMode = LEDC_LOW_SPEED_MODE;
constexpr ledc_timer_t kTimer = LEDC_TIMER_0;
constexpr ledc_channel_t kChannel = LEDC_CHANNEL_0;
constexpr ledc_timer_bit_t kResolution = LEDC_TIMER_14_BIT;

constexpr uint32_t kFrequencyHz = 50;
constexpr uint32_t kPeriodUs = 1'000'000U / kFrequencyHz;
constexpr uint32_t kPeriodTicks = 1U << kResolution;

// Імпульси сервоприводу
constexpr uint32_t kMinPulseUs = 500;
constexpr uint32_t kMaxPulseUs = 2500;

// Період опитування
constexpr uint32_t kUpdatePeriodMs = 50;

adc_oneshot_unit_handle_t adcHandle = nullptr;

// Перетворення мікросекунд у LEDC ticks
uint32_t pulse_to_ticks(uint32_t pulse_us)
{
    return (pulse_us * kPeriodTicks + kPeriodUs / 2U) / kPeriodUs;
}

// Перетворення кута в імпульс PWM
uint32_t angle_to_pulse(int angle)
{
    if (angle < kMinAngle) angle = kMinAngle;
    if (angle > kMaxAngle) angle = kMaxAngle;

    return kMinPulseUs +
        (static_cast<uint32_t>(angle) * (kMaxPulseUs - kMinPulseUs) + 90U) / 180U;
}

// Ініціалізація сервоприводу
void init_servo()
{
    ledc_timer_config_t timer{};
    timer.speed_mode = kMode;
    timer.duty_resolution = kResolution;
    timer.timer_num = kTimer;
    timer.freq_hz = kFrequencyHz;
    timer.clk_cfg = LEDC_USE_APB_CLK;

    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    ledc_channel_config_t channel{};
    channel.gpio_num = kServoGpio;
    channel.speed_mode = kMode;
    channel.channel = kChannel;
    channel.intr_type = LEDC_INTR_DISABLE;
    channel.timer_sel = kTimer;
    channel.duty = pulse_to_ticks(1500);
    channel.hpoint = 0;

    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

// Встановлення кута сервоприводу
void set_angle(int angle)
{
    const uint32_t pulse_us = angle_to_pulse(angle);
    const uint32_t duty = pulse_to_ticks(pulse_us);

    ESP_ERROR_CHECK(
        ledc_set_duty(kMode, kChannel, duty)
    );

    ESP_ERROR_CHECK(
        ledc_update_duty(kMode, kChannel)
    );
}

// Ініціалізація ADC
void init_adc()
{
    adc_oneshot_unit_init_cfg_t unitConfig{};
    unitConfig.unit_id = kAdcUnit;

    ESP_ERROR_CHECK(
        adc_oneshot_new_unit(&unitConfig, &adcHandle)
    );

    adc_oneshot_chan_cfg_t channelConfig{};
    channelConfig.bitwidth = ADC_BITWIDTH_12;
    channelConfig.atten = ADC_ATTEN_DB_12;

    ESP_ERROR_CHECK(
        adc_oneshot_config_channel(
            adcHandle,
            kPotChannel,
            &channelConfig
        )
    );
}

// Зчитування потенціометра
int read_potentiometer()
{
    int raw = 0;

    ESP_ERROR_CHECK(
        adc_oneshot_read(adcHandle, kPotChannel, &raw)
    );

    return raw;
}

// Перетворення ADC у кут
int raw_to_angle(int raw)
{
    // Обрізання діапазону потенціометра
    if (raw < kPotMinRaw) raw = kPotMinRaw;
    if (raw > kPotMaxRaw) raw = kPotMaxRaw;

    const int rawRange = kPotMaxRaw - kPotMinRaw;

    if (rawRange <= 0) {
        return kMinAngle;
    }

    // Лінійне перетворення 1:1
    return kMinAngle + ((raw - kPotMinRaw) * (kMaxAngle - kMinAngle) + rawRange / 2) / rawRange;
}

} // namespace

extern "C" void app_main()
{
    init_servo();
    init_adc();

    ESP_LOGI(kTag, "Servo and potentiometer initialized");

    while (true) {

        const int raw = read_potentiometer();

        const int angle = raw_to_angle(raw);

        set_angle(angle);

        ESP_LOGI(
            kTag,
            "ADC: %4d | Angle from left: %3d deg",
            raw,
            angle
        );

        vTaskDelay(pdMS_TO_TICKS(kUpdatePeriodMs));
    }
}

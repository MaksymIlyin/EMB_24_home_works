#include "encoder.h"

#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_err.h"

#define ENCODER_CLK GPIO_NUM_4
#define ENCODER_DT  GPIO_NUM_5

#define ENCODER_SAMPLE_US 1000

static int previous_state;
static int encoder_counter;

static volatile int32_t encoder_steps;

static esp_timer_handle_t encoder_timer;

static const int8_t encoder_table[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

static void encoder_timer_callback(void *arg)
{
    int clk = gpio_get_level(ENCODER_CLK);
    int dt = gpio_get_level(ENCODER_DT);

    int current_state = (clk << 1) | dt;

    int index = (previous_state << 2) | current_state;

    encoder_counter += encoder_table[index];

    previous_state = current_state;

    if (encoder_counter >= 4) {

        __atomic_add_fetch(&encoder_steps, 1, __ATOMIC_RELAXED);

        encoder_counter = 0;
    }
    else if (encoder_counter <= -4) {

        __atomic_sub_fetch(&encoder_steps, 1, __ATOMIC_RELAXED);

        encoder_counter = 0;
    }
}

void encoder_init(void)
{
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << ENCODER_CLK) | (1ULL << ENCODER_DT),

        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&config));

    previous_state = (gpio_get_level(ENCODER_CLK) << 1) | gpio_get_level(ENCODER_DT);

    encoder_counter = 0;
    encoder_steps = 0;

    const esp_timer_create_args_t timer_args = {
        .callback = encoder_timer_callback,
        .arg = NULL,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "encoder_timer"
    };

    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &encoder_timer));

    ESP_ERROR_CHECK(esp_timer_start_periodic(encoder_timer, ENCODER_SAMPLE_US));
}

int32_t encoder_get_steps(void)
{
    return __atomic_exchange_n(&encoder_steps, 0, __ATOMIC_RELAXED);
}

void encoder_clear_steps(void)
{
    __atomic_store_n(&encoder_steps, 0, __ATOMIC_RELAXED);
}

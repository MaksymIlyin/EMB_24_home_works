#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "freertos/FreeRTOS.h"

#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_err.h"

#include "encoder.h"
#include "safe.h"

// --------------------------------------------------
// GPIO
// --------------------------------------------------

#define ENCODER_SW GPIO_NUM_6

#define RED_LED    GPIO_NUM_15
#define GREEN_LED  GPIO_NUM_16

// --------------------------------------------------
// CONFIGURATION
// --------------------------------------------------

#define PIN_LENGTH 4
#define MAX_ATTEMPTS 3

#define BUTTON_DEBOUNCE_US 30000

static const uint8_t correct_pin[PIN_LENGTH] = {2, 5, 8, 0};

// --------------------------------------------------
// STATES
// --------------------------------------------------

typedef enum {
    SAFE_LOCKED,
    SAFE_UNLOCKED,
    SAFE_BLOCKED
} safe_state_t;

typedef enum {
    DIRECTION_NONE,
    DIRECTION_CW,
    DIRECTION_CCW
} encoder_direction_t;

static safe_state_t safe_state = SAFE_LOCKED;

static encoder_direction_t last_direction = DIRECTION_NONE;

// --------------------------------------------------
// PIN VARIABLES
// --------------------------------------------------

static uint8_t entered_pin[PIN_LENGTH] = {0};

static uint8_t current_digit = 0;
static uint8_t current_position = 0;

static int attempts_remaining = MAX_ATTEMPTS;

// --------------------------------------------------
// BUTTON VARIABLES
// --------------------------------------------------

static int button_raw_state = 1;
static int button_stable_state = 1;

static int64_t button_last_change = 0;

// --------------------------------------------------
// DISPLAY
// --------------------------------------------------

static void display_pin(void)
{
    printf("\rEnter PIN: ");

    for (int i = 0; i < PIN_LENGTH; i++) {

        if (i < current_position) {
            printf("%d ", entered_pin[i]);
        }
        else if (i == current_position) {
            printf("%d ", current_digit);
        }
        else {
            printf("_ ");
        }
    }

    printf("   ");
    fflush(stdout);
}

// --------------------------------------------------
// LED CONTROL
// --------------------------------------------------

static void leds_update(void)
{
    gpio_set_level(
        RED_LED,
        safe_state != SAFE_UNLOCKED
    );

    gpio_set_level(
        GREEN_LED,
        safe_state == SAFE_UNLOCKED
    );
}

// --------------------------------------------------
// PIN MANAGEMENT
// --------------------------------------------------

static void pin_clear(void)
{
    for (int i = 0; i < PIN_LENGTH; i++) {
        entered_pin[i] = 0;
    }

    current_position = 0;
    current_digit = 0;

    last_direction = DIRECTION_NONE;

    encoder_clear_steps();

    display_pin();
}

static void safe_unlock(void)
{
    safe_state = SAFE_UNLOCKED;

    leds_update();

    printf("\n\n");
    printf("==============================\n");
    printf("       SAFE UNLOCKED!\n");
    printf("==============================\n");
}

static void safe_block(void)
{
    safe_state = SAFE_BLOCKED;

    leds_update();

    printf("\n\n");
    printf("==============================\n");
    printf("        SAFE BLOCKED!\n");
    printf("==============================\n");

    printf("Restart ESP32 to unlock.\n");
}

static void pin_check(void)
{
    bool correct = true;

    for (int i = 0; i < PIN_LENGTH; i++) {

        if (entered_pin[i] != correct_pin[i]) {
            correct = false;
            break;
        }
    }

    if (correct) {
        safe_unlock();
        return;
    }

    attempts_remaining--;

    printf("\nWRONG PIN!\n");
    printf("Attempts remaining: %d\n", attempts_remaining);

    if (attempts_remaining <= 0) {
        safe_block();
        return;
    }

    pin_clear();
}

static void pin_confirm(void)
{
    if (safe_state != SAFE_LOCKED) {
        return;
    }

    entered_pin[current_position] = current_digit;

    printf("\nDigit %d confirmed: %d\n",
           current_position + 1,
           current_digit);

    current_position++;

    if (current_position >= PIN_LENGTH) {
        pin_check();
        return;
    }

    current_digit = 0;

    display_pin();
}

// --------------------------------------------------
// ENCODER PROCESSING
// --------------------------------------------------

static void encoder_step(encoder_direction_t direction)
{
    if (safe_state != SAFE_LOCKED) {
        return;
    }

    if (last_direction == DIRECTION_NONE) {

        last_direction = direction;

        current_digit = 1;

        display_pin();

        return;
    }

    if (direction != last_direction) {

        last_direction = direction;

        pin_confirm();

        return;
    }

    current_digit++;

    if (current_digit > 9) {
        current_digit = 0;
    }

    display_pin();
}

static void encoder_process(void)
{
    int32_t steps = encoder_get_steps();

    if (safe_state != SAFE_LOCKED) {
        return;
    }

    while (steps > 0) {

        encoder_step(DIRECTION_CW);
        steps--;
    }

    while (steps < 0) {

        encoder_step(DIRECTION_CCW);
        steps++;
    }
}

// --------------------------------------------------
// BUTTON PROCESSING
// --------------------------------------------------

static void button_read(void)
{
    int current_state = gpio_get_level(ENCODER_SW);
    int64_t now = esp_timer_get_time();

    if (current_state != button_raw_state) {

        button_raw_state = current_state;
        button_last_change = now;
    }

    if (current_state != button_stable_state &&
        (now - button_last_change) >= BUTTON_DEBOUNCE_US) {

        button_stable_state = current_state;

        if (button_stable_state == 0) {

            if (safe_state != SAFE_LOCKED) {
                return;
            }

            attempts_remaining--;

            printf("\nPIN RESET!\n");
            printf("Attempts remaining: %d\n", attempts_remaining);

            if (attempts_remaining <= 0) {
                safe_block();
                return;
            }

            pin_clear();
        }
    }
}

// --------------------------------------------------
// PUBLIC FUNCTIONS
// --------------------------------------------------

void safe_init(void)
{
    gpio_config_t button_config = {
        .pin_bit_mask = (1ULL << ENCODER_SW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&button_config));

    gpio_config_t led_config = {
        .pin_bit_mask =
            (1ULL << RED_LED) |
            (1ULL << GREEN_LED),

        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&led_config));

    button_raw_state = gpio_get_level(ENCODER_SW);
    button_stable_state = button_raw_state;

    button_last_change = esp_timer_get_time();

    safe_state = SAFE_LOCKED;

    leds_update();

    printf("\n");
    printf("==============================\n");
    printf("       ELECTRONIC SAFE\n");
    printf("==============================\n");

    printf("Status: LOCKED\n");
    printf("Attempts: %d\n", attempts_remaining);
    printf("PIN length: %d\n", PIN_LENGTH);

    display_pin();
}

void safe_process(void)
{
    if (safe_state != SAFE_LOCKED) {
        return;
    }

    encoder_process();
    button_read();
}

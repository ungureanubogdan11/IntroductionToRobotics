#include "hardware.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_check.h"
#include "esp_timer.h"

static const gpio_num_t buttons[] = {GPIO_NUM_32, GPIO_NUM_33, GPIO_NUM_4, GPIO_NUM_16};
static const gpio_num_t request_leds[] = {GPIO_NUM_13, GPIO_NUM_14, GPIO_NUM_25};
static const gpio_num_t movement_led = GPIO_NUM_26;
static const gpio_num_t buzzer = GPIO_NUM_17;
static const gpio_num_t data = GPIO_NUM_23, clock_pin = GPIO_NUM_18, latch = GPIO_NUM_22;
static const bool common_anode = false;

int64_t now_ms(void)
{
    return esp_timer_get_time() / 1000;
}

void hardware_init(void)
{
    gpio_config_t inputs = {
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config_t outputs = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << movement_led) | (1ULL << data) |
                        (1ULL << clock_pin) | (1ULL << latch),
    };
    for (int i = 0; i < BUTTON_COUNT; ++i) inputs.pin_bit_mask |= 1ULL << buttons[i];
    for (int i = 0; i < FLOOR_COUNT; ++i) outputs.pin_bit_mask |= 1ULL << request_leds[i];
    ESP_ERROR_CHECK(gpio_config(&inputs));
    ESP_ERROR_CHECK(gpio_config(&outputs));

    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 1000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ledc_channel_config_t channel = {
        .gpio_num = buzzer,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .intr_type = LEDC_INTR_DISABLE,
        .duty = 0,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
}

bool button_down(int index)
{
    return gpio_get_level(buttons[index]) == 0;
}

void show_floor(int floor, bool point)
{
    // A B C D E F G DP
    static const uint8_t digits[] = {0x60, 0xDA, 0xF2};
    uint8_t pattern = digits[floor - 1] | (point ? 1u : 0u);
    if (common_anode) pattern = (uint8_t)~pattern;

    gpio_set_level(latch, 0);
    for (int bit = 0; bit < 8; ++bit) {
        gpio_set_level(clock_pin, 0);
        gpio_set_level(data, (pattern >> bit) & 1u);
        gpio_set_level(clock_pin, 1);
    }
    gpio_set_level(latch, 1);
}

void show_requests(unsigned mask)
{
    for (int i = 0; i < FLOOR_COUNT; ++i) {
        gpio_set_level(request_leds[i], (mask >> i) & 1u);
    }
}

void show_movement(bool on)
{
    gpio_set_level(movement_led, on);
}

void buzzer_frequency(unsigned hz)
{
    if (hz) {
        ESP_ERROR_CHECK(ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, hz));
    }
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, hz ? 512 : 0));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

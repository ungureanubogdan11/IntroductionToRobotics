#include "hardware.h"

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace
{
    // lcd pins
    constexpr gpio_num_t LCD_RS = GPIO_NUM_23;
    constexpr gpio_num_t LCD_E = GPIO_NUM_22;
    constexpr gpio_num_t LCD_DATA[] = {GPIO_NUM_21, GPIO_NUM_19, GPIO_NUM_18, GPIO_NUM_17};

    // ultrasonic pins
    constexpr gpio_num_t TRIG_PIN = GPIO_NUM_14;
    constexpr gpio_num_t ECHO_PIN = GPIO_NUM_27;

    // photoresistor pin
    constexpr adc_channel_t LDR_CHANNEL = ADC_CHANNEL_6; // GPIO34

    // buzzer
    constexpr gpio_num_t BUZZER_PIN = GPIO_NUM_26;

    // joystick pins
    constexpr adc_channel_t X_CHAN = ADC_CHANNEL_4; // GPIO32
    constexpr adc_channel_t Y_CHAN = ADC_CHANNEL_5; // GPIO33
    constexpr gpio_num_t SW_GPIO = GPIO_NUM_25;

    constexpr int64_t ECHO_TIMEOUT_US = 30000;

    adc_oneshot_unit_handle_t adc;

    constexpr int ADC_CENTER = 2048;

    // Hysteresis offsets from center (enter threshold > release threshold)
    constexpr int AXIS_ON_OFFSET = 750;  // Must push past 2798 (up) or 1298 (down) to activate
    constexpr int AXIS_OFF_OFFSET = 400; // Must return inside 2448 (up) or 1648 (down) to release

    bool up_active = false;
    bool down_active = false;

    // Optional switch debounce / hysteresis state (milliseconds)
    constexpr int64_t SW_DEBOUNCE_US = 30000; // 30 ms settle window
    bool sw_stable_pressed = false;
    bool sw_last_raw_pressed = false;
    int64_t sw_last_change_us = 0;

    int readAxisRaw(adc_channel_t channel)
    {
        int raw = 0;
        ESP_ERROR_CHECK(adc_oneshot_read(adc, channel, &raw));
        return raw;
    }

    void lcdWriteNibble(uint8_t value)
    {
        for (int i = 0; i < 4; ++i)
        {
            gpio_set_level(LCD_DATA[i], (value >> i) & 1);
        }
        esp_rom_delay_us(5);
        gpio_set_level(LCD_E, 1);
        esp_rom_delay_us(5);
        gpio_set_level(LCD_E, 0);
        esp_rom_delay_us(5);
    }

    void lcdWriteByte(uint8_t value, bool data)
    {
        gpio_set_level(LCD_RS, data);
        lcdWriteNibble(value >> 4);
        lcdWriteNibble(value & 0x0F);
        esp_rom_delay_us(100);
    }

    void lcdCommand(uint8_t command)
    {
        lcdWriteByte(command, false);
        if (command == 0x01 || command == 0x02)
        {
            esp_rom_delay_us(2000);
        }
    }

    void configureLcd()
    {
        gpio_config_t config = {};
        config.pin_bit_mask = (1ULL << LCD_RS) | (1ULL << LCD_E);
        for (gpio_num_t pin : LCD_DATA)
        {
            config.pin_bit_mask |= 1ULL << pin;
        }
        config.mode = GPIO_MODE_OUTPUT;
        ESP_ERROR_CHECK(gpio_config(&config));
        gpio_set_level(LCD_RS, 0);
        gpio_set_level(LCD_E, 0);

        vTaskDelay(pdMS_TO_TICKS(50));
        lcdWriteNibble(0x03);
        esp_rom_delay_us(5000);
        lcdWriteNibble(0x03);
        esp_rom_delay_us(5000);
        lcdWriteNibble(0x03);
        esp_rom_delay_us(200);
        lcdWriteNibble(0x02);
        esp_rom_delay_us(50);
        lcdCommand(0x28); // 4-bit mode, two lines
        lcdCommand(0x08); // Display off during setup
        lcdClear();
        lcdCommand(0x06); // Advance cursor after writing
        lcdCommand(0x0C); // Display on, cursor hidden
    }

    void initUltrasonic()
    {
        gpio_config_t trigConfig = {};
        trigConfig.pin_bit_mask = 1ULL << TRIG_PIN;
        trigConfig.mode = GPIO_MODE_OUTPUT;
        ESP_ERROR_CHECK(gpio_config(&trigConfig));
        gpio_config_t echoConfig = {};
        echoConfig.pin_bit_mask = 1ULL << ECHO_PIN;
        echoConfig.mode = GPIO_MODE_INPUT;
        ESP_ERROR_CHECK(gpio_config(&echoConfig));
        gpio_set_level(TRIG_PIN, 0);
    }

    void initPhotoresistor()
    {
        adc_oneshot_unit_init_cfg_t unit = {};
        unit.unit_id = ADC_UNIT_1;
        ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit, &adc));
        adc_oneshot_chan_cfg_t channel = {};
        channel.bitwidth = ADC_BITWIDTH_12;
        channel.atten = ADC_ATTEN_DB_12;
        ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, LDR_CHANNEL, &channel));
    }

    void initBuzzer()
    {
        ledc_timer_config_t timer = {};
        timer.speed_mode = LEDC_LOW_SPEED_MODE;
        timer.timer_num = LEDC_TIMER_0;
        timer.duty_resolution = LEDC_TIMER_10_BIT;
        timer.freq_hz = 1000;
        timer.clk_cfg = LEDC_AUTO_CLK;
        ESP_ERROR_CHECK(ledc_timer_config(&timer));

        ledc_channel_config_t channel = {};
        channel.gpio_num = BUZZER_PIN;
        channel.speed_mode = LEDC_LOW_SPEED_MODE;
        channel.channel = LEDC_CHANNEL_0;
        channel.timer_sel = LEDC_TIMER_0;
        channel.duty = 0; // Start silent
        ESP_ERROR_CHECK(ledc_channel_config(&channel));
    }

    void initJoystick()
    {
        gpio_config_t sw_cfg = {};
        sw_cfg.pin_bit_mask = (1ULL << SW_GPIO);
        sw_cfg.mode = GPIO_MODE_INPUT;
        sw_cfg.pull_up_en = GPIO_PULLUP_ENABLE;
        sw_cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
        sw_cfg.intr_type = GPIO_INTR_DISABLE;
        ESP_ERROR_CHECK(gpio_config(&sw_cfg));

        adc_oneshot_chan_cfg_t chan_cfg = {};
        chan_cfg.bitwidth = ADC_BITWIDTH_12;
        chan_cfg.atten = ADC_ATTEN_DB_12;
        ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, X_CHAN, &chan_cfg));
        ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, Y_CHAN, &chan_cfg));
    }

} // namespace

void initHardware()
{
    configureLcd();
    initUltrasonic();
    initPhotoresistor();
    initBuzzer();
    initJoystick();
}

void lcdClear()
{
    lcdCommand(0x01);
}

void lcdData(uint8_t value)
{
    lcdWriteByte(value, true);
}

void lcdSetCursor(uint8_t column, uint8_t row)
{
    if (column < 16 && row < 2)
    {
        lcdCommand((row == 0 ? 0x80 : 0xC0) + column);
    }
}

void lcdPrint(const char *text)
{
    while (*text)
    {
        lcdData(static_cast<uint8_t>(*text++));
    }
}

void lcdCreateChar(uint8_t slot, const uint8_t pattern[8])
{
    if (slot >= 8)
        return;
    lcdCommand(0x40 | (slot << 3));
    for (int i = 0; i < 8; ++i)
    {
        lcdData(pattern[i] & 0x1F);
    }
    lcdSetCursor(0, 0); // Return to display memory
}

bool measureDistanceCm(float &distanceCm)
{
    // Avoid starting if ECHO is already HIGH.
    if (gpio_get_level(ECHO_PIN) == 1)
    {
        return false;
    }
    // Generate a 10 us trigger pulse.
    gpio_set_level(TRIG_PIN, 0);
    esp_rom_delay_us(2);
    gpio_set_level(TRIG_PIN, 1);
    esp_rom_delay_us(10);
    gpio_set_level(TRIG_PIN, 0);
    // Wait for ECHO to become HIGH.
    int64_t start = esp_timer_get_time();
    while (gpio_get_level(ECHO_PIN) == 0)
    {
        if (esp_timer_get_time() - start > ECHO_TIMEOUT_US)
        {
            return false;
        }
    }
    // Measure the HIGH pulse duration.
    int64_t pulseStart = esp_timer_get_time();
    while (gpio_get_level(ECHO_PIN) == 1)
    {
        if (esp_timer_get_time() - pulseStart > ECHO_TIMEOUT_US)
        {
            return false;
        }
    }
    int64_t durationUs = esp_timer_get_time() - pulseStart;
    // Speed of sound: approximately 0.0343 cm/us.
    distanceCm = durationUs * 0.0343f / 2.0f;
    return distanceCm >= 2.0f && distanceCm <= 400.0f;
}

int readLight()
{
    int raw = 0;
    ESP_ERROR_CHECK(adc_oneshot_read(adc, LDR_CHANNEL, &raw));
    return raw;
}

void buzzerStart(uint32_t frequencyHz)
{
    if (frequencyHz == 0)
    {
        buzzerStop();
        return;
    }
    ESP_ERROR_CHECK(ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, frequencyHz));
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

void buzzerStop()
{
    ESP_ERROR_CHECK(ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0));
}

bool joystickUp()
{
    int raw = readAxisRaw(X_CHAN);

    if (!up_active && raw > (ADC_CENTER + AXIS_ON_OFFSET))
    {
        up_active = true;
    }
    else if (up_active && raw < (ADC_CENTER + AXIS_OFF_OFFSET))
    {
        up_active = false;
    }

    return up_active;
}

bool joystickDown()
{
    int raw = readAxisRaw(X_CHAN);

    if (!down_active && raw < (ADC_CENTER - AXIS_ON_OFFSET))
    {
        down_active = true;
    }
    else if (down_active && raw > (ADC_CENTER - AXIS_OFF_OFFSET))
    {
        down_active = false;
    }

    return down_active;
}

bool joystickPressed()
{
    bool raw_pressed = (gpio_get_level(SW_GPIO) == 0);
    int64_t now = esp_timer_get_time();

    if (raw_pressed != sw_last_raw_pressed)
    {
        sw_last_raw_pressed = raw_pressed;
        sw_last_change_us = now;
    }

    if ((now - sw_last_change_us) >= SW_DEBOUNCE_US)
    {
        sw_stable_pressed = raw_pressed;
    }

    return sw_stable_pressed;
}

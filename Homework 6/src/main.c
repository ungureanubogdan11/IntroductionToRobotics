#include "hardware.h"
#include "elevator.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

enum { DEBOUNCE_MS = 35, LONG_PRESS_MS = 1500 };
static QueueHandle_t events;

typedef struct {
    bool raw, stable, long_sent;
    int64_t changed_at, pressed_at;
} Button;

static void send_event(ButtonEvent event)
{
    xQueueSend(events, &event, portMAX_DELAY);
}

static void input_task(void *arg)
{
    (void)arg;
    Button keys[BUTTON_COUNT] = {0};
    ESP_LOGI("INPUT", "Button scanner on core %d", (int)xPortGetCoreID());
    for (;;) {
        int64_t now = now_ms();
        for (int i = 0; i < BUTTON_COUNT; ++i) {
            Button *key = &keys[i];
            bool down = button_down(i);
            if (down != key->raw) {
                key->raw = down;
                key->changed_at = now;
            }
            if (down != key->stable && now - key->changed_at >= DEBOUNCE_MS) {
                key->stable = down;
                if (down) {
                    key->pressed_at = now;
                    key->long_sent = false;
                    if (i < FLOOR_COUNT) send_event((ButtonEvent)(i + 1));
                } else if (i == FLOOR_COUNT && !key->long_sent) {
                    send_event(DOOR_TAP);
                }
            }
            if (i == FLOOR_COUNT && down && key->stable && !key->long_sent &&
                now - key->pressed_at >= LONG_PRESS_MS) {
                key->long_sent = true;
                send_event(EMERGENCY_HOLD);
            }
        }
        vTaskDelay(1);
    }
}

static void controller_task(void *arg)
{
    (void)arg;
    ESP_LOGI("ELEVATOR", "Controller on core %d", (int)xPortGetCoreID());
    elevator_start(now_ms());
    for (;;) {
        ButtonEvent event;
        if (xQueueReceive(events, &event, 1) == pdTRUE) {
            elevator_event(event, now_ms());
        }
        elevator_tick(now_ms());
    }
}

void app_main(void)
{
    hardware_init();
    events = xQueueCreate(32, sizeof(ButtonEvent));
    ESP_ERROR_CHECK(events ? ESP_OK : ESP_ERR_NO_MEM);
    BaseType_t ok = xTaskCreatePinnedToCore(controller_task, "elevator", 4096, NULL, 5, NULL, 1);
    ESP_ERROR_CHECK(ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
    ok = xTaskCreatePinnedToCore(input_task, "buttons", 3072, NULL, 4, NULL, 0);
    ESP_ERROR_CHECK(ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}

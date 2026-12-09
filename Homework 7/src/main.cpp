#include "hardware.h"
#include "game.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static constexpr const char* TAG = "GAME";

extern "C" void app_main() {
    initHardware();
    initGame();

    while (true) {
        updateGame();
        vTaskDelay(1); // yield for one tick
    }
}
#pragma once

#include <stdint.h>

typedef enum {
    REQUEST_1 = 1, REQUEST_2, REQUEST_3, DOOR_TAP, EMERGENCY_HOLD
} ButtonEvent;

void elevator_start(int64_t now);
void elevator_event(ButtonEvent event, int64_t now);
void elevator_tick(int64_t now);

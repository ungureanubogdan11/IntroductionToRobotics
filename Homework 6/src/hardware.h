#pragma once

#include <stdbool.h>
#include <stdint.h>

enum { FLOOR_COUNT = 3, BUTTON_COUNT = 4 };

void hardware_init(void);
int64_t now_ms(void);
bool button_down(int index);
void show_floor(int floor, bool point);
void show_requests(unsigned mask);
void show_movement(bool on);
void buzzer_frequency(unsigned hz);

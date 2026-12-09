#pragma once

#include <stdint.h>

void initHardware();


void lcdSetCursor(uint8_t column, uint8_t row);
void lcdPrint(const char *text);
void lcdClear();
void lcdCreateChar(uint8_t slot, const uint8_t pattern[8]);
void lcdData(uint8_t value);  

bool measureDistanceCm(float &distanceCm);
int readLight();  


void buzzerStart(uint32_t frequencyHz);
void buzzerStop();

bool joystickUp();
bool joystickDown();
bool joystickPressed();

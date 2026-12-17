#pragma once
#include <stdint.h>

constexpr int LOW = 0;
constexpr int HIGH = 1;
constexpr int INPUT_PULLUP = 2;
constexpr int INPUT_PULLDOWN = 3;
constexpr int OUTPUT_OPEN_DRAIN = 4;
void pinMode(uint8_t pin, int mode);
void digitalWrite(uint8_t pin, int value);
int digitalRead(uint8_t pin);
int analogRead(uint8_t pin);
void analogReadResolution(int bits);
uint32_t millis();
void delay(uint32_t ms);
void delayMicroseconds(uint32_t us);

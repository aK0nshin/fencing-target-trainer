#include <Arduino.h>
#include <assert.h>
#include <stdio.h>
#include "config.h"
#include "scoreboard.h"

void setup();
void loop();

static uint32_t clockMs;
static int modes[64];
static int outputs[64];
static bool closed[config::ZONE_COUNT];
static bool startHigh;
static int adc = 2048;
static int resolution;
static int begins;
static trainer::Trainer observed;

void pinMode(uint8_t pin, int mode) { assert(pin < 64); modes[pin] = mode; }
void digitalWrite(uint8_t pin, int value) { assert(pin < 64); outputs[pin] = value; }
int digitalRead(uint8_t pin) {
    if (pin == config::START_PIN) {
        assert(modes[pin] == INPUT_PULLDOWN);
        return startHigh ? HIGH : LOW;
    }
    for (uint8_t i = 0; i < config::ZONE_COUNT; ++i) {
        if (pin != config::ZONES[i].detector) continue;
        assert(modes[pin] == INPUT_PULLUP);
        assert(modes[config::ZONES[i].lamp] == OUTPUT_OPEN_DRAIN);
        // Замкнутая кнопка соединяет вход с катодом, разомкнутая оставляет подтяжку.
        return closed[i] ? outputs[config::ZONES[i].lamp] : HIGH;
    }
    assert(false);
    return HIGH;
}
int analogRead(uint8_t pin) { assert(pin == config::POT_PIN); return adc; }
void analogReadResolution(int bits) { resolution = bits; }
uint32_t millis() { return clockMs; }
void delay(uint32_t ms) { clockMs += ms; }
void delayMicroseconds(uint32_t) {}
uint32_t esp_random() { return 5; }
namespace scoreboard {
void begin() { ++begins; }
void update(const trainer::Trainer& session, uint32_t) { observed = session; }
}

static void run(uint32_t ms) { while (ms--) loop(); }

int main() {
    setup();
    assert(begins == 1 && resolution == 12);
    run(30);
    assert(observed.selected() == 31);
    closed[0] = true;
    run(100);
    assert(observed.selected() == 30);
    run(100);
    assert(observed.selected() == 30);
    closed[0] = false;
    run(config::RELEASE_DEBOUNCE_MS + 2);
    closed[0] = true;
    run(30);
    assert(observed.selected() == 31);
    closed[0] = false;
    run(config::RELEASE_DEBOUNCE_MS + 2);
    const uint16_t exposure = observed.exposure();
    startHigh = true;
    run(1);
    assert(observed.state() == trainer::State::Countdown && observed.exposure() == exposure);
    startHigh = false;
    adc = 4095;
    closed[0] = true;
    run(config::COUNTDOWN_STEP_MS * config::COUNTDOWN_STEPS);
    assert(observed.state() == trainer::State::Active && observed.target() == 0);
    assert(observed.total().hits == 0 && observed.exposure() == exposure);
    run(50);
    assert(observed.total().hits == 0);
    closed[0] = false;
    run(config::RELEASE_DEBOUNCE_MS + 2);
    closed[0] = true;
    run(1);
    assert(observed.state() == trainer::State::Gap && observed.total().hits == 1);
    assert(observed.total().attempts == 1 && observed.zone(0).hits == 1);
    run(30);
    assert(observed.total().hits == 1);
    startHigh = true;
    run(1);
    assert(observed.state() == trainer::State::Results && observed.total().hits == 1);
    startHigh = false;
    run(config::RELEASE_DEBOUNCE_MS + 2);
    startHigh = true;
    run(1);
    assert(observed.state() == trainer::State::Setup);
    puts("Проверка подключения кнопок пройдена");
}

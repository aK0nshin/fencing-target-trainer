#include <Arduino.h>
#include <esp_system.h>

#include "buttons.h"
#include "config.h"
#include "scoreboard.h"
#include "trainer.h"

namespace {
trainer::Trainer session;
PressDetector startButton;
PressDetector detectors[config::ZONE_COUNT];
uint8_t lit = 0;

void driveTargets(uint8_t mask) {
    for (uint8_t i = 0; i < config::ZONE_COUNT; ++i) {
        digitalWrite(config::ZONES[i].lamp, mask & (1u << i) ? LOW : HIGH);
    }
}

uint8_t sampleSetupTargets(uint32_t now) {
    // У погашенной зоны оба положения кнопки читаются одинаково.
    // Короткий LOW на катоде позволяет вновь выбрать эту зону в настройке.
    driveTargets(0xff);
    delayMicroseconds(config::PROBE_SETTLE_US);
    uint8_t pressed = 0;
    for (uint8_t i = 0; i < config::ZONE_COUNT; ++i) {
        if (detectors[i].sample(digitalRead(config::ZONES[i].detector) == LOW, now)) {
            pressed |= 1u << i;
        }
    }
    driveTargets(lit);
    return pressed;
}

uint16_t readExposure() {
    constexpr uint32_t ADC_MAX = 4095;
    const uint32_t raw = analogRead(config::POT_PIN);
    return config::EXPOSURE_MIN_MS +
           (raw * (config::EXPOSURE_MAX_MS - config::EXPOSURE_MIN_MS) + ADC_MAX / 2) / ADC_MAX;
}
}

void setup() {
    pinMode(config::START_PIN, INPUT_PULLDOWN);
    for (const auto& pins : config::ZONES) {
        digitalWrite(pins.lamp, HIGH);
        pinMode(pins.lamp, OUTPUT_OPEN_DRAIN);
        pinMode(pins.detector, INPUT_PULLUP);
    }
    analogReadResolution(12);
    scoreboard::begin();
}

void loop() {
    static uint16_t exposure = readExposure();
    static uint32_t sampledAt = millis();
    const uint32_t now = millis();
    if (session.state() == trainer::State::Setup && now - sampledAt >= config::POT_SAMPLE_MS) {
        exposure = readExposure();
        sampledAt = now;
    }
    const auto prevState = session.state();
    uint8_t hits = 0;
    if (prevState == trainer::State::Setup) {
        hits = sampleSetupTargets(now);
    } else if (prevState == trainer::State::Active) {
        const uint8_t i = session.target();
        if (detectors[i].sample(digitalRead(config::ZONES[i].detector) == LOW, now)) hits = 1u << i;
    }
    const bool start = startButton.sample(digitalRead(config::START_PIN) == HIGH, now);
    session.tick(now, hits, start, exposure, esp_random());
    lit = session.lights(now);
    driveTargets(lit);
    if (session.state() == trainer::State::Active && prevState != trainer::State::Active) {
        // Сразу после зажигания фиксируем исходное положение кнопки. Удержание
        // до предъявления мишени не должно превращаться в попадание.
        delayMicroseconds(config::PROBE_SETTLE_US);
        const uint8_t i = session.target();
        detectors[i].baseline(digitalRead(config::ZONES[i].detector) == LOW, now);
    } else if (session.state() == trainer::State::Setup && prevState != trainer::State::Setup) {
        sampleSetupTargets(now);
    }
    scoreboard::update(session, now);
    delay(1);
}

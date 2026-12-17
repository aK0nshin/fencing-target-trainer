#pragma once

#include <stdint.h>

namespace config {
constexpr uint8_t MATRIX_PIN = 0;
constexpr uint8_t POT_PIN = 2;
constexpr uint8_t START_PIN = 10;

struct ZonePins {
    uint8_t lamp;
    uint8_t detector;
};
constexpr ZonePins ZONES[] = {{3, 1}, {9, 8}, {7, 6}, {4, 5}, {18, 19}};
constexpr uint8_t ZONE_COUNT = sizeof(ZONES) / sizeof(ZONES[0]);
static_assert(ZONE_COUNT > 0 && ZONE_COUNT <= 8, "Число зон должно помещаться в маску");

constexpr uint16_t EXPOSURE_MIN_MS = 300;
constexpr uint16_t EXPOSURE_MAX_MS = 3000;
constexpr uint8_t COUNTDOWN_STEPS = 5;
constexpr uint16_t COUNTDOWN_STEP_MS = 1000;
constexpr uint16_t GAP_MS = 300;
constexpr uint16_t MISS_GAP_MS = 80;
constexpr uint16_t RESULTS_MS = 4000;
constexpr uint16_t RESULT_ZONE_MS = 4000;

constexpr uint8_t RELEASE_DEBOUNCE_MS = 20;
constexpr uint8_t PROBE_SETTLE_US = 4;
constexpr uint8_t POT_SAMPLE_MS = 25;
constexpr uint8_t DISPLAY_UPDATE_MS = 25;
// Максимум цветового канала из 255 при выводе на матрицу.
constexpr uint8_t MATRIX_BRIGHTNESS = 32;

static_assert(EXPOSURE_MIN_MS > 0 && EXPOSURE_MAX_MS > EXPOSURE_MIN_MS, "Проверьте диапазон выдержки");
static_assert(COUNTDOWN_STEPS >= 1 && COUNTDOWN_STEPS <= 10, "Табло поддерживает отсчёт от 1 до 10");
static_assert(COUNTDOWN_STEP_MS && RESULTS_MS && RESULT_ZONE_MS, "Время показа должно быть положительным");
}  // namespace config

#pragma once
#include <stdint.h>

namespace display {
struct Color { uint8_t r, g, b; };
// Координаты кадра задаются как pixels[y][x].
struct Frame { Color pixels[8][32]; };

// position — доля шкалы от 0 до 1.
void settings(Frame& frame, float position);
void countdown(Frame& frame, unsigned seconds);
void training(Frame& frame, unsigned elapsedSeconds, float position);
// Отрицательные percent и reactionHundredths означают отсутствие данных.
void results(Frame& frame, unsigned seconds, int percent, int reactionHundredths, float position);
}

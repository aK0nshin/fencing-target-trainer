#include "display.h"

namespace display {
namespace {
const Color off = {0, 0, 0};
const Color purple = {150, 70, 220};
const Color red = {255, 35, 35};
const Color green = {35, 220, 65};
const Color yellow = {255, 205, 20};
const Color white = {180, 180, 180};

// Три столбца, пять строк. Старший бит строки соответствует левому пикселю.
const uint8_t digits[10][5] = {
    {7, 5, 5, 5, 7}, {2, 6, 2, 2, 7}, {7, 1, 7, 4, 7},
    {7, 1, 7, 1, 7}, {5, 5, 7, 1, 1}, {7, 4, 7, 1, 7},
    {7, 4, 7, 5, 7}, {7, 1, 2, 2, 2}, {7, 5, 7, 5, 7},
    {7, 5, 7, 1, 7}
};

void clear(Frame& f) {
    for (unsigned y = 0; y < 8; ++y)
        for (unsigned x = 0; x < 32; ++x) f.pixels[y][x] = off;
}

void scale(Frame& f, float position) {
    // NaN трактуется как нулевое положение.
    if (!(position >= 0)) position = 0;
    if (position > 1) position = 1;
    unsigned count = static_cast<unsigned>(position * 32 + 0.5f);
    if (count == 0) count = 1;
    for (unsigned x = 0; x < count; ++x) f.pixels[0][x] = purple;
}

void digit(Frame& f, unsigned x, unsigned y, unsigned value, Color color) {
    for (unsigned row = 0; row < 5; ++row)
        for (unsigned col = 0; col < 3; ++col)
            if (digits[value][row] & (4 >> col)) f.pixels[y + row][x + col] = color;
}

void dash(Frame& f, unsigned x, Color color) {
    for (unsigned col = 0; col < 3; ++col) f.pixels[4][x + col] = color;
}

void number3(Frame& f, unsigned x, unsigned n, Color color) {
    digit(f, x, 2, n / 100, color);
    digit(f, x + 4, 2, n / 10 % 10, color);
    digit(f, x + 8, 2, n % 10, color);
}

void largeDigit(Frame& f, unsigned x, unsigned value, Color color) {
    const unsigned rows[7] = {0, 1, 1, 2, 3, 3, 4};
    for (unsigned row = 0; row < 7; ++row)
        for (unsigned col = 0; col < 3; ++col)
            if (digits[value][rows[row]] & (4 >> col))
                for (unsigned dx = 0; dx < 3; ++dx)
                    f.pixels[1 + row][x + col * 3 + dx] = color;
}
}

void settings(Frame& f, float position) {
    clear(f);
    scale(f, position);
}

void countdown(Frame& f, unsigned seconds) {
    clear(f);
    if (seconds >= 1 && seconds <= 9) largeDigit(f, 11, seconds, white);
    if (seconds == 10) {
        largeDigit(f, 6, 1, white);
        largeDigit(f, 17, 0, white);
    }
}

void training(Frame& f, unsigned elapsedSeconds, float position) {
    clear(f);
    scale(f, position);
    number3(f, 10, elapsedSeconds > 999 ? 999 : elapsedSeconds, white);
}

void results(Frame& f, unsigned seconds, int percent, int reactionHundredths, float position) {
    clear(f);
    scale(f, position);
    // Красный — секунды, зелёный — проценты, жёлтый — секунды реакции.
    number3(f, 0, seconds > 999 ? 999 : seconds, red);
    if (percent < 0) {
        dash(f, 13, green); dash(f, 17, green);
    } else if (percent >= 100) {
        for (unsigned y = 2; y < 7; ++y) f.pixels[y][11] = green;
        digit(f, 13, 2, 0, green);
        digit(f, 17, 2, 0, green);
    } else {
        if (percent >= 10) digit(f, 13, 2, static_cast<unsigned>(percent / 10), green);
        digit(f, 17, 2, static_cast<unsigned>(percent % 10), green);
    }
    if (reactionHundredths < 0) {
        dash(f, 21, yellow); dash(f, 25, yellow); dash(f, 29, yellow);
    } else {
        unsigned n = reactionHundredths > 999 ? 999 : static_cast<unsigned>(reactionHundredths);
        digit(f, 21, 2, n / 100, yellow);
        f.pixels[6][24] = yellow;
        digit(f, 25, 2, n / 10 % 10, yellow);
        digit(f, 29, 2, n % 10, yellow);
    }
}
}

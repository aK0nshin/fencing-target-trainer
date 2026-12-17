#pragma once

#include "config.h"

// Первый контакт регистрируется сразу. Дребезг и удержание игнорируются
// до непрерывного отпускания на RELEASE_DEBOUNCE_MS.
class PressDetector {
public:
    void baseline(bool pressed, uint32_t now) {
        armed_ = !pressed;
        releasing_ = !pressed;
        releaseAt_ = now;
    }

    bool sample(bool pressed, uint32_t now) {
        if (pressed) {
            const bool edge = armed_;
            armed_ = false;
            releasing_ = false;
            return edge;
        }
        if (!releasing_) {
            releaseAt_ = now;
            releasing_ = true;
        }
        if (now - releaseAt_ >= config::RELEASE_DEBOUNCE_MS) armed_ = true;
        return false;
    }

private:
    bool armed_ = false;
    bool releasing_ = false;
    uint32_t releaseAt_ = 0;
};

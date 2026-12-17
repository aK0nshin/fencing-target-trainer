#pragma once

#include <stdint.h>
#include "config.h"

namespace trainer {

enum class State { Setup, Countdown, Active, Gap, Results };

struct Stats {
    uint32_t hits;
    uint32_t attempts;
    uint64_t reactionMs;
};

class Trainer {
public:
    // Входы кнопок передаются как события нажатия. randomValue равномерно распределён по uint32_t.
    void tick(uint32_t now, uint8_t zonePressMask, bool start, uint16_t exposureMs, uint32_t randomValue);
    State state() const { return state_; }
    uint8_t selected() const { return selected_; }
    int8_t target() const { return target_; }
    uint8_t countdown(uint32_t now) const;
    int8_t resultZone(uint32_t now) const;
    uint32_t duration(uint32_t now) const;
    uint16_t exposure() const { return exposure_; }
    uint8_t lights(uint32_t now) const;
    const Stats& total() const { return total_; }
    const Stats& zone(uint8_t index) const { return zones_[index]; }

private:
    bool launch(uint32_t now, uint32_t randomValue);
    void finish(uint32_t now);
    void complete(uint32_t now, bool hit);
    void resetStats();
    State state_ = State::Setup;
    uint8_t selected_ = (1u << config::ZONE_COUNT) - 1u;
    int8_t target_ = -1;
    uint16_t exposure_ = 0;
    uint32_t phaseAt_ = 0;
    uint32_t runAt_ = 0;
    uint32_t elapsed_ = 0;
    uint32_t gapMs_ = 0;
    bool running_ = false;
    bool setupLit_ = true;
    Stats total_ = {};
    Stats zones_[config::ZONE_COUNT] = {};
};

}

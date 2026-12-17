#include "trainer.h"
#include "config.h"

namespace trainer {
namespace {
uint32_t since(uint32_t now, uint32_t then) { return now - then; }
uint8_t bitCount(uint8_t mask) {
    uint8_t count = 0;
    for (uint8_t i = 0; i < config::ZONE_COUNT; ++i)
        if (mask & (1u << i)) ++count;
    return count;
}
}

void Trainer::resetStats() {
    total_ = {};
    for (uint8_t i = 0; i < config::ZONE_COUNT; ++i) zones_[i] = {};
    elapsed_ = 0;
    running_ = false;
    target_ = -1;
}

bool Trainer::launch(uint32_t now, uint32_t randomValue) {
    const uint8_t count = bitCount(selected_);
    if (!count) return false;
    // Отбрасываем остаток диапазона, чтобы каждый индекс имел одинаковую вероятность.
    const uint32_t threshold = (uint32_t(0) - uint32_t(count)) % count;
    if (randomValue < threshold) return false;
    uint8_t index = randomValue % count;
    for (uint8_t i = 0; i < config::ZONE_COUNT; ++i) {
        if (!(selected_ & (1u << i))) continue;
        if (index--) continue;
        target_ = static_cast<int8_t>(i);
        phaseAt_ = now;
        state_ = State::Active;
        if (!running_) { runAt_ = now; running_ = true; }
        return true;
    }
    return false;
}

void Trainer::complete(uint32_t now, bool hit) {
    Stats& zoneStats = zones_[target_];
    ++total_.attempts;
    ++zoneStats.attempts;
    if (hit) {
        ++total_.hits;
        ++zoneStats.hits;
        const uint32_t reaction = since(now, phaseAt_);
        total_.reactionMs += reaction;
        zoneStats.reactionMs += reaction;
    }
    target_ = -1;
    phaseAt_ = now;
    gapMs_ = hit ? config::GAP_MS : config::MISS_GAP_MS;
    state_ = State::Gap;
}

void Trainer::finish(uint32_t now) {
    elapsed_ = running_ ? since(now, runAt_) : 0;
    running_ = false;
    target_ = -1;
    phaseAt_ = now;
    state_ = State::Results;
}

void Trainer::tick(uint32_t now, uint8_t zonePressMask, bool start, uint16_t exposureMs, uint32_t randomValue) {
    switch (state_) {
    case State::Setup: {
        exposure_ = exposureMs < config::EXPOSURE_MIN_MS ? config::EXPOSURE_MIN_MS :
                    exposureMs > config::EXPOSURE_MAX_MS ? config::EXPOSURE_MAX_MS : exposureMs;
        const uint32_t age = since(now, phaseAt_);
        const uint32_t phases = age / exposure_;
        if (phases) {
            if (phases % 2) setupLit_ = !setupLit_;
            phaseAt_ += phases * exposure_;
        }
        selected_ ^= zonePressMask & ((1u << config::ZONE_COUNT) - 1u);
        if (start && selected_) {
            resetStats();
            phaseAt_ = now;
            state_ = State::Countdown;
        }
        return;
    }
    case State::Countdown:
        if (start) { state_ = State::Setup; phaseAt_ = now; setupLit_ = true; return; }
        if (since(now, phaseAt_) >= uint32_t(config::COUNTDOWN_STEP_MS) * config::COUNTDOWN_STEPS)
            launch(now, randomValue);
        return;
    case State::Active: {
        const uint32_t age = since(now, phaseAt_);
        const bool hit = (zonePressMask & (1u << target_)) && age <= exposure_;
        if (hit || age >= exposure_) complete(now, hit);
        if (start) finish(now);
        return;
    }
    case State::Gap:
        if (start) { finish(now); return; }
        if (since(now, phaseAt_) >= gapMs_) launch(now, randomValue);
        return;
    case State::Results:
        if (start) { state_ = State::Setup; phaseAt_ = now; setupLit_ = true; }
        return;
    }
}

uint8_t Trainer::countdown(uint32_t now) const {
    if (state_ != State::Countdown) return 0;
    const uint32_t steps = since(now, phaseAt_) / config::COUNTDOWN_STEP_MS;
    return steps >= config::COUNTDOWN_STEPS ? 0 : config::COUNTDOWN_STEPS - steps;
}

int8_t Trainer::resultZone(uint32_t now) const {
    if (state_ != State::Results) return -1;
    const uint8_t count = bitCount(selected_);
    if (!count) return -1;
    const uint32_t cycle = config::RESULTS_MS + uint32_t(count) * config::RESULT_ZONE_MS;
    const uint32_t offset = since(now, phaseAt_) % cycle;
    if (offset < config::RESULTS_MS) return -1;
    uint8_t index = (offset - config::RESULTS_MS) / config::RESULT_ZONE_MS;
    for (uint8_t i = 0; i < config::ZONE_COUNT; ++i)
        if ((selected_ & (1u << i)) && index-- == 0) return static_cast<int8_t>(i);
    return -1;
}

uint32_t Trainer::duration(uint32_t now) const {
    return running_ ? since(now, runAt_) : elapsed_;
}

uint8_t Trainer::lights(uint32_t now) const {
    if (state_ == State::Setup) return setupLit_ ? selected_ : 0;
    if (state_ == State::Active) return uint8_t(1u << target_);
    if (state_ == State::Results) {
        const int8_t index = resultZone(now);
        return index < 0 ? selected_ : uint8_t(1u << index);
    }
    return 0;
}

}

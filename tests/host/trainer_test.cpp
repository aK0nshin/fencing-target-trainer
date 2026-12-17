#include "trainer.h"
#include "config.h"
#include <assert.h>
#include <stdio.h>

using trainer::State;
using trainer::Trainer;

static constexpr uint32_t countdownMs = uint32_t(config::COUNTDOWN_STEP_MS) * config::COUNTDOWN_STEPS;
static constexpr uint16_t exposure = config::EXPOSURE_MIN_MS;
static constexpr uint8_t allZones = (1u << config::ZONE_COUNT) - 1u;

static void begin(Trainer& t, uint32_t now) {
    t.tick(now, 0, true, exposure, 9);
    assert(t.state() == State::Countdown);
    t.tick(now + countdownMs, 0, false, exposure, 9);
    assert(t.state() == State::Active);
}

static void setupAndCountdown() {
    Trainer t;
    assert(t.selected() == allZones);
    t.tick(0, allZones, true, 1, 9);
    assert(t.state() == State::Setup && t.selected() == 0);
    assert(t.exposure() == config::EXPOSURE_MIN_MS);
    t.tick(10, 5, true, UINT16_MAX, 9);
    assert(t.selected() == 5 && t.exposure() == config::EXPOSURE_MAX_MS);
    assert(t.countdown(10) == config::COUNTDOWN_STEPS);
    assert(t.countdown(10 + countdownMs - 1) == 1);
    t.tick(10 + countdownMs, 0, true, exposure, 9);
    assert(t.state() == State::Setup);
    const uint32_t restart = 20 + countdownMs;
    t.tick(restart, 0, true, exposure, 9);
    t.tick(restart + countdownMs, 0, false, UINT16_MAX, 9);
    assert(t.state() == State::Active && t.exposure() == exposure);
    assert(t.target() == 2 && t.lights(restart + countdownMs) == 4);
}

static void statisticsAndStop() {
    Trainer t;
    // Оставляем две зоны и задаём выбор каждой через остаток случайного числа.
    t.tick(0, allZones ^ 3u, false, exposure, 2);
    t.tick(0, 0, true, exposure, 2);
    uint32_t now = countdownMs;
    t.tick(now, 0, false, exposure, 2);
    assert(t.target() == 0);
    const uint32_t firstReaction = exposure / 3;
    const uint32_t secondReaction = exposure / 2;
    now += firstReaction;
    t.tick(now, 1, false, exposure, 3);
    assert(t.state() == State::Gap);
    t.tick(now + config::GAP_MS - 1, 0, false, exposure, 3);
    assert(t.state() == State::Gap);
    now += config::GAP_MS;
    t.tick(now, 0, false, exposure, 3);
    assert(t.target() == 1);
    now += exposure;
    t.tick(now, 0, false, exposure, 3);
    assert(t.state() == State::Gap);
    t.tick(now + config::MISS_GAP_MS - 1, 0, false, exposure, 3);
    assert(t.state() == State::Gap);
    now += config::MISS_GAP_MS;
    t.tick(now, 0, false, exposure, 3);
    assert(t.target() == 1);
    now += secondReaction;
    t.tick(now, 2, false, exposure, 2);
    now += config::GAP_MS;
    t.tick(now, 0, false, exposure, 2);
    assert(t.target() == 0);
    const uint32_t stopAt = now + 1;
    t.tick(stopAt, 0, true, exposure, 2);
    assert(t.state() == State::Results);
    assert(t.duration(stopAt) == stopAt - countdownMs);
    assert(t.total().attempts == 3 && t.total().hits == 2);
    assert(t.total().reactionMs == firstReaction + secondReaction);
    assert(t.zone(0).attempts == 1 && t.zone(0).hits == 1);
    assert(t.zone(0).reactionMs == firstReaction);
    assert(t.zone(1).attempts == 2 && t.zone(1).hits == 1);
    assert(t.zone(1).reactionMs == secondReaction);
    assert(t.resultZone(stopAt + config::RESULTS_MS - 1) == -1);
    assert(t.resultZone(stopAt + config::RESULTS_MS) == 0);
    assert(t.resultZone(stopAt + config::RESULTS_MS + config::RESULT_ZONE_MS) == 1);
    assert(t.resultZone(stopAt + config::RESULTS_MS + 2u * config::RESULT_ZONE_MS) == -1);
    assert(t.resultZone(stopAt + 2u * config::RESULTS_MS + 2u * config::RESULT_ZONE_MS) == 0);
    t.tick(stopAt + 1, 0, true, exposure, 2);
    assert(t.state() == State::Setup);
    t.tick(stopAt + 2, 0, true, exposure, 2);
    assert(t.state() == State::Countdown);
    assert(t.total().attempts == 0 && t.total().hits == 0 && t.total().reactionMs == 0);
    assert(t.zone(0).attempts == 0 && t.zone(1).attempts == 0);
}

static void singleZoneAndWrap() {
    Trainer t;
    const uint32_t start = UINT32_MAX - countdownMs - exposure / 2;
    t.tick(start, allZones ^ 1u, true, exposure, 0);
    uint32_t now = start + countdownMs;
    t.tick(now, 0, false, exposure, 0);
    assert(t.target() == 0);
    now += exposure;
    t.tick(now, 0, false, exposure, 0);
    assert(t.state() == State::Gap && t.total().attempts == 1);
    t.tick(now + config::MISS_GAP_MS - 1, 0, false, exposure, 0);
    assert(t.state() == State::Gap);
    now += config::MISS_GAP_MS;
    t.tick(now, 0, false, exposure, 0);
    assert(t.target() == 0);
    t.tick(now + 1, 0, true, exposure, 0);
    assert(t.total().attempts == 1 && t.total().hits == 0);
    assert(t.duration(0) == uint32_t(exposure) + config::MISS_GAP_MS + 1);
    const uint32_t results = now + 1;
    assert(t.resultZone(results + config::RESULTS_MS) == 0);
    assert(t.resultZone(results + config::RESULTS_MS + config::RESULT_ZONE_MS) == -1);
}

static void boundaryAndRandom() {
    Trainer t;
    t.tick(0, 0, true, exposure, 0);
    t.tick(countdownMs, 0, false, exposure, 0);
    assert(t.state() == State::Countdown);
    t.tick(countdownMs + 1, 0, false, exposure, 5);
    assert(t.target() == 0);
    t.tick(countdownMs + 1 + exposure, 1, true, exposure, 5);
    assert(t.total().hits == 1 && t.total().reactionMs == exposure);
    Trainer late;
    begin(late, 0);
    late.tick(countdownMs + exposure + 1, uint8_t(1u << late.target()), true, exposure, 9);
    assert(late.total().attempts == 1 && late.total().hits == 0);
}

static void noisySetup() {
    Trainer t;
    const uint32_t period = config::EXPOSURE_MIN_MS;
    for (uint32_t now = 0; now <= 2 * period + period / 4; ++now)
        t.tick(now, 0, false, exposure + now % 3, 5);
    assert(t.lights(2 * period + period / 4) == t.selected());
    t.tick(3 * period + period / 4, 0, false, exposure, 5);
    assert(t.lights(3 * period + period / 4) == 0);
}

int main() {
    setupAndCountdown();
    statisticsAndStop();
    singleZoneAndWrap();
    boundaryAndRandom();
    noisySetup();
    puts("Все тесты тренажёра пройдены");
}

#include "scoreboard.h"

#include <Arduino.h>
#include <driver/rmt.h>
#include <cstring>

#include "config.h"
#include "display.h"

namespace scoreboard {
namespace {
constexpr unsigned ROWS = 8;
constexpr unsigned COLS = 32;
// Один элемент RMT на бит WS2812. Драйвер читает этот буфер до конца передачи.
rmt_item32_t pulses[ROWS * COLS * 24];

uint8_t channel(uint8_t value) {
    return static_cast<uint8_t>((value * config::MATRIX_BRIGHTNESS + 127) / 255);
}

void encodeByte(rmt_item32_t* out, uint8_t value) {
    // При 40 МГц бит занимает 50 тактов (1,25 мкс).
    for (unsigned bit = 0; bit < 8; ++bit) {
        const unsigned high = (value & (0x80u >> bit)) ? 32 : 16;
        out[bit].level0 = 1;
        out[bit].duration0 = high;
        out[bit].level1 = 0;
        out[bit].duration1 = 50 - high;
    }
}

void transmit(const display::Frame& frame) {
    for (unsigned y = 0; y < ROWS; ++y) {
        for (unsigned x = 0; x < COLS; ++x) {
            const unsigned index = y * COLS + (y % 2 ? COLS - 1 - x : x);
            const display::Color& c = frame.pixels[y][x];
            rmt_item32_t* pixel = pulses + 24 * index;
            encodeByte(pixel, channel(c.g));
            encodeByte(pixel + 8, channel(c.r));
            encodeByte(pixel + 16, channel(c.b));
        }
    }
    ESP_ERROR_CHECK(rmt_write_items(RMT_CHANNEL_0, pulses, ROWS * COLS * 24, false));
}

void render(display::Frame& frame, const trainer::Trainer& session, uint32_t now) {
    const float position = float(session.exposure() - config::EXPOSURE_MIN_MS) /
                           (config::EXPOSURE_MAX_MS - config::EXPOSURE_MIN_MS);
    const unsigned seconds = session.duration(now) / 1000;
    switch (session.state()) {
    case trainer::State::Setup:
        display::settings(frame, position);
        break;
    case trainer::State::Countdown:
        display::countdown(frame, session.countdown(now));
        break;
    case trainer::State::Active:
    case trainer::State::Gap:
        display::training(frame, seconds, position);
        break;
    case trainer::State::Results: {
        const int8_t zone = session.resultZone(now);
        const trainer::Stats& stats = zone < 0 ? session.total() : session.zone(zone);
        const int percent = stats.attempts ? int((uint64_t(stats.hits) * 100 + stats.attempts / 2) / stats.attempts) : -1;
        const uint64_t divisor = uint64_t(stats.hits) * 10;  // Миллисекунды в сотые доли секунды.
        const int reaction = divisor ? int((stats.reactionMs + divisor / 2) / divisor) : -1;
        display::results(frame, seconds, percent, reaction, position);
        break;
    }
    }
}
}

void begin() {
    const auto pin = static_cast<gpio_num_t>(config::MATRIX_PIN);
    rmt_config_t rmt = RMT_DEFAULT_CONFIG_TX(pin, RMT_CHANNEL_0);
    rmt.clk_div = 2;
    ESP_ERROR_CHECK(rmt_config(&rmt));
    ESP_ERROR_CHECK(rmt_driver_install(rmt.channel, 0, 0));
}

void update(const trainer::Trainer& session, uint32_t now) {
    static display::Frame previous;
    static bool sent = false;
    static uint32_t lastDraw = 0;
    if (sent && now - lastDraw < config::DISPLAY_UPDATE_MS) return;
    if (sent && rmt_wait_tx_done(RMT_CHANNEL_0, 0) == ESP_ERR_TIMEOUT) return;
    lastDraw = now;
    display::Frame frame;
    render(frame, session, now);
    if (sent && std::memcmp(&previous, &frame, sizeof(frame)) == 0) return;
    transmit(frame);
    previous = frame;
    sent = true;
}
}

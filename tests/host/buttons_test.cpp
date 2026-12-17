#include <cassert>
#include <cstdint>
#include "buttons.h"

int main() {
    PressDetector button;
    assert(!button.sample(true, 0));
    assert(!button.sample(false, 1));
    assert(!button.sample(false, 1 + config::RELEASE_DEBOUNCE_MS));
    assert(button.sample(true, 50));
    assert(!button.sample(false, 51));
    assert(!button.sample(true, 52));
    assert(!button.sample(true, 1000));
    assert(!button.sample(false, UINT32_MAX - 5));
    assert(!button.sample(false, config::RELEASE_DEBOUNCE_MS - 6));
    assert(button.sample(true, 40));
}

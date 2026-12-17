#include "display.h"
#include <cassert>

namespace {
bool lit(display::Color c) { return c.r || c.g || c.b; }
}

int main() {
    display::Frame f;
    display::settings(f, 0.5f);
    for (unsigned y = 0; y < 8; ++y)
        for (unsigned x = 0; x < 32; ++x)
            assert(lit(f.pixels[y][x]) == (y == 0 && x < 16));
    display::countdown(f, 5);
    assert(lit(f.pixels[1][11]));
    display::countdown(f, 10);
    assert(lit(f.pixels[1][9]));
    assert(lit(f.pixels[1][17]));
    display::results(f, 999, 100, 37, 1.0f);
    for (unsigned x = 0; x < 32; ++x) assert(lit(f.pixels[0][x]));
    assert(f.pixels[2][0].r > f.pixels[2][0].g);
    assert(f.pixels[2][11].g > f.pixels[2][11].r);
    assert(f.pixels[6][24].r > f.pixels[6][24].b);
    for (unsigned y = 2; y < 7; ++y) {
        assert(!lit(f.pixels[y][28]));
        if (y != 6) assert(!lit(f.pixels[y][24]));
    }
    display::results(f, 0, -1, -1, 0);
    assert(lit(f.pixels[0][0]));
    assert(lit(f.pixels[4][13]));
    display::results(f, 0, 0, 0, 0);
    assert(!lit(f.pixels[4][13]));
    assert(lit(f.pixels[4][17]));
    assert(!lit(f.pixels[4][18]));
    display::training(f, 1000, 2);
    assert(lit(f.pixels[0][31]));
}

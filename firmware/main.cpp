#include "pico/stdlib.h"
#include "drivers/uc8151_legacy/uc8151_legacy.hpp"
#include "font.h"
#include "fonts/terminus16.h"

// Badger 2040 pins
constexpr uint ENABLE_3V3 = 10;  // holds the regulator on; low cuts the power
constexpr uint CS = 17, CLK = 18, MOSI = 19, DC = 20, RESET = 21, BUSY = 26;

constexpr int WIDTH = 296, HEIGHT = 128;
static uint8_t framebuffer[WIDTH * HEIGHT / 8];  // 1 = black; static, so starts white

// Test text in ISO-8859-2, the encoding the converter writes.
const char *const lines[] = {
    "Za\xbf\xf3\xb3\xe6 g\xea\xb6l\xb1 ja\xbc\xf1.",  // Zażółć gęślą jaźń.
    "ZA\xaf\xd3\xa3\xc6 G\xca\xa6L\xa1 JA\xac\xd1.",  // ZAŻÓŁĆ GĘŚLĄ JAŹŃ.
    "Pchn\xb1\xe6 w t\xea \xb3\xf3""d\xbc je\xbf""a lub o\xb6m skrzy\xf1 fig.",  // Pchnąć w tę łódź jeża lub ośm skrzyń fig.
    "The quick brown fox jumps over the lazy dog.",
};

int main() {
    // The regulator only stays on while a button is held, until we latch it.
    gpio_init(ENABLE_3V3);
    gpio_set_dir(ENABLE_3V3, GPIO_OUT);
    gpio_put(ENABLE_3V3, true);

    pimoroni::UC8151_Legacy display(WIDTH, HEIGHT, framebuffer, spi0, CS, DC, CLK, MOSI, BUSY, RESET);
    display.init();

    const int line_height = terminus16.ascent + terminus16.descent + 1;
    int y = terminus16.ascent + 2;
    for (const char *line : lines) {
        draw_text(display, terminus16, line, 2, y);
        y += line_height;
    }
    display.update(true);  // blocks until the panel has refreshed

    // E-ink keeps the image without power. On USB the board stays on.
    gpio_put(ENABLE_3V3, false);
    while (true) sleep_ms(1000);
}

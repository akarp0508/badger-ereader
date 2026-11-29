#include "pico/stdlib.h"
#include "drivers/uc8151_legacy/uc8151_legacy.hpp"
#include "fonts/terminus16.h"
#include "page.h"
#include "sample_text.h"

// Badger 2040 pins
constexpr uint ENABLE_3V3 = 10;  // holds the regulator on; low cuts the power
constexpr uint CS = 17, CLK = 18, MOSI = 19, DC = 20, RESET = 21, BUSY = 26;

constexpr int WIDTH = 296, HEIGHT = 128;
static uint8_t framebuffer[WIDTH * HEIGHT / 8];  // 1 = black; static, so starts white

int main() {
    // The regulator only stays on while a button is held, until we latch it.
    gpio_init(ENABLE_3V3);
    gpio_set_dir(ENABLE_3V3, GPIO_OUT);
    gpio_put(ENABLE_3V3, true);

    pimoroni::UC8151_Legacy display(WIDTH, HEIGHT, framebuffer, spi0, CS, DC, CLK, MOSI, BUSY, RESET);
    display.init();

    draw_page(display, terminus16, sample_text, 0);
    display.update(true);  // blocks until the panel has refreshed

    // E-ink keeps the image without power. On USB the board stays on.
    gpio_put(ENABLE_3V3, false);
    while (true) sleep_ms(1000);
}

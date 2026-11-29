#include "pico/stdlib.h"
#include "hardware/watchdog.h"
#include "drivers/uc8151_legacy/uc8151_legacy.hpp"
#include "fonts/terminus16.h"
#include "book.h"
#include "page.h"
#include "storage.h"

// Badger 2040 pins
constexpr uint ENABLE_3V3 = 10;  // holds the regulator on; low cuts the power
constexpr uint CS = 17, CLK = 18, MOSI = 19, DC = 20, RESET = 21, BUSY = 26;
constexpr uint BUTTON_A = 12, BUTTON_B = 13, BUTTON_C = 14, BUTTON_UP = 15, BUTTON_DOWN = 11;

constexpr int WIDTH = 296, HEIGHT = 128;
static uint8_t framebuffer[WIDTH * HEIGHT / 8];  // 1 = black; static, so starts white

const char NO_BOOK_MESSAGE[] =
    "No book loaded.\n"
    "Hold BOOTSEL, plug in USB and run: convert.py book.epub --load";

// Buttons power the board on and are still held when we get here.
bool pressed(uint pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_pull_down(pin);
    sleep_us(10);  // let the pull-down settle
    return gpio_get(pin);
}

bool any_button_pressed() {
    return pressed(BUTTON_A) || pressed(BUTTON_B) || pressed(BUTTON_C) ||
           pressed(BUTTON_UP) || pressed(BUTTON_DOWN);
}

// On USB the power can't be cut, so act as if it was: wait for the next
// button press and restart, just like a fresh wake-up from battery.
void restart_on_next_press() {
    while (any_button_pressed()) sleep_ms(10);  // release of the wake-up press
    while (!any_button_pressed()) sleep_ms(10);
    watchdog_reboot(0, 0, 0);
}

// A or B: next page, C: previous page. Any other wake just redraws.
void show_page(pimoroni::UC8151_Legacy &display, const Book &book, bool next, bool previous) {
    open_book(book.id);
    uint32_t page = load_current_page();
    if (next) {
        uint32_t start = page_start(page + 1);
        if (start != EMPTY && start < book.length) page++;
    } else if (previous && page > 0) {
        page--;
    }

    uint32_t next_page_start = draw_page(display, terminus16, book.text, page_start(page));
    save_page_start(page + 1, next_page_start);
    save_current_page(page);
}

int main() {
    // The regulator only stays on while a button is held, until we latch it.
    gpio_init(ENABLE_3V3);
    gpio_set_dir(ENABLE_3V3, GPIO_OUT);
    gpio_put(ENABLE_3V3, true);

    bool next = pressed(BUTTON_A) || pressed(BUTTON_B);
    bool previous = pressed(BUTTON_C);

    pimoroni::UC8151_Legacy display(WIDTH, HEIGHT, framebuffer, spi0, CS, DC, CLK, MOSI, BUSY, RESET);
    display.init();
    display.update_speed(2);  // fast refresh for page turns, as before

    Book book;
    if (find_book(book)) {
        show_page(display, book, next, previous);
    } else {
        draw_page(display, terminus16, NO_BOOK_MESSAGE, 0);
    }
    display.update(true);  // blocks until the panel has refreshed

    // E-ink keeps the image without power.
    gpio_put(ENABLE_3V3, false);
    restart_on_next_press();
}

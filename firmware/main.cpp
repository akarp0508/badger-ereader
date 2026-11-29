#include "pico/stdlib.h"
#include "hardware/watchdog.h"
#include "drivers/uc8151_legacy/uc8151_legacy.hpp"
#include "fonts/terminus16.h"
#include "battery.h"
#include "book.h"
#include "icons.h"
#include "page.h"
#include "status.h"
#include "storage.h"

// Badger 2040 pins, named after the SDK's board file (pimoroni_badger2040.h).
constexpr uint ENABLE_3V3 = BADGER2040_3V3_EN_PIN;  // holds the regulator on; low cuts the power
constexpr uint BUTTON_A = BADGER2040_SW_A_PIN, BUTTON_B = BADGER2040_SW_B_PIN, BUTTON_C = BADGER2040_SW_C_PIN;
constexpr uint BUTTON_UP = BADGER2040_SW_UP_PIN, BUTTON_DOWN = BADGER2040_SW_DOWN_PIN;

constexpr int WIDTH = 296, HEIGHT = 128;
static uint8_t framebuffer[WIDTH * HEIGHT / 8];  // 1 = black; static, so starts white

// Display refresh speeds of the driver: medium clears ghosting better, fast
// is quicker for page turns.
constexpr int REFRESH_MEDIUM = 1, REFRESH_FAST = 2;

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

// Cuts the power; the e-ink keeps its image. On USB the power can't be cut,
// so act as if it was: wait for the next button press and restart, just like
// a fresh wake-up from battery.
[[noreturn]] void power_off() {
    gpio_put(ENABLE_3V3, false);
    while (any_button_pressed()) sleep_ms(10);  // release of the wake-up press
    while (!any_button_pressed()) sleep_ms(10);
    watchdog_reboot(0, 0, 0);
    while (true) {}  // the reboot happens a moment later
}

// Unlocking takes DOWN and then UP within this time, so a pocket can't do it.
constexpr int UNLOCK_WINDOW_MS = 1000;

bool up_pressed_within(int ms) {
    absolute_time_t deadline = make_timeout_time_ms(ms);
    while (!time_reached(deadline)) {
        if (pressed(BUTTON_UP)) return true;
        sleep_ms(10);
    }
    return false;
}

// Moves one page forward or back, within the book.
void turn_page(ReaderState &state, const Book &book, bool next, bool previous) {
    if (next) {
        uint32_t start = page_start(state.page + 1);
        if (start != EMPTY && start < book.length) state.page++;
    } else if (previous && state.page > 0) {
        state.page--;
    }
}

void draw_reading_screen(pimoroni::UC8151_Legacy &display, const Book &book, const ReaderState &state) {
    draw_status_bar(display, (float)page_start(state.page) / book.length, state.battery);
    uint32_t next_page_start = draw_page(display, terminus16, book.text, page_start(state.page));
    save_page_start(state.page + 1, next_page_start);
}

void draw_lock_screen(pimoroni::UC8151_Legacy &display, const Book &book, const ReaderState &state) {
    draw_status_bar(display, (float)page_start(state.page) / book.length, state.battery);
    draw_lock_icon(display, WIDTH / 2, (10 + HEIGHT) / 2);  // centred below the status bar

    // Unlock order, next to the buttons on the right edge: 1 = DOWN, 2 = UP.
    const int x = WIDTH - 10;
    draw_text(display, terminus16, "2", 1, x, 35);   // beside UP
    draw_text(display, terminus16, "1", 1, x, 110);  // beside DOWN
}

int main() {
    // The regulator only stays on while a button is held, until we latch it.
    gpio_init(ENABLE_3V3);
    gpio_set_dir(ENABLE_3V3, GPIO_OUT);
    gpio_put(ENABLE_3V3, true);
    battery_prepare();

    // A or B: next page, C: previous page, DOWN: lock (unlock: DOWN, then UP).
    bool next = pressed(BUTTON_A) || pressed(BUTTON_B);
    bool previous = pressed(BUTTON_C);
    bool down = pressed(BUTTON_DOWN);

    Book book;
    bool have_book = find_book(book);
    if (have_book) open_book(book.id);
    ReaderState state = load_state();

    // While locked, anything but the full unlock sequence powers straight off
    // again: the lock screen stays and nothing is refreshed.
    bool toggle_lock = false;
    if (have_book && !state.locked && down) {
        toggle_lock = true;
        state.locked = true;
    } else if (have_book && state.locked) {
        if (!down || !up_pressed_within(UNLOCK_WINDOW_MS)) power_off();
        toggle_lock = true;
        state.locked = false;
    }

    // Measuring the battery makes the wake ~0.2 s longer, so it only happens
    // on lock / unlock (or when no value is saved yet); page turns show the
    // saved value. On USB the reading would be the USB voltage: keep the old one.
    if (have_book && (toggle_lock || state.battery < 0) && !on_usb()) {
        state.battery = battery_percent();
    }

    pimoroni::UC8151_Legacy display(WIDTH, HEIGHT, framebuffer, spi0,
                                    BADGER2040_INKY_CSN_PIN, BADGER2040_INKY_DC_PIN,
                                    BADGER2040_INKY_SCK_PIN, BADGER2040_INKY_MOSI_PIN,
                                    BADGER2040_INKY_BUSY_PIN, BADGER2040_INKY_RESET_PIN);
    display.init();
    display.update_speed(toggle_lock ? REFRESH_MEDIUM : REFRESH_FAST);

    if (!have_book) {
        draw_status_bar(display, 0, -1);
        draw_page(display, terminus16, NO_BOOK_MESSAGE, 0);
    } else if (state.locked) {
        draw_lock_screen(display, book, state);
    } else {
        turn_page(state, book, next, previous);
        draw_reading_screen(display, book, state);
    }
    if (have_book) save_state(state);

    display.update(true);  // blocks until the panel has refreshed
    power_off();
}

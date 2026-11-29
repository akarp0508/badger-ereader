#include "status.h"
#include <cstdio>
#include <cstring>
#include "battery.h"
#include "font.h"
#include "fonts/spleen8.h"

// Layout, same as the old firmware.
constexpr int BAR_HEIGHT = 7;
constexpr int PROGRESS_WIDTH = 255;   // progress bar at x = 0
constexpr int BATTERY_X = 280;        // battery icon, 15 px plus a 1 px tip
constexpr int BATTERY_WIDTH = 15;
constexpr int RIGHT_EDGE = 296;

static void fill_rect(pimoroni::UC8151_Legacy &display, int x, int y, int w, int h) {
    for (int dy = 0; dy < h; dy++)
        for (int dx = 0; dx < w; dx++) display.pixel(x + dx, y + dy, 1);
}

// An outlined box filled from the left by fraction (0.0 to 1.0).
static void draw_gauge(pimoroni::UC8151_Legacy &display, int x, int w, float fraction) {
    fill_rect(display, x, 0, w, 1);                       // top
    fill_rect(display, x, BAR_HEIGHT - 1, w, 1);          // bottom
    fill_rect(display, x, 0, 1, BAR_HEIGHT);              // left
    fill_rect(display, x + w - 1, 0, 1, BAR_HEIGHT);      // right
    fill_rect(display, x + 1, 1, (w - 2) * fraction, BAR_HEIGHT - 2);
}

// Small text whose right end is at x.
static void draw_text_right(pimoroni::UC8151_Legacy &display, const char *text, int x) {
    int len = strlen(text);
    draw_text(display, spleen8, text, len, x - text_width(spleen8, text, len), spleen8.ascent);
}

void draw_status_bar(pimoroni::UC8151_Legacy &display, float progress, int percent) {
    draw_gauge(display, 0, PROGRESS_WIDTH, progress);

    if (on_usb()) {
        draw_text_right(display, "USB", RIGHT_EDGE);
        return;
    }
    if (percent < 0) return;  // never measured

    draw_gauge(display, BATTERY_X, BATTERY_WIDTH, percent / 100.0f);
    fill_rect(display, BATTERY_X + BATTERY_WIDTH, 2, 1, 3);  // the battery's tip

    char text[5];
    snprintf(text, sizeof text, "%d%%", percent);
    draw_text_right(display, text, BATTERY_X - 2);
}

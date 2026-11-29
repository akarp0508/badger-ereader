#pragma once
#include "drivers/uc8151_legacy/uc8151_legacy.hpp"

// Draws the lock screen's padlock, centred on (center_x, center_y).
void draw_lock_icon(pimoroni::UC8151_Legacy &display, int center_x, int center_y);

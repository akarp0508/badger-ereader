#pragma once
#include "drivers/uc8151_legacy/uc8151_legacy.hpp"

// Draws the status bar into the top 8 pixel rows: reading progress on the
// left, battery on the right ("USB" when on USB power; nothing when
// battery_percent is -1). progress goes from 0.0 to 1.0.
void draw_status_bar(pimoroni::UC8151_Legacy &display, float progress, int battery_percent);

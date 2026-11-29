#pragma once
#include <cstdint>
#include "font.h"

// Draws text onto the page, word-wrapped, starting at byte `start`.
// Text is ISO-8859-2 with one paragraph per '\n' and ends at '\0'.
// Returns the byte where the next page starts.
uint32_t draw_page(pimoroni::UC8151_Legacy &display, const Font &font, const char *text, uint32_t start);

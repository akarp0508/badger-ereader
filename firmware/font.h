#pragma once
#include <cstdint>
#include "drivers/uc8151_legacy/uc8151_legacy.hpp"

// One glyph of a font made by fonts/gen_font.py. The bitmap is w*h bits, row
// by row, MSB first. (x, y) is its top-left corner relative to the pen on the
// baseline, so accents and ogoneks may reach outside the line.
struct Glyph {
    uint16_t offset;  // into Font::bitmap
    uint8_t w, h;
    int8_t x, y;
    uint8_t advance;
};

// Indexed by ISO-8859-2 byte; missing characters have w = h = advance = 0.
struct Font {
    const uint8_t *bitmap;
    uint8_t ascent, descent;  // max extent above / below the baseline
    Glyph glyphs[256];
};

// Width in pixels of len bytes of text.
int text_width(const Font &font, const char *text, int len);

// Draws len bytes of black text with the baseline at y; returns the x after the text.
int draw_text(pimoroni::UC8151_Legacy &display, const Font &font, const char *text, int len, int x, int y);

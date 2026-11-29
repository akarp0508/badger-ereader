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

inline int text_width(const Font &font, const char *text, int len) {
    int w = 0;
    for (int i = 0; i < len; i++) w += font.glyphs[(uint8_t)text[i]].advance;
    return w;
}

// Draws len bytes of black text with the baseline at y; returns the x after the text.
inline int draw_text(pimoroni::UC8151_Legacy &display, const Font &font, const char *text, int len, int x, int y) {
    for (int c = 0; c < len; c++) {
        const Glyph &g = font.glyphs[(uint8_t)text[c]];
        const uint8_t *bits = font.bitmap + g.offset;
        for (int i = 0; i < g.w * g.h; i++) {
            if (bits[i / 8] & (0x80 >> (i % 8)))
                display.pixel(x + g.x + i % g.w, y + g.y + i / g.w, 1);
        }
        x += g.advance;
    }
    return x;
}

#include "font.h"

int text_width(const Font &font, const char *text, int len) {
    int w = 0;
    for (int i = 0; i < len; i++) w += font.glyphs[(uint8_t)text[i]].advance;
    return w;
}

int draw_text(pimoroni::UC8151_Legacy &display, const Font &font, const char *text, int len, int x, int y) {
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

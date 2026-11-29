#pragma once
#include <cstdint>
#include "font.h"

// Text area, same as the old firmware: the top 10 px stay free for status.
constexpr int PAGE_TOP = 10;
constexpr int PAGE_WIDTH = 290;
constexpr int PAGE_BOTTOM = 128;
constexpr int INDENT = 12;  // first line of a paragraph

// Number of bytes up to the next space, newline or end of text.
inline int word_length(const char *text) {
    int len = 0;
    while (text[len] != '\0' && text[len] != ' ' && text[len] != '\n') len++;
    return len;
}

// How many bytes of text fit into max_width (at least 1, so we always progress).
inline int bytes_that_fit(const Font &font, const char *text, int max_width) {
    int len = 0;
    while (text_width(font, text, len + 1) <= max_width) len++;
    return len > 0 ? len : 1;
}

// Draws text onto the page, word-wrapped, starting at byte `start`.
// Text is ISO-8859-2 with one paragraph per '\n' and ends at '\0'.
// Returns the byte where the next page starts.
inline uint32_t draw_page(pimoroni::UC8151_Legacy &display, const Font &font, const char *text, uint32_t start) {
    const int line_height = font.ascent + font.descent + 1;
    const int space_width = font.glyphs[' '].advance;

    uint32_t pos = start;
    int y = PAGE_TOP;  // top of the current line
    bool starts_paragraph = (start == 0 || text[start - 1] == '\n');
    int x = starts_paragraph ? INDENT : 0;
    bool line_empty = true;

    // Moves to the next line; returns false when it no longer fits on the page.
    auto next_line = [&](int indent) {
        y += line_height;
        x = indent;
        line_empty = true;
        return y + line_height - 1 <= PAGE_BOTTOM;
    };

    while (text[pos] != '\0') {
        // End of paragraph: continue on a new, indented line.
        if (text[pos] == '\n') {
            pos++;
            if (!next_line(INDENT)) break;
            continue;
        }

        // Space: leave a gap, except at the start of a line.
        if (text[pos] == ' ') {
            pos++;
            if (!line_empty) x += space_width;
            continue;
        }

        // Word: wrap to the next line if it doesn't fit on this one.
        int len = word_length(text + pos);
        int width = text_width(font, text + pos, len);
        if (x + width > PAGE_WIDTH && !line_empty) {
            if (!next_line(0)) break;
        }

        // Longer than a whole line: draw what fits, the rest wraps next time round.
        if (x + width > PAGE_WIDTH) {
            len = bytes_that_fit(font, text + pos, PAGE_WIDTH - x);
        }

        x = draw_text(display, font, text + pos, len, x, y + font.ascent);
        pos += len;
        line_empty = false;
    }
    return pos;
}

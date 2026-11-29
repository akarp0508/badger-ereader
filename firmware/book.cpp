#include "book.h"
#include <cstring>
#include "flash_layout.h"

// convert.py writes the book at BOOK_OFFSET as:
//   "BOOK"     4 bytes
//   length     4 bytes, little-endian
//   id         4 bytes, little-endian (CRC-32 of the text)
//   text       length bytes, then '\0'
constexpr uint32_t HEADER_SIZE = 12;

bool find_book(Book &book) {
    const uint8_t *flash = flash_bytes(BOOK_OFFSET);
    if (memcmp(flash, "BOOK", 4) != 0) return false;

    memcpy(&book.length, flash + 4, 4);
    memcpy(&book.id, flash + 8, 4);
    book.text = reinterpret_cast<const char *>(flash + HEADER_SIZE);

    // Guard against a damaged header sending us past the book area.
    if (book.length > BOOK_MAX_SIZE - HEADER_SIZE - 1) return false;
    return book.text[book.length] == '\0';
}

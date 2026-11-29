#pragma once
#include <cstdint>

// The book in flash, written there by `converter/convert.py --load`.
struct Book {
    const char *text;  // ISO-8859-2, one paragraph per '\n', ends with '\0'
    uint32_t length;   // bytes of text, without the '\0'
    uint32_t id;       // checksum of the text, tells books apart
};

// Finds the book in flash; returns false if none has been loaded.
bool find_book(Book &book);

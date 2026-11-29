#pragma once
#include <cstdint>

// Reading position, kept in flash because the board powers off after every page.
// See storage.cpp for how it is stored.

constexpr uint32_t EMPTY = 0xFFFFFFFF;  // an erased flash word: "not known yet"

// Keeps the saved position if it belongs to this book, otherwise starts the
// book from page 0. Call once at boot, before the functions below.
void open_book(uint32_t book_id);

// Start byte of a page, or EMPTY if that page hasn't been reached yet.
uint32_t page_start(uint32_t page);
void save_page_start(uint32_t page, uint32_t start);

struct ReaderState {
    uint32_t page;  // the page the reader is on
    bool locked;    // lock screen shown, page buttons ignored
    int battery;    // last measured battery percent, -1 if never measured
};

// The saved state (page 0, unlocked, battery not measured when nothing is saved yet).
ReaderState load_state();
void save_state(ReaderState state);

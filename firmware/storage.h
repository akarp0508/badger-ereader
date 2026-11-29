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

// The page the reader is on (0 when nothing is saved yet).
uint32_t load_current_page();
void save_current_page(uint32_t page);

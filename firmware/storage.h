#pragma once
#include <cstdint>

// Reading position, kept in flash because the board powers off after every page.
// See storage.cpp for the flash layout.

constexpr uint32_t EMPTY = 0xFFFFFFFF;  // an erased flash word: "not known yet"

// Wipes the stored position if the flash doesn't hold our data yet
// (e.g. after the old firmware). Call once at boot.
void check_storage_format();

// Start byte of a page, or EMPTY if that page hasn't been reached yet.
uint32_t page_start(uint32_t page);
void save_page_start(uint32_t page, uint32_t start);

// The page the reader is on (0 when nothing is saved yet).
uint32_t load_current_page();
void save_current_page(uint32_t page);

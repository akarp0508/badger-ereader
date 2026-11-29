#pragma once
#include <cstdint>
#include "hardware/flash.h"

// What lives where in the 2 MB flash (offsets from the start of flash).
//
//   0           program
//   64 KB       book, loaded by convert.py --load (see book.cpp)
//   ...
//   PAGE_TABLE  8 sectors: start byte of each page (see storage.cpp)
//   STATE_LOG   1 sector: current page, lock and battery (see storage.cpp)
//
// convert.py's BOOK_ADDRESS and flash_check.ld must match BOOK_OFFSET.

constexpr uint32_t BOOK_OFFSET = 64 * 1024;  // the program (~30 KB) must fit below
constexpr uint32_t STATE_LOG = PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE;
constexpr uint32_t PAGE_TABLE = STATE_LOG - 8 * FLASH_SECTOR_SIZE;
constexpr uint32_t BOOK_MAX_SIZE = PAGE_TABLE - BOOK_OFFSET;

// Flash is also readable as normal memory at XIP_BASE.
inline const uint8_t *flash_bytes(uint32_t offset) {
    return reinterpret_cast<const uint8_t *>(XIP_BASE + offset);
}

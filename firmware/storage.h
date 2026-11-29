#pragma once
#include <cstdint>
#include <cstring>
#include "hardware/flash.h"
#include "hardware/sync.h"

// Reading position, kept in flash because the board powers off after every page.
//
// The last sectors of the 2 MB flash (the program sits at the start):
//   page table  8 sectors  start byte of page i at word i (page 0 starts at 0)
//   state log   1 sector   current page number, appended on every change
//
// Flash can only turn bits from 1 to 0, and erasing (back to all 1s) works on
// whole 4 KB sectors and wears them out. So both areas only ever write into
// erased (0xFFFFFFFF) words, and the state log is erased only once it is full.

constexpr uint32_t EMPTY = 0xFFFFFFFF;  // an erased flash word
constexpr uint32_t STATE_LOG = PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE;
constexpr uint32_t PAGE_TABLE = STATE_LOG - 8 * FLASH_SECTOR_SIZE;
constexpr uint32_t PAGE_TABLE_SIZE = 8 * FLASH_SECTOR_SIZE / 4;  // pages
constexpr uint32_t STATE_LOG_SIZE = FLASH_SECTOR_SIZE / 4;       // entries

// Flash is also readable as normal memory at XIP_BASE.
inline const uint32_t *flash_words(uint32_t offset) {
    return reinterpret_cast<const uint32_t *>(XIP_BASE + offset);
}

// Writes one word into an erased spot. Flash is programmed in 256-byte pages;
// the rest of the buffer stays 0xFF, which leaves the other words unchanged.
inline void flash_write_word(uint32_t offset, uint32_t value) {
    uint8_t buffer[FLASH_PAGE_SIZE];
    memset(buffer, 0xFF, sizeof buffer);
    memcpy(buffer + offset % FLASH_PAGE_SIZE, &value, sizeof value);

    // The CPU runs code from flash, so nothing may run while it is written.
    uint32_t interrupts = save_and_disable_interrupts();
    flash_range_program(offset - offset % FLASH_PAGE_SIZE, buffer, FLASH_PAGE_SIZE);
    restore_interrupts(interrupts);
}

inline void flash_erase_sector(uint32_t offset) {
    uint32_t interrupts = save_and_disable_interrupts();
    flash_range_erase(offset, FLASH_SECTOR_SIZE);
    restore_interrupts(interrupts);
}

// Word 0 of the page table is free (page 0 always starts at byte 0), so it holds
// a mark saying the data is ours. Without it, e.g. after the old firmware which
// used the same sectors, both areas are wiped and reading starts from page 0.
constexpr uint32_t FORMAT_MARK = 0x52454144;  // "READ"

inline void reset_reading_position() {
    for (uint32_t sector = PAGE_TABLE; sector <= STATE_LOG; sector += FLASH_SECTOR_SIZE)
        flash_erase_sector(sector);
    flash_write_word(PAGE_TABLE, FORMAT_MARK);
}

inline void check_storage_format() {
    if (flash_words(PAGE_TABLE)[0] != FORMAT_MARK) reset_reading_position();
}

// Start byte of a page, or EMPTY if that page hasn't been reached yet.
inline uint32_t page_start(uint32_t page) {
    if (page == 0) return 0;
    if (page >= PAGE_TABLE_SIZE) return EMPTY;
    return flash_words(PAGE_TABLE)[page];
}

inline void save_page_start(uint32_t page, uint32_t start) {
    if (page_start(page) == EMPTY && page < PAGE_TABLE_SIZE)
        flash_write_word(PAGE_TABLE + page * 4, start);
}

// Index of the newest state log entry, or -1 if the log is empty.
inline int newest_state_entry() {
    const uint32_t *log = flash_words(STATE_LOG);
    int newest = -1;
    while (newest + 1 < (int)STATE_LOG_SIZE && log[newest + 1] != EMPTY) newest++;
    return newest;
}

inline uint32_t load_current_page() {
    int newest = newest_state_entry();
    return newest < 0 ? 0 : flash_words(STATE_LOG)[newest];
}

inline void save_current_page(uint32_t page) {
    if (page == load_current_page()) return;  // spare the flash

    int next = newest_state_entry() + 1;
    if (next == (int)STATE_LOG_SIZE) {  // log full: start over
        flash_erase_sector(STATE_LOG);
        next = 0;
    }
    flash_write_word(STATE_LOG + next * 4, page);
}

#include "storage.h"
#include <cstring>
#include "hardware/sync.h"
#include "flash_layout.h"

// Two areas at the end of flash (see flash_layout.h):
//   page table  start byte of page i at word i; word 0 holds the book id
//               instead, since page 0 always starts at byte 0
//   state log   current page number and lock, appended on every change
//
// Flash can only turn bits from 1 to 0, and erasing (back to all 1s) works on
// whole 4 KB sectors and wears them out. So both areas only ever write into
// erased (0xFFFFFFFF) words, and the state log is erased only once it is full.

constexpr uint32_t PAGE_TABLE_SIZE = 8 * FLASH_SECTOR_SIZE / 4;  // pages
constexpr uint32_t STATE_LOG_SIZE = FLASH_SECTOR_SIZE / 4;       // entries

static const uint32_t *flash_words(uint32_t offset) {
    return reinterpret_cast<const uint32_t *>(flash_bytes(offset));
}

// Writes one word into an erased spot. Flash is programmed in 256-byte pages;
// the rest of the buffer stays 0xFF, which leaves the other words unchanged.
static void flash_write_word(uint32_t offset, uint32_t value) {
    uint8_t buffer[FLASH_PAGE_SIZE];
    memset(buffer, 0xFF, sizeof buffer);
    memcpy(buffer + offset % FLASH_PAGE_SIZE, &value, sizeof value);

    // The CPU runs code from flash, so nothing may run while it is written.
    uint32_t interrupts = save_and_disable_interrupts();
    flash_range_program(offset - offset % FLASH_PAGE_SIZE, buffer, FLASH_PAGE_SIZE);
    restore_interrupts(interrupts);
}

static void flash_erase_sector(uint32_t offset) {
    uint32_t interrupts = save_and_disable_interrupts();
    flash_range_erase(offset, FLASH_SECTOR_SIZE);
    restore_interrupts(interrupts);
}

// Index of the newest state log entry, or -1 if the log is empty.
static int newest_state_entry() {
    const uint32_t *log = flash_words(STATE_LOG);
    int newest = -1;
    while (newest + 1 < (int)STATE_LOG_SIZE && log[newest + 1] != EMPTY) newest++;
    return newest;
}

void open_book(uint32_t book_id) {
    if (flash_words(PAGE_TABLE)[0] == book_id) return;

    // A different book (or the old firmware's data): wipe both areas, so
    // reading starts from page 0.
    for (uint32_t sector = PAGE_TABLE; sector <= STATE_LOG; sector += FLASH_SECTOR_SIZE)
        flash_erase_sector(sector);
    flash_write_word(PAGE_TABLE, book_id);
}

uint32_t page_start(uint32_t page) {
    if (page == 0) return 0;
    if (page >= PAGE_TABLE_SIZE) return EMPTY;
    return flash_words(PAGE_TABLE)[page];
}

void save_page_start(uint32_t page, uint32_t start) {
    if (page_start(page) == EMPTY && page < PAGE_TABLE_SIZE)
        flash_write_word(PAGE_TABLE + page * 4, start);
}

// A state log entry packs the whole ReaderState into one 32-bit word:
//   bits  0-23  page
//   bits 24-30  battery percent + 1 (0 = not measured, so entries written
//               before the battery was stored read as "not measured")
//   bit  31     locked
constexpr uint32_t PAGE_MASK = 0x00FFFFFF;
constexpr int BATTERY_SHIFT = 24;
constexpr uint32_t BATTERY_MASK = 0x7F;
constexpr uint32_t LOCKED_BIT = 1u << 31;

static ReaderState unpack(uint32_t entry) {
    ReaderState state;
    state.page = entry & PAGE_MASK;
    state.battery = (int)((entry >> BATTERY_SHIFT) & BATTERY_MASK) - 1;
    state.locked = (entry & LOCKED_BIT) != 0;
    return state;
}

static uint32_t pack(ReaderState state) {
    return (state.page & PAGE_MASK) |
           ((uint32_t)(state.battery + 1) << BATTERY_SHIFT) |
           (state.locked ? LOCKED_BIT : 0);
}

ReaderState load_state() {
    int newest = newest_state_entry();
    if (newest < 0) return unpack(0);
    return unpack(flash_words(STATE_LOG)[newest]);
}

void save_state(ReaderState state) {
    if (pack(state) == pack(load_state())) return;  // unchanged: spare the flash

    int next = newest_state_entry() + 1;
    if (next == (int)STATE_LOG_SIZE) {  // log full: start over
        flash_erase_sector(STATE_LOG);
        next = 0;
    }
    flash_write_word(STATE_LOG + next * 4, pack(state));
}

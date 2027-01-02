#include "storage.hpp"

#include <cstring>

#include "hardware/flash.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"

namespace {
// Power-loss-safe A/B ping-pong storage across the last two 4 KB flash sectors.
// Bump VERSION whenever the layout of Config changes.
constexpr uint32_t MAGIC = 0x4d434950;  // "PICM"
constexpr uint32_t VERSION = 2;
constexpr uint32_t SLOT_OFFSETS[2] = {
    PICO_FLASH_SIZE_BYTES - 2 * FLASH_SECTOR_SIZE,
    PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE,
};

struct Record {
    uint32_t magic;
    uint32_t version;
    uint32_t sequence;
    Config config;
    uint32_t checksum;
};

constexpr size_t WRITE_SIZE = (sizeof(Record) + FLASH_PAGE_SIZE - 1) / FLASH_PAGE_SIZE * FLASH_PAGE_SIZE;
static_assert(WRITE_SIZE <= FLASH_SECTOR_SIZE);

uint32_t checksum(const Record &record) {
    const auto *bytes = reinterpret_cast<const uint8_t *>(&record);
    const size_t len = offsetof(Record, checksum);
    uint32_t hash = 2166136261u;  // FNV-1a
    for (size_t i = 0; i < len; i++) hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

const Record *slot_ptr(int slot) {
    return reinterpret_cast<const Record *>(XIP_BASE + SLOT_OFFSETS[slot]);
}

bool slot_valid(const Record *record) {
    return record->magic == MAGIC
        && record->version == VERSION
        && record->checksum == checksum(*record)
        && config_valid(record->config);
}

// Returns 0 or 1 for the active slot, or -1 if neither slot is valid.
int active_slot() {
    const bool valid0 = slot_valid(slot_ptr(0));
    const bool valid1 = slot_valid(slot_ptr(1));
    if (valid0 && valid1) {
        return slot_ptr(1)->sequence > slot_ptr(0)->sequence ? 1 : 0;
    }
    if (valid0) return 0;
    if (valid1) return 1;
    return -1;
}
} // namespace

Config storage_load() {
    const int slot = active_slot();
    if (slot >= 0) return slot_ptr(slot)->config;
    return default_config();
}

bool storage_save(const Config &config) {
    const int current = active_slot();
    if (current >= 0 && memcmp(&slot_ptr(current)->config, &config, sizeof(Config)) == 0) {
        return true;  // Unchanged: spare the flash
    }

    const int target = current == 0 ? 1 : 0;
    const uint32_t next_seq = current >= 0 ? slot_ptr(current)->sequence + 1 : 1;

    static uint8_t page[WRITE_SIZE];
    memset(page, 0xff, sizeof(page));
    Record record = {MAGIC, VERSION, next_seq, config, 0};
    record.checksum = checksum(record);
    memcpy(page, &record, sizeof(record));

    const uint32_t offset = SLOT_OFFSETS[target];
    const uint32_t interrupts = save_and_disable_interrupts();
    flash_range_erase(offset, FLASH_SECTOR_SIZE);
    flash_range_program(offset, page, sizeof(page));
    restore_interrupts(interrupts);
    return memcmp(slot_ptr(target), page, sizeof(page)) == 0;
}

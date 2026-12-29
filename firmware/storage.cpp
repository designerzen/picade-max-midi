#include "storage.hpp"

#include <cstring>

#include "hardware/flash.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"

namespace {
// Bump VERSION whenever the layout of Config changes.
constexpr uint32_t MAGIC = 0x4d434950;  // "PICM"
constexpr uint32_t VERSION = 1;
constexpr uint32_t OFFSET = PICO_FLASH_SIZE_BYTES - FLASH_SECTOR_SIZE;

struct Record {
    uint32_t magic;
    uint32_t version;
    Config config;
    uint32_t checksum;
};

constexpr size_t WRITE_SIZE = (sizeof(Record) + FLASH_PAGE_SIZE - 1) / FLASH_PAGE_SIZE * FLASH_PAGE_SIZE;
static_assert(WRITE_SIZE <= FLASH_SECTOR_SIZE);

uint32_t checksum(const Config &config) {
    const auto *bytes = reinterpret_cast<const uint8_t *>(&config);
    uint32_t hash = 2166136261u;  // FNV-1a
    for (size_t i = 0; i < sizeof(Config); i++) hash = (hash ^ bytes[i]) * 16777619u;
    return hash;
}

const Record *saved() { return reinterpret_cast<const Record *>(XIP_BASE + OFFSET); }
} // namespace

Config storage_load() {
    const Record *record = saved();
    if (record->magic == MAGIC && record->version == VERSION
        && record->checksum == checksum(record->config) && config_valid(record->config)) {
        return record->config;
    }
    return default_config();
}

bool storage_save(const Config &config) {
    static uint8_t page[WRITE_SIZE];
    memset(page, 0xff, sizeof(page));
    const Record record = {MAGIC, VERSION, config, checksum(config)};
    memcpy(page, &record, sizeof(record));

    if (memcmp(saved(), page, sizeof(page)) == 0) return true;  // Spare the flash

    const uint32_t interrupts = save_and_disable_interrupts();
    flash_range_erase(OFFSET, FLASH_SECTOR_SIZE);
    flash_range_program(OFFSET, page, sizeof(page));
    restore_interrupts(interrupts);
    return memcmp(saved(), page, sizeof(page)) == 0;
}

#pragma once

#include "config.hpp"

// Returns the saved configuration, or the defaults if there is none.
Config storage_load();
// Briefly stalls the board while the flash is written.
bool storage_save(const Config &config);

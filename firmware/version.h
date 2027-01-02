#pragma once

// Single source of truth for firmware version (shared by C and C++).
#define FW_VERSION_MAJOR 1
#define FW_VERSION_MINOR 0
#define FW_VERSION_PATCH 0

// USB bcdDevice in binary-coded decimal (0xMMmm).
#define FW_BCD_DEVICE ((FW_VERSION_MAJOR << 8) | FW_VERSION_MINOR)

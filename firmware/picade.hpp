#pragma once

#include <cstdint>

void picade_init();

// Debounced state of the 40-bit button matrix. Call once per millisecond.
uint64_t picade_read_buttons();

// Detents turned since the last call, positive for clockwise. Call as often as
// possible.
int picade_read_encoder();

// Debounced state of the dial's push switch. Call once per millisecond.
bool picade_read_push();

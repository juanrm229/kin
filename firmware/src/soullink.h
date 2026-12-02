// Soul Link: two KINs exchange a small gift when they are bumped together.
// Both must have the Soul Link screen open. Each KIN feels the tap with its ADXL345
// and broadcasts a 16-byte packet over ESP-NOW at very low power. A gift is accepted
// only when both taps land within SOUL_LINK_PAIR_MS of each other.
#pragma once
#include <stddef.h>

#include "world.h"

namespace soullink {

// Runs the whole flow (about 20 seconds max). Writes a sentence for the screen into out.
bool run(kin::World& W, char* out, size_t n);

}  // namespace soullink

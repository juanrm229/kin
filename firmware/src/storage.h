// Keeps KIN's life safe in flash: a snapshot of the world plus an append-only action log.
// seed + birth + log is enough to rebuild the whole life (see docs/07-dunia-kin.md).
#pragma once
#include <Arduino.h>

#include "world.h"

namespace storage {

// action log op codes (one 8-byte record per action)
enum Op : uint8_t { OP_POKE = 0, OP_RITUAL = 1, OP_MOVE = 2, OP_LINK = 3, OP_OPEN = 4, OP_REPLY = 5, OP_CAPSULE = 6, OP_ASK = 7 };

bool begin();
bool loadWorld(kin::World& W);
bool saveWorld(const kin::World& W);
void logAction(uint32_t t, uint8_t op, uint8_t arg);
uint32_t logCount();
// prints "LOG <hex16>" lines for every record
void dumpLog(Print& out);
void wipe();

}  // namespace storage

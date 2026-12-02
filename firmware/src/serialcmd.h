// Text commands over USB serial (115200). Used by web/meja (Meja KIN) and by hand.
//   HELP | INFO | TIME 2026-12-02T14:05:00 | EXPORT | DUMP | SELFTEST | RESET YA
#pragma once
#include <Arduino.h>

#include "world.h"

namespace serialcmd {

// read and run any complete command lines; returns true if the screen should be redrawn
bool poll(kin::World& W);
// true if a command arrived recently (keeps KIN awake while Meja KIN is talking)
bool recentlyActive();

}  // namespace serialcmd

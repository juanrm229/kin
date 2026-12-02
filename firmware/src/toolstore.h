// Keeps the Saku tools (tools.h) in flash and handles their serial commands.
// The tools live apart from the world: they never change KIN's life, its digest or its log.
#pragma once
#include <Arduino.h>

#include "tools.h"

namespace toolstore {

tools::State& get();
void begin(uint32_t now);  // load /tools.bin, or start fresh
void touch();              // something changed; save before sleep
void saveIfDirty();
void pressed(uint32_t now);  // the owner is here (button or Meja KIN): resets the lost-mode countdown
void wipe();

// Runs one tools command line (SET, QR, BUKU, TEMAN, TANGGAL, HILANG, ALAT).
// Returns false if the line is not a tools command. *redraw is set when the screen should change.
bool command(const char* cmd, uint32_t now, bool* redraw);
void help(Print& out);

}  // namespace toolstore

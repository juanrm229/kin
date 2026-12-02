// KIN's room, drawn on a 100x62 logical grid scaled 2x onto the 200x200 e-paper.
// web/sim.js draws the same scene with the same coordinates.
#pragma once
#include <Adafruit_GFX.h>

#include "world.h"

namespace art {

constexpr int SCENE_Y = 17;  // screen y where the room starts
constexpr int SCALE = 2;

// ink = black pixel, paper = white pixel (GxEPD_BLACK / GxEPD_WHITE)
// books = books the owner finished (Saku reading tracker); up to four lie on the table
void drawScene(Adafruit_GFX& g, const kin::World& W, uint16_t ink, uint16_t paper, int books = 0);

}  // namespace art

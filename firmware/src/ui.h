// Screens and menus for the 200x200 e-paper. Three buttons: A = next, B = choose, C = back.
#pragma once
#include <Arduino.h>

#include "world.h"

namespace ui {

void begin(bool coldBoot);
void hibernate();

// what the screen shows while KIN sleeps: the room, or the face chosen in Saku (name card,
// QRIS, prayer times), or the lost-mode sign. full = do a full (flashing) refresh to clear ghosting
void drawHome(const kin::World& W, uint16_t batteryMv, bool full);
// one-off message screen (low battery, clock lost, Soul Link waiting)
void drawMessage(const char* title, const char* body, bool full);

// handle a button press; returns false when back on the home screen
bool press(char btn, kin::World& W);
bool atHome();
// true when the face does not change with time (name card, QRIS, lost sign): no timer redraw needed
bool faceIsStatic();
void goHome();
void redraw(const kin::World& W);

}  // namespace ui

// provided by main.cpp
uint32_t kinNowMinutes();
uint16_t kinBatteryMv();
void kinWorldChanged();

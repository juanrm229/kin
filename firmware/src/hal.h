// Small drivers for KIN S1 hardware: PCF8563 clock, ADXL345 motion, battery, buttons.
#pragma once
#include <Arduino.h>

namespace hal {

void beginI2C();

// ---- clock (PCF8563). Time is kept as local wall-clock seconds since 2026-01-01 00:00 ----
bool rtcPresent();
bool rtcRead(uint32_t* kinSeconds, bool* timeValid);
bool rtcWrite(uint32_t kinSeconds);

// ---- motion (ADXL345) ----
enum class AccMode { Off, Activity, Inactivity, Tap };
bool accPresent();
void accSetMode(AccMode m);
uint8_t accReadSource();  // reading clears the latched interrupt
constexpr uint8_t ACC_SRC_SINGLE_TAP = 0x40, ACC_SRC_DOUBLE_TAP = 0x20, ACC_SRC_ACTIVITY = 0x10, ACC_SRC_INACTIVITY = 0x08;

// ---- battery ----
uint16_t batteryMv();
uint8_t batteryPercent(uint16_t mv);
bool usbPowered();  // Saku only: true while the 5V pin sees USB

// ---- buttons ----
void buttonsBegin();
// returns 'A', 'B', 'C' on a fresh press, or 0
char buttonsPoll();
bool anyButtonDown();

}  // namespace hal

#include "hal.h"

#include <Wire.h>
#include <driver/gpio.h>

#include "config.h"
#include "world.h"

namespace hal {

static uint8_t bcd2bin(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t bin2bcd(uint8_t v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }

static bool writeReg(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}
static bool readRegs(uint8_t addr, uint8_t reg, uint8_t* buf, uint8_t n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)addr, (int)n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}
static bool present(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

void beginI2C() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
}

// ---------------- PCF8563 ----------------
bool rtcPresent() { return present(ADDR_PCF8563); }

bool rtcRead(uint32_t* kinSeconds, bool* timeValid) {
  uint8_t r[7];
  if (!readRegs(ADDR_PCF8563, 0x02, r, 7)) return false;
  *timeValid = !(r[0] & 0x80);  // VL bit: clock integrity lost
  int sec = bcd2bin(r[0] & 0x7F), min = bcd2bin(r[1] & 0x7F), hour = bcd2bin(r[2] & 0x3F);
  int day = bcd2bin(r[3] & 0x3F), mon = bcd2bin(r[5] & 0x1F), year = 2000 + bcd2bin(r[6]);
  if (mon < 1 || mon > 12 || day < 1 || day > 31 || year < 2026) { *timeValid = false; *kinSeconds = 0; return true; }
  *kinSeconds = kin::minutesFrom(year, mon, day, hour, min) * 60u + (uint32_t)sec;
  return true;
}

bool rtcWrite(uint32_t kinSeconds) {
  uint32_t minutes = kinSeconds / 60;
  int y, m, d;
  kin::dateOf((int32_t)(minutes / 1440), &y, &m, &d);
  uint32_t mod = minutes % 1440;
  Wire.beginTransmission(ADDR_PCF8563);
  Wire.write(0x00);
  Wire.write(0x00);  // control 1: normal mode
  Wire.write(0x00);  // control 2: no alarms/timers
  Wire.write(bin2bcd(kinSeconds % 60));  // seconds, VL cleared
  Wire.write(bin2bcd(mod % 60));
  Wire.write(bin2bcd(mod / 60));
  Wire.write(bin2bcd(d));
  Wire.write(0);  // weekday, unused
  Wire.write(bin2bcd(m));
  Wire.write(bin2bcd(y - 2000));
  return Wire.endTransmission() == 0;
}

// ---------------- ADXL345 ----------------
enum : uint8_t {
  R_DEVID = 0x00, R_THRESH_TAP = 0x1D, R_DUR = 0x21, R_LATENT = 0x22, R_WINDOW = 0x23, R_THRESH_ACT = 0x24,
  R_THRESH_INACT = 0x25, R_TIME_INACT = 0x26, R_ACT_INACT_CTL = 0x27, R_TAP_AXES = 0x2A, R_BW_RATE = 0x2C,
  R_POWER_CTL = 0x2D, R_INT_ENABLE = 0x2E, R_INT_MAP = 0x2F, R_INT_SOURCE = 0x30, R_DATA_FORMAT = 0x31
};

bool accPresent() {
  uint8_t id = 0;
  return readRegs(ADDR_ADXL345, R_DEVID, &id, 1) && id == 0xE5;
}

void accSetMode(AccMode m) {
  writeReg(ADDR_ADXL345, R_INT_ENABLE, 0x00);
  writeReg(ADDR_ADXL345, R_POWER_CTL, 0x00);           // standby while configuring
  writeReg(ADDR_ADXL345, R_DATA_FORMAT, 0x29);         // INT active-low, full-res, +-4 g
  writeReg(ADDR_ADXL345, R_INT_MAP, 0x00);             // everything on INT1
  if (m == AccMode::Off) { accReadSource(); return; }
  if (m == AccMode::Tap) {
    writeReg(ADDR_ADXL345, R_BW_RATE, 0x0A);           // 100 Hz, normal power
    writeReg(ADDR_ADXL345, R_THRESH_TAP, 40);          // 2.5 g (62.5 mg/LSB)
    writeReg(ADDR_ADXL345, R_DUR, 0x18);               // 15 ms
    writeReg(ADDR_ADXL345, R_LATENT, 0x00);
    writeReg(ADDR_ADXL345, R_WINDOW, 0x00);
    writeReg(ADDR_ADXL345, R_TAP_AXES, 0x07);
    accReadSource();
    writeReg(ADDR_ADXL345, R_INT_ENABLE, ACC_SRC_SINGLE_TAP);
  } else {
    writeReg(ADDR_ADXL345, R_BW_RATE, 0x17);           // 12.5 Hz, low-power mode
    writeReg(ADDR_ADXL345, R_THRESH_ACT, 6);           // 0.375 g
    writeReg(ADDR_ADXL345, R_THRESH_INACT, 3);         // 0.19 g
    writeReg(ADDR_ADXL345, R_TIME_INACT, 45);          // still for 45 s = walk ended
    writeReg(ADDR_ADXL345, R_ACT_INACT_CTL, 0xFF);     // ac-coupled, all axes
    accReadSource();
    writeReg(ADDR_ADXL345, R_INT_ENABLE, m == AccMode::Activity ? ACC_SRC_ACTIVITY : ACC_SRC_INACTIVITY);
  }
  writeReg(ADDR_ADXL345, R_POWER_CTL, 0x08);           // measure
}

uint8_t accReadSource() {
  uint8_t s = 0;
  readRegs(ADDR_ADXL345, R_INT_SOURCE, &s, 1);
  return s;
}

// ---------------- battery ----------------
static bool usb = false;

uint16_t batteryMv() {
  analogSetPinAttenuation(PIN_BAT_ADC, ADC_11db);
  uint32_t acc = 0;
  for (int i = 0; i < 8; i++) acc += analogReadMilliVolts(PIN_BAT_ADC);
  uint32_t mv = (uint32_t)((acc / 8) * BAT_DIVIDER);
#ifdef USB_PRESENT_MV
  // Saku: we see the 5V pin. On USB it reads ~5 V and the cell is charging, so report full.
  usb = mv > USB_PRESENT_MV;
  if (usb) return 4200;
#endif
  if (mv < 1000) return (uint16_t)mv;  // nothing connected to the divider
  return (uint16_t)(mv + BAT_SENSE_DROP_MV);
}

bool usbPowered() { return usb; }

uint8_t batteryPercent(uint16_t mv) {
  // rough LiPo curve under light load
  static const uint16_t pts[][2] = {{4150, 100}, {4000, 85}, {3900, 72}, {3800, 55}, {3720, 40},
                                    {3650, 25}, {3550, 12}, {3450, 5}, {3300, 0}};
  if (mv >= pts[0][0]) return 100;
  for (int i = 1; i < 9; i++)
    if (mv >= pts[i][0])
      return (uint8_t)(pts[i][1] + (pts[i - 1][1] - pts[i][1]) * (mv - pts[i][0]) / (pts[i - 1][0] - pts[i][0]));
  return 0;
}

// ---------------- buttons ----------------
static const uint8_t PINS[3] = {PIN_BTN_A, PIN_BTN_B, PIN_BTN_C};
static bool lastDown[3];
static uint32_t lastChange[3];

void buttonsBegin() {
#ifdef KIN_HOLD_BUTTON_PULLUPS
  // release the pad hold that kept the pull-ups on during deep sleep
  gpio_deep_sleep_hold_dis();
  for (int i = 0; i < 3; i++) gpio_hold_dis((gpio_num_t)PINS[i]);
#endif
  for (int i = 0; i < 3; i++) {
    pinMode(PINS[i], INPUT_PULLUP);
    lastDown[i] = digitalRead(PINS[i]) == LOW;
    lastChange[i] = millis();
  }
}

char buttonsPoll() {
  uint32_t now = millis();
  for (int i = 0; i < 3; i++) {
    bool down = digitalRead(PINS[i]) == LOW;
    if (down != lastDown[i] && now - lastChange[i] > 25) {
      lastDown[i] = down;
      lastChange[i] = now;
      if (down) return (char)('A' + i);
    }
  }
  return 0;
}

bool anyButtonDown() {
  for (int i = 0; i < 3; i++) if (digitalRead(PINS[i]) == LOW) return true;
  return false;
}

}  // namespace hal

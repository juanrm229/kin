// KIN S1 - pin map and tuning. Matches docs/04-pengawatan.md and hardware/wiring/pinout.csv.
#pragma once

#ifndef KIN_FW_VERSION
#define KIN_FW_VERSION "s1-dev"
#endif

// ---- ESP32-C3 SuperMini pins ----
// Wake-capable pins on ESP32-C3 deep sleep are GPIO0..GPIO5 only.
#define PIN_BAT_ADC   0   // battery divider 1M/1M + 100nF
#define PIN_EPD_RST   1
#define PIN_BTN_A     2   // to GND, external 100k pull-up (GPIO2 is a strapping pin)
#define PIN_BTN_B     3
#define PIN_BTN_C     4
#define PIN_ACC_INT   5   // ADXL345 INT1, configured active-low
#define PIN_EPD_SCK   6
#define PIN_EPD_MOSI  7
#define PIN_I2C_SDA   8   // also the onboard blue LED (active low); remove LED for lowest power
#define PIN_I2C_SCL   9   // also the BOOT button
#define PIN_EPD_CS    10
#define PIN_EPD_DC    21  // U0TXD: the ROM prints its boot log here; DC is a display input, so that is harmless
#define PIN_EPD_BUSY  20  // U0RXD: an input at boot, safe for the display BUSY output

// ---- I2C addresses ----
#define ADDR_ADXL345  0x53  // SDO tied to GND
#define ADDR_PCF8563  0x51

// ---- behaviour ----
#define TICK_MINUTES          15      // timer wake to update the room
#define FULL_REFRESH_EVERY    8       // partial updates between full e-paper refreshes
#define IDLE_SLEEP_MS         45000   // awake with no button -> sleep
#define USB_IDLE_SLEEP_MS     600000  // stay awake longer while Meja KIN is connected
#define SOUL_LINK_WINDOW_MS   20000   // how long KIN waits for a bump
#define SOUL_LINK_PAIR_MS     1500    // both taps must land within this window
#define SOUL_LINK_TX_QDBM     8       // ESP-NOW TX power in 0.25 dBm (8 = 2 dBm, short range on purpose)
#define SOUL_LINK_MIN_RSSI    -60     // ignore far-away KINs (only used where RSSI is available)
#define MOVE_MIN_SESSION      2       // minutes of movement before it counts

// ---- edition ----
// KIN_EDITION_SAKU: the no-solder build (docs/12-edisi-saku.md). Same pins, but
//  - power comes from the HW-566 expansion board: battery -> 5V pin -> board LDO,
//    so GPIO0 measures the 5V pin through 1M/1M (battery minus a small drop, or 5 V on USB)
//  - buttons have no external resistors: internal pull-ups are held through deep sleep
#ifdef KIN_EDITION_SAKU
#define KIN_EDITION           "saku"
#define BAT_LOW_MV            3600    // the board LDO needs more headroom than the MCP1700
#define BAT_EMPTY_MV          3450
#define BAT_SENSE_DROP_MV     100     // battery minus 5V pin on battery power; measure and adjust
#define USB_PRESENT_MV        4500    // 5V pin above this means USB is plugged in
#define KIN_HOLD_BUTTON_PULLUPS 1
#else
#ifdef KIN_EDITION_KARTU
#define KIN_EDITION           "kartu"  // card-sized S1 (docs/13-edisi-kartu.md): same parts and pins, thin case
#else
#define KIN_EDITION           "s1"
#endif
// ---- battery (mV at the cell) ----
#define BAT_LOW_MV            3450    // "KIN mengantuk" screen, slower ticks
#define BAT_EMPTY_MV          3300    // final screen, wake only on button
#define BAT_SENSE_DROP_MV     0
#endif
#define BAT_DIVIDER           2.0f

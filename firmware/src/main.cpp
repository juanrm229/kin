// KIN S1 - a little life alongside yours.
//
// The device spends almost all of its time in deep sleep. It wakes for:
//   - a button (A, B, C)       -> interactive session, then sleep after 45 s idle
//   - the timer (every 15 min) -> move the world forward, refresh the room
//   - the accelerometer        -> count minutes you walk together
// The e-paper keeps showing the room (or the face picked in Saku) while everything is asleep.

#include <Arduino.h>
#include <esp_random.h>
#include <esp_sleep.h>
#include <driver/gpio.h>

#include "config.h"
#include "hal.h"
#include "serialcmd.h"
#include "storage.h"
#include "toolstore.h"
#include "ui.h"
#include "world.h"

RTC_DATA_ATTR static kin::World rtcWorld;
RTC_DATA_ATTR static bool rtcWorldValid = false;
RTC_DATA_ATTR static uint32_t moveStartSec = 0;
RTC_DATA_ATTR static uint32_t savedDigest = 0;
RTC_DATA_ATTR static uint8_t ticks = 0;
RTC_DATA_ATTR static bool clockLost = false;
RTC_DATA_ATTR static uint32_t fallbackSec = 0;  // last known time if the clock chip fails

static kin::World& W = rtcWorld;
static uint32_t bootMs = 0;

// ---------- services used by the other modules ----------
static uint32_t nowSeconds() {
  uint32_t s;
  bool valid;
  if (hal::rtcRead(&s, &valid) && valid && s) {
    fallbackSec = s;
    return s;
  }
  return fallbackSec + (millis() - bootMs) / 1000;
}
uint32_t kinNowMinutes() {
  uint32_t m = nowSeconds() / 60;
  return m < W.t ? W.t : m;  // the world never runs backwards
}
uint16_t kinBatteryMv() { return hal::batteryMv(); }
void kinWorldChanged() {}
void kinClockSet() { clockLost = false; }

static void born() {
  uint32_t s;
  bool valid;
  uint32_t birth = (hal::rtcRead(&s, &valid) && valid && s) ? s / 60 : kin::minutesFrom(2026, 12, 1, 8, 0);
  kin::newWorld(W, esp_random(), birth);
  storage::saveWorld(W);
  savedDigest = kin::digest(W);
}
void kinRebirth() {
  storage::wipe();
  born();
  ui::goHome();
}

// ---------- sleep ----------
static void saveIfChanged() {
  uint32_t d = kin::digest(W);
  if (d != savedDigest && storage::saveWorld(W)) savedDigest = d;
  toolstore::saveIfDirty();
}

[[noreturn]] static void sleepNow(bool timer) {
  saveIfChanged();
  ui::hibernate();
  // don't fall asleep with a finger still on a button, or we'd wake right away
  uint32_t t0 = millis();
  while (hal::anyButtonDown() && millis() - t0 < 3000) delay(10);

  if (timer) {
    uint16_t mv = hal::batteryMv();
    uint32_t period = (mv && mv < BAT_LOW_MV ? 60 : TICK_MINUTES) * 60;
    uint32_t s = nowSeconds();
    uint32_t wait = period - (s % period);  // line up with the quarter hour
    if (wait < 30) wait += period;
    esp_sleep_enable_timer_wakeup((uint64_t)wait * 1000000ULL);
  }
  const gpio_num_t pins[] = {(gpio_num_t)PIN_BTN_A, (gpio_num_t)PIN_BTN_B, (gpio_num_t)PIN_BTN_C};
  for (gpio_num_t p : pins) {
    gpio_pullup_en(p);
    gpio_pulldown_dis(p);
#ifdef KIN_HOLD_BUTTON_PULLUPS
    gpio_hold_en(p);  // no external resistors on Saku: keep the internal pull-ups through deep sleep
#endif
  }
#ifdef KIN_HOLD_BUTTON_PULLUPS
  gpio_deep_sleep_hold_en();
#endif
  uint64_t mask = (1ULL << PIN_BTN_A) | (1ULL << PIN_BTN_B) | (1ULL << PIN_BTN_C);
  if (hal::accPresent()) mask |= (1ULL << PIN_ACC_INT);
  esp_deep_sleep_enable_gpio_wakeup(mask, ESP_GPIO_WAKEUP_GPIO_LOW);
  esp_deep_sleep_start();
}

// ---------- wake handlers ----------
static void handleMotion() {
  uint8_t src = hal::accReadSource();
  uint32_t s = nowSeconds();
  if (src & hal::ACC_SRC_ACTIVITY) {
    tools::State& T = toolstore::get();
    if (T.lost) { tools::lostMoved(T, kinNowMinutes()); toolstore::touch(); }  // someone picked it up
    moveStartSec = s;
    hal::accSetMode(hal::AccMode::Inactivity);
  } else if (src & hal::ACC_SRC_INACTIVITY) {
    if (moveStartSec && s > moveStartSec + 45) {
      int minutes = (int)((s - moveStartSec - 45) / 60);  // the last 45 s were standing still
      if (minutes >= MOVE_MIN_SESSION) {
        uint32_t now = kinNowMinutes();
        kin::move(W, now, minutes, nullptr);
        storage::logAction(now, storage::OP_MOVE, (uint8_t)(minutes > 255 ? 255 : minutes));
      }
    }
    moveStartSec = 0;
    hal::accSetMode(hal::AccMode::Activity);
  } else {
    hal::accSetMode(moveStartSec ? hal::AccMode::Inactivity : hal::AccMode::Activity);
  }
}

static void interactive(char first) {
  if (clockLost)
    ui::drawMessage("Jamku berhenti",
                    "Sepertinya aku tertidur lama sekali. Sambungkan aku ke Meja KIN supaya jamnya benar lagi. "
                    "Tekan tombol apa saja untuk lanjut.", true);
  else if (first) {
    ui::press(first, W);
    ui::redraw(W);
  } else {
    ui::redraw(W);
  }
  uint32_t last = millis();
  bool messageShown = clockLost;
  for (;;) {
    char b = hal::buttonsPoll();
    if (b) {
      if (messageShown) { messageShown = false; ui::goHome(); kin::advance(W, kinNowMinutes()); ui::redraw(W); }
      else { kin::advance(W, kinNowMinutes()); ui::press(b, W); ui::redraw(W); }
      last = millis();
    }
    if (serialcmd::poll(W)) { kin::advance(W, kinNowMinutes()); ui::redraw(W); }
    // Meja KIN keeps KIN awake for up to USB_IDLE_SLEEP_MS after its last command
    if (millis() - last > IDLE_SLEEP_MS && !serialcmd::recentlyActive()) break;
    delay(10);
  }
  ui::goHome();
  kin::advance(W, kinNowMinutes());
  ui::drawHome(W, hal::batteryMv(), false);
}

void setup() {
  bootMs = millis();
  Serial.begin(115200);
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  bool cold = cause == ESP_SLEEP_WAKEUP_UNDEFINED;
  uint64_t gpioMask = cause == ESP_SLEEP_WAKEUP_GPIO ? esp_sleep_get_gpio_wakeup_status() : 0;

  hal::beginI2C();
  hal::buttonsBegin();
  pinMode(PIN_ACC_INT, INPUT_PULLUP);
  storage::begin();

  if (!rtcWorldValid) {
    if (!storage::loadWorld(W)) born();
    savedDigest = kin::digest(W);
    rtcWorldValid = true;
  }

  // clock check: a lost clock must not throw the world into the past or a random future.
  // A valid clock that is merely behind the world (set backwards on purpose) is kept:
  // kinNowMinutes() holds the world still until the clock catches up.
  uint32_t s;
  bool valid = false;
  bool ok = hal::rtcRead(&s, &valid);
  if (!ok || !valid || s == 0) {
    if (!clockLost) {
      clockLost = true;
      hal::rtcWrite(W.t * 60u);  // continue from the last moment KIN remembers
    }
    fallbackSec = W.t * 60u;
  }
  toolstore::begin(kinNowMinutes());

  ui::begin(cold);
  uint16_t mv = hal::batteryMv();
  if (mv > 1000 && mv < BAT_EMPTY_MV) {
    // e-paper keeps its picture without power: leave something useful on it
    const tools::State& T = toolstore::get();
    if (T.lost) {
      ui::drawHome(W, mv, true);  // the lost sign stays readable even after the battery dies
    } else {
      char body[160];
      if (tools::hasContact(T))
        snprintf(body, sizeof body, "Baterainya habis. Isi daya lewat USB-C, lalu tekan B.\n\nMilik %s\n%s",
                 T.name[0] ? T.name : "seseorang", T.wa[0] ? T.wa : T.ig);
      else
        snprintf(body, sizeof body, "Baterainya habis. Isi daya lewat USB-C, lalu tekan B.");
      ui::drawMessage("KIN tertidur", body, true);
    }
    sleepNow(false);
  }

  if (cold) {
    hal::accSetMode(hal::AccMode::Activity);
    kin::advance(W, kinNowMinutes());
    ui::drawHome(W, mv, true);
    interactive(0);  // stay awake a while so Meja KIN can connect right after flashing
    sleepNow(true);
  }

  if (cause == ESP_SLEEP_WAKEUP_GPIO) {
    if (gpioMask & (1ULL << PIN_ACC_INT)) handleMotion();
    char first = 0;
    if (gpioMask & (1ULL << PIN_BTN_A)) first = 'A';
    else if (gpioMask & (1ULL << PIN_BTN_B)) first = 'B';
    else if (gpioMask & (1ULL << PIN_BTN_C)) first = 'C';
    if (first) {
      kin::advance(W, kinNowMinutes());
      interactive(first);
    }
    sleepNow(true);
  }

  // timer tick
  uint32_t now = kinNowMinutes();
  kin::advance(W, now);
  bool justLost = tools::checkLost(toolstore::get(), now);
  if (justLost) toolstore::touch();
  ticks++;
  bool full = ticks >= 4 || justLost;  // a full refresh about once an hour clears e-paper ghosting
  if (full) ticks = 0;
  // a name card, QRIS or lost sign looks the same all day: leave the screen alone and save the battery
  if (justLost || !ui::faceIsStatic()) ui::drawHome(W, mv, full);
  sleepNow(true);
}

void loop() {}

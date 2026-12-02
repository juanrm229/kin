// Memastikan port C++ alat Saku (src/tools.cpp) sama dengan web/tools.js.
// Nilai acuan: vectors.h, dibuat oleh scripts/gen-tools-vectors.mjs.
#include <unity.h>

#include <string.h>

#include "../../src/tools.h"
#include "../../src/world.h"
#include "vectors.h"

using namespace tools;

void setUp() {}
void tearDown() {}

static void test_calendar() {
  char buf[64];
  for (const CalVec& v : CAL) {
    TEST_ASSERT_EQUAL_INT(v.weekday, weekday(v.day));
    TEST_ASSERT_EQUAL_INT(v.pasaran, pasaran(v.day));
    int y, m, d;
    hijri(v.day, 0, &y, &m, &d);
    TEST_ASSERT_EQUAL_INT(v.hy, y);
    TEST_ASSERT_EQUAL_INT(v.hm, m);
    TEST_ASSERT_EQUAL_INT(v.hd, d);
    dateText(v.day, buf, sizeof buf);
    TEST_ASSERT_EQUAL_STRING(v.date, buf);
    hijriText(v.day, 0, buf, sizeof buf);
    TEST_ASSERT_EQUAL_STRING(v.hijri, buf);
  }
}

// double math may differ in the last bit between platforms: allow one minute
static void test_prayer_times() {
  for (const PrayVec& v : PRAY) {
    int t[7];
    prayerTimes(v.day, v.lat, v.lon, v.tz, t);
    for (int i = 0; i < 7; i++) TEST_ASSERT_INT_WITHIN(1, v.t[i], t[i]);
  }
}

static void test_qr() {
  static Qr q;
  for (const QrVec& v : QR) {
    TEST_ASSERT_TRUE_MESSAGE(qrEncode(v.text, q), v.text);
    TEST_ASSERT_EQUAL_INT_MESSAGE(v.version, q.version, v.text);
    TEST_ASSERT_EQUAL_INT_MESSAGE(v.ecc, q.ecc, v.text);
    TEST_ASSERT_EQUAL_INT_MESSAGE(v.mask, q.mask, v.text);
    TEST_ASSERT_EQUAL_INT(v.size, q.size);
    uint32_t h = 0x811c9dc5u;
    for (int i = 0; i < q.size * q.size; i++) { h ^= q.mods[i]; h *= 0x01000193u; }
    TEST_ASSERT_EQUAL_UINT32_MESSAGE(v.hash, h, v.text);
  }
  char big[300];
  memset(big, 'a', 271);
  big[271] = 0;
  TEST_ASSERT_FALSE(qrEncode(big, q));
  TEST_ASSERT_FALSE(qrEncode("", q));
}

static void test_prompts() {
  static State T;
  newTools(T);
  char buf[200];
  for (const PromptVec& v : PROMPT) {
    TEST_ASSERT_EQUAL_INT(-1, sapaPick(T, v.day, v.seed, buf, sizeof buf));
    TEST_ASSERT_EQUAL_STRING(SAPA_WEAK[v.weak], buf);
    TEST_ASSERT_EQUAL_STRING(MAKNA_Q[v.makna], maknaQuestion(v.day, v.seed));
    TEST_ASSERT_EQUAL_STRING(KAGUM[v.kagum], kagumText(v.day, v.seed));
  }
}

static void test_reading_and_sapa() {
  static State T;
  newTools(T);
  TEST_ASSERT_TRUE(addBook(T, "Laut Bercerita", 379));
  TEST_ASSERT_TRUE(addBook(T, "Pendek", 30));
  const int ops[7][3] = {{335, 0, 12}, {336, 0, 30}, {336, 1, 5}, {338, 1, 40}, {339, 0, 8}, {340, 0, 20}, {341, 0, 1}};
  for (int k = 0; k < 7; k++) TEST_ASSERT_EQUAL_INT(READ_RESULTS[k], readPages(T, ops[k][0], ops[k][1], ops[k][2]));
  TEST_ASSERT_EQUAL_INT(READ_STREAK, streak(T, 341));
  TEST_ASSERT_EQUAL_INT(READ_PACE, pace(T, 341));
  TEST_ASSERT_EQUAL_INT(READ_STREAK_LATER, streak(T, 343));
  uint16_t w[LOG_DAYS];
  logWindow(T, 341, w);
  TEST_ASSERT_EQUAL_UINT16_ARRAY(READ_WINDOW, w, LOG_DAYS);

  const char* names[3] = {"Ibu", "Dimas", "Laras"};
  for (int i = 0; i < 3; i++) {
    strcpy(T.people[i].name, names[i]);
    T.people[i].last = i == 1 ? 300 : -1;
    T.people[i].n = 0;
  }
  T.npeople = 3;
  char buf[200];
  for (int k = 0; k < 4; k++) {
    T.sapaSkip = (uint8_t)k;
    sapaPick(T, 341, 0x12345678u, buf, sizeof buf);
    TEST_ASSERT_EQUAL_STRING(SAPA_TEXT[k], buf);
  }
  waLink("0812-3456-7890", "Halo Rina, saya menemukan KIN milikmu.", buf, sizeof buf);
  TEST_ASSERT_EQUAL_STRING(WA_LINK, buf);
}

static void test_lost_mode() {
  static State T;
  newTools(T);
  T.lastPress = 1000;
  TEST_ASSERT_FALSE(checkLost(T, 1000 + 72 * 60));  // no contact yet: never lost
  strcpy(T.wa, "0812");
  TEST_ASSERT_FALSE(checkLost(T, 1000 + 72 * 60 - 1));
  TEST_ASSERT_TRUE(checkLost(T, 1000 + 72 * 60));
  lostMoved(T, 6000);
  lostMoved(T, 6010);  // within 30 minutes: same move
  lostMoved(T, 6100);
  TEST_ASSERT_EQUAL_INT(2, T.ntrail);
  TEST_ASSERT_EQUAL_INT(0, lostPress(T, 'A'));
  TEST_ASSERT_EQUAL_INT(0, lostPress(T, 'A'));
  TEST_ASSERT_EQUAL_INT(0, lostPress(T, 'A'));
  TEST_ASSERT_EQUAL_INT(-1, lostPress(T, 'A'));  // AAAA is not ABCB
  TEST_ASSERT_TRUE(T.lost);
  lostPress(T, 'A'); lostPress(T, 'B'); lostPress(T, 'C');
  TEST_ASSERT_EQUAL_INT(1, lostPress(T, 'B'));
  TEST_ASSERT_FALSE(T.lost);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_calendar);
  RUN_TEST(test_prayer_times);
  RUN_TEST(test_qr);
  RUN_TEST(test_prompts);
  RUN_TEST(test_reading_and_sapa);
  RUN_TEST(test_lost_mode);
  return UNITY_END();
}

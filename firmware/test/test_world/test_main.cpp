// Memastikan port C++ sama persis dengan web/world.js (lihat tests/vectors.json).
#include <unity.h>

#include "../../src/world.h"

using namespace kin;

void setUp() {}
void tearDown() {}

static void test_mix_vectors() {
  uint32_t a[] = {0};
  TEST_ASSERT_EQUAL_UINT32(2462723854u, mix(0, a, 1));
  uint32_t b[] = {1, 2, 3};
  TEST_ASSERT_EQUAL_UINT32(1718384519u, mix(0x12345678u, b, 3));
  TEST_ASSERT_EQUAL_UINT32(594830052u, mix2(0xffffffffu, 335, 77));
  TEST_ASSERT_EQUAL_UINT32(283067309u, mix1(42, 4294967295u));
  TEST_ASSERT_EQUAL_UINT32(2270301091u, mix2(0x4b494e00u, 335, 0x51));
}

static void test_calendar() {
  int y, m, d;
  dateOf(335, &y, &m, &d);
  TEST_ASSERT_EQUAL(2026, y);
  TEST_ASSERT_EQUAL(12, m);
  TEST_ASSERT_EQUAL(2, d);
  TEST_ASSERT_EQUAL_UINT32(482832u, minutesFrom(2026, 12, 2, 7, 12));
}

static void test_selftest_digest() { TEST_ASSERT_EQUAL_UINT32(SELFTEST_DIGEST, runSelfTest()); }

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_mix_vectors);
  RUN_TEST(test_calendar);
  RUN_TEST(test_selftest_digest);
  return UNITY_END();
}

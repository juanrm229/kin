#include <unity.h>

#include "tombol.h"

using namespace tombol;

// Jalankan tombol dari t0 sampai t1 (ms) dengan keadaan tetap, kumpulkan aksi pertama yang muncul.
static Aksi jalan(Tombol &b, uint32_t &t, uint32_t sampai, bool ditekan) {
  Aksi first = TIDAK;
  for (; t < sampai; t += 5) {
    Aksi a = b.update(t, ditekan);
    if (a != TIDAK && first == TIDAK) first = a;
  }
  return first;
}

void test_ketuk() {
  Tombol b;
  uint32_t t = 0;
  TEST_ASSERT_EQUAL(TIDAK, jalan(b, t, 100, true));
  TEST_ASSERT_EQUAL(TIDAK, jalan(b, t, 300, false));   // masih menunggu ketukan kedua
  TEST_ASSERT_EQUAL(KETUK, jalan(b, t, 800, false));
}

void test_ketuk_ganda() {
  Tombol b;
  uint32_t t = 0;
  jalan(b, t, 100, true);
  jalan(b, t, 250, false);
  TEST_ASSERT_EQUAL(TIDAK, jalan(b, t, 330, true));
  TEST_ASSERT_EQUAL(KETUK2, jalan(b, t, 400, false));
  TEST_ASSERT_EQUAL(TIDAK, jalan(b, t, 1200, false));  // tidak ada KETUK susulan
}

void test_tahan_lalu_tahan_lama() {
  Tombol b;
  uint32_t t = 0;
  TEST_ASSERT_EQUAL(TAHAN, jalan(b, t, 2000, true));
  TEST_ASSERT_EQUAL(TAHAN_LAMA, jalan(b, t, 4500, true));
  TEST_ASSERT_EQUAL(TIDAK, jalan(b, t, 5500, false));  // lepas setelah tahan bukan ketukan
}

void test_pantulan_diabaikan() {
  Tombol b;
  uint32_t t = 0;
  for (int i = 0; i < 6; i++) {  // kontak memantul tiap 5 ms selama 30 ms
    b.update(t, i % 2 == 0);
    t += 5;
  }
  TEST_ASSERT_EQUAL(TIDAK, jalan(b, t, 1000, false));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_ketuk);
  RUN_TEST(test_ketuk_ganda);
  RUN_TEST(test_tahan_lalu_tahan_lama);
  RUN_TEST(test_pantulan_diabaikan);
  return UNITY_END();
}

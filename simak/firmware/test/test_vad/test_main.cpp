// VAD perangkat harus sama persis dengan pendamping/simak/vad.py.
// Sinyal uji dibuat ulang di sini dengan aturan bilangan bulat yang sama (vad.test_signal),
// lalu digest FNV-1a dibandingkan dengan DIGEST di pendamping/tests/test_simak.py.
#include <unity.h>

#include <vector>

#include "vad.h"

static int64_t fdiv(int64_t a, int64_t b) {  // pembagian lantai seperti // di Python
  int64_t q = a / b;
  if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
  return q;
}

static std::vector<int16_t> sinyal() {
  struct B { double a, b; int amp, per; };
  const B bursts[] = {{1.0, 2.6, 2400, 73}, {3.0, 3.12, 3000, 61}, {4.5, 7.0, 1800, 97},
                      {7.15, 8.0, 900, 45}, {9.5, 11.0, 5000, 80}};
  uint32_t x = 12345;
  std::vector<int16_t> out;
  const int n_total = 12 * 16000;
  out.reserve(n_total);
  for (int n = 0; n < n_total; n++) {
    x = x * 1664525u + 1013904223u;
    int64_t s = fdiv((int64_t)((x >> 16) & 0x3FF) - 512, 8);
    if (n >= 6 * 16000 && n < 6 * 16000 + 8000) s *= 6;
    for (const B &b : bursts) {
      if (b.a * 16000 <= n && n < b.b * 16000) {
        int64_t saw = fdiv(2LL * b.amp * (n % b.per), b.per) - b.amp;
        int64_t env = 1 + (n / 2000) % 3;
        s += fdiv(saw * env, 3);
      }
    }
    if (s > 32767) s = 32767;
    if (s < -32768) s = -32768;
    out.push_back((int16_t)s);
  }
  return out;
}

static uint32_t digest(vad::Kepekaan k) {
  auto s = sinyal();
  vad::Vad v(k);
  uint32_t h = 0x811C9DC5u;
  for (size_t i = 0; i + vad::FRAME <= s.size(); i += vad::FRAME) {
    h ^= v.frame(&s[i]);
    h *= 0x01000193u;
  }
  return h;
}

void test_digest_rendah() { TEST_ASSERT_EQUAL_UINT32(1147997781u, digest(vad::RENDAH)); }
void test_digest_sedang() { TEST_ASSERT_EQUAL_UINT32(205349303u, digest(vad::SEDANG)); }
void test_digest_tinggi() { TEST_ASSERT_EQUAL_UINT32(647318105u, digest(vad::TINGGI)); }

void test_hening() {
  std::vector<int16_t> z(vad::FRAME, 0);
  vad::Vad v;
  for (int i = 0; i < 100; i++) TEST_ASSERT_EQUAL_UINT8(0, v.frame(z.data()));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_digest_rendah);
  RUN_TEST(test_digest_sedang);
  RUN_TEST(test_digest_tinggi);
  RUN_TEST(test_hening);
  return UNITY_END();
}

#include "vad.h"

namespace vad {

void Vad::set(Kepekaan k) {
  switch (k) {
    case RENDAH: k_q4 = 160; e_min = 1500; break;
    case TINGGI: k_q4 = 64; e_min = 150; break;
    default: k_q4 = 96; e_min = 400; break;
  }
}

void Vad::reset() {
  noise = NOISE_INIT;
  prev = 0;
  hist = 0;
  hang = 0;
  speech = false;
}

uint8_t Vad::frame(const int16_t *x) {
  uint64_t acc = 0;
  int32_t p = prev;
  for (int i = 0; i < FRAME; i++) {
    int64_t d = (int64_t)x[i] - p;
    acc += (uint64_t)(d * d);
    p = x[i];
  }
  prev = p;
  uint64_t e = acc / FRAME;

  bool voiced = e * 16 > noise * k_q4 && e > e_min;
  uint64_t n = noise;
  if (!voiced) {
    if (e < n) n -= (n - e) >> 3;
    else n += (e - n) >> 9;
  } else if (e > n) {
    n += (e - n) >> 12;
  }
  noise = n < NOISE_MIN ? NOISE_MIN : n;

  hist = (uint8_t)((hist << 1) | (voiced ? 1 : 0));
  if (speech) {
    if (voiced) hang = HANG;
    else if (hang > 0) hang--;
    if (hang == 0) speech = false;
  } else if (__builtin_popcount(hist & ATTACK_MASK) >= ATTACK_MIN) {
    speech = true;
    hang = HANG;
  }
  return (voiced ? 1 : 0) | (speech ? 2 : 0);
}

}  // namespace vad

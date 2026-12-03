// Detektor suara. Salinan bilangan-demi-bilangan dari pendamping/simak/vad.py.
// Tes: test/test_vad mengunci digest yang sama dengan tests/test_simak.py.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace vad {

constexpr int FRAME = 320;
constexpr uint64_t NOISE_MIN = 50;
constexpr uint64_t NOISE_INIT = 2000;
constexpr int HANG = 15;
constexpr uint8_t ATTACK_MASK = 0x3F;
constexpr int ATTACK_MIN = 4;

enum Kepekaan : uint8_t { RENDAH = 0, SEDANG = 1, TINGGI = 2 };

struct Vad {
  uint64_t k_q4 = 96, e_min = 400;
  uint64_t noise = NOISE_INIT;
  int32_t prev = 0;
  uint8_t hist = 0;
  int hang = 0;
  bool speech = false;

  explicit Vad(Kepekaan k = SEDANG) { set(k); }
  void set(Kepekaan k);
  void reset();
  // Satu bingkai FRAME sampel mono. Kembalikan bit0 = bersuara, bit1 = bicara.
  uint8_t frame(const int16_t *x);
};

}  // namespace vad

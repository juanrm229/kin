// Satu tombol, empat arti. Logika murni (tanpa Arduino), dites di test/test_tombol.
//   ketuk        : tandai PENTING (atau mulai merekam bila sedang diam)
//   ketuk 2x     : tandai TUGAS
//   tahan 1,5 s  : jeda privasi nyala/mati
//   tahan 4 s    : simpan dan tidur
#pragma once
#include <stdint.h>

namespace tombol {

enum Aksi : uint8_t { TIDAK = 0, KETUK, KETUK2, TAHAN, TAHAN_LAMA };

constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t KETUK_MAKS_MS = 400;
constexpr uint32_t JEDA_GANDA_MS = 350;
constexpr uint32_t TAHAN_MS = 1500;
constexpr uint32_t TAHAN_LAMA_MS = 4000;

struct Tombol {
  bool stabil = false, mentah = false;
  uint32_t t_mentah = 0, t_tekan = 0, t_lepas = 0;
  uint8_t ketukan = 0;
  bool tahan_terkirim = false, lama_terkirim = false;

  // Panggil tiap beberapa ms. ditekan = true saat tombol ditekan.
  Aksi update(uint32_t now, bool ditekan);
  // Masih menunggu kemungkinan ketukan kedua?
  bool menunggu() const { return ketukan > 0; }
};

}  // namespace tombol

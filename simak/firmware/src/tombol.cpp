#include "tombol.h"

namespace tombol {

Aksi Tombol::update(uint32_t now, bool ditekan) {
  if (ditekan != mentah) {
    mentah = ditekan;
    t_mentah = now;
  }
  Aksi out = TIDAK;
  if (mentah != stabil && now - t_mentah >= DEBOUNCE_MS) {
    stabil = mentah;
    if (stabil) {
      t_tekan = now;
      tahan_terkirim = lama_terkirim = false;
    } else {
      uint32_t lama = now - t_tekan;
      if (!tahan_terkirim && lama <= KETUK_MAKS_MS) {
        ketukan++;
        t_lepas = now;
        if (ketukan >= 2) {
          ketukan = 0;
          out = KETUK2;
        }
      } else {
        ketukan = 0;
      }
    }
  }
  if (stabil) {
    uint32_t lama = now - t_tekan;
    if (!tahan_terkirim && lama >= TAHAN_MS) {
      tahan_terkirim = true;
      ketukan = 0;
      out = TAHAN;
    } else if (tahan_terkirim && !lama_terkirim && lama >= TAHAN_LAMA_MS) {
      lama_terkirim = true;
      out = TAHAN_LAMA;
    }
  } else if (ketukan == 1 && now - t_lepas > JEDA_GANDA_MS) {
    ketukan = 0;
    out = KETUK;
  }
  return out;
}

}  // namespace tombol
